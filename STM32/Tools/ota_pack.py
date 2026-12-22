#!/usr/bin/env python3
"""
ota_pack.py - [project-specific] OTA image tool for the Auto project.

  pack    : app.bin -> OTA file = App Header (1 KB, padded 0xFF) + app.bin
  factory : boot.bin + OTA file -> one binary for ST-Link @ 0x08000000
  info    : print / verify an OTA file

The OTA file is downloaded with UDS 0x34/0x36 to 0x08004400 (App Header address).
Header layout = Services/BootIf.h (BootIf_AppHeaderType), little-endian:

  0x00 u32 magic 'APPH' (0x48505041)   0x04 u16 header version (1)
  0x06 u8  ecuId                       0x07 u8  reserved (0xFF)
  0x08 u32 swVersion 0x00MMmmpp        0x0C u32 appStart (0x08004800)
  0x10 u32 appSize                     0x14 u32 appCrc32 (zlib.crc32)
  0x18 u32 buildTime (unix)            0x1C u32 headerCrc32 (crc of 0x00..0x1B)
"""
import argparse
import struct
import sys
import time
import zlib

BOOT_START   = 0x08000000
BOOT_SIZE    = 0x4000
HEADER_ADDR  = 0x08004400
HEADER_SIZE  = 0x400
APP_START    = 0x08004800
APP_MAX_SIZE = 0xB000
MAGIC        = 0x48505041
HDR_VERSION  = 1
HDR_FMT      = "<IHBBIIIII"          # 28 bytes before headerCrc32


def parse_version(s):
    parts = [int(x) for x in s.split(".")]
    if len(parts) != 3 or any(p < 0 or p > 255 for p in parts):
        raise ValueError("version must be MAJOR.MINOR.PATCH (0..255)")
    return (parts[0] << 16) | (parts[1] << 8) | parts[2]


def build_header(app, ecu, version, build_time=None):
    if not 1 <= ecu <= 3:
        raise ValueError("ecu must be 1..3")
    if len(app) < 8 or len(app) > APP_MAX_SIZE:
        raise ValueError("App size %d out of range (max %d)" % (len(app), APP_MAX_SIZE))
    sp, reset = struct.unpack_from("<II", app, 0)
    if not (0x20000000 <= sp <= 0x20005000) or not (reset & 1) or \
       not (APP_START <= (reset & ~1) < APP_START + len(app)):
        raise ValueError("app.bin is not linked for 0x%08X (SP=0x%08X, Reset=0x%08X)" % (APP_START, sp, reset))
    bt = int(time.time()) if build_time is None else build_time
    body = struct.pack(HDR_FMT, MAGIC, HDR_VERSION, ecu, 0xFF, version, APP_START,
                       len(app), zlib.crc32(app) & 0xFFFFFFFF, bt)
    hdr = body + struct.pack("<I", zlib.crc32(body) & 0xFFFFFFFF)
    return hdr + b"\xFF" * (HEADER_SIZE - len(hdr))


def parse_ota(data):
    if len(data) <= HEADER_SIZE:
        raise ValueError("file too small")
    magic, hver, ecu, _, ver, start, size, crc, bt, hcrc = struct.unpack_from(HDR_FMT + "I", data, 0)
    errs = []
    if magic != MAGIC: errs.append("bad magic")
    if hver != HDR_VERSION: errs.append("bad header version")
    if zlib.crc32(data[:28]) & 0xFFFFFFFF != hcrc: errs.append("bad header CRC")
    app = data[HEADER_SIZE:]
    if len(app) != size: errs.append("size mismatch (%d != %d)" % (len(app), size))
    if zlib.crc32(app) & 0xFFFFFFFF != crc: errs.append("bad app CRC")
    return dict(ecu=ecu, version="%d.%d.%d" % (ver >> 16, (ver >> 8) & 0xFF, ver & 0xFF),
                start=start, size=size, crc=crc, build_time=bt), errs


def cmd_pack(a):
    app = open(a.bin, "rb").read()
    ota = build_header(app, a.ecu, parse_version(a.version)) + app
    open(a.out, "wb").write(ota)
    info, _ = parse_ota(ota)
    print("OTA     %s : ECU%d v%s app=%d B crc=0x%08X total=%d B"
          % (a.out, info["ecu"], info["version"], info["size"], info["crc"], len(ota)))


def cmd_factory(a):
    boot = open(a.boot, "rb").read()
    ota = open(a.ota, "rb").read()
    if len(boot) > BOOT_SIZE:
        sys.exit("ERROR: boot.bin too large (%d > %d)" % (len(boot), BOOT_SIZE))
    _, errs = parse_ota(ota)
    if errs:
        sys.exit("ERROR: invalid OTA file: " + ", ".join(errs))
    img = bytearray(b"\xFF" * (HEADER_ADDR - BOOT_START))     # OTA Flag page stays 0xFF
    img[0:len(boot)] = boot
    img += ota
    open(a.out, "wb").write(img)
    print("FACTORY %s : %d B, flash @0x%08X" % (a.out, len(img), BOOT_START))


def cmd_info(a):
    info, errs = parse_ota(open(a.file, "rb").read())
    for k, v in info.items():
        print("%-10s: %s" % (k, hex(v) if k in ("start", "crc") else v))
    print("RESULT    : " + ("OK" if not errs else "ERROR - " + ", ".join(errs)))
    sys.exit(1 if errs else 0)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = p.add_subparsers(dest="cmd", required=True)
    x = s.add_parser("pack");    x.add_argument("--bin", required=True); x.add_argument("--ecu", type=int, required=True)
    x.add_argument("--version", required=True); x.add_argument("--out", required=True); x.set_defaults(f=cmd_pack)
    x = s.add_parser("factory"); x.add_argument("--boot", required=True); x.add_argument("--ota", required=True)
    x.add_argument("--out", required=True); x.set_defaults(f=cmd_factory)
    x = s.add_parser("info");    x.add_argument("file"); x.set_defaults(f=cmd_info)
    a = p.parse_args()
    try:
        a.f(a)
    except ValueError as e:
        sys.exit("ERROR: %s" % e)


if __name__ == "__main__":
    main()
