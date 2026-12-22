"""Fake app.bin linked at 0x08004800 (valid SP / Thumb reset vector) for host tests."""
import random, struct, sys
size = int(sys.argv[2]); random.seed(int(sys.argv[3]))
body = bytes(random.getrandbits(8) for _ in range(size - 8))
open(sys.argv[1], "wb").write(struct.pack("<II", 0x20005000, 0x08004800 + 0x131) + body)
