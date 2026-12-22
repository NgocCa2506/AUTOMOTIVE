#!/usr/bin/env bash
# [TEST ONLY] Host syntax / type check of EVERY gateway source with stub Arduino headers and the real
# ArduinoJson 6.21. Does not replace "pio run": it finds C++ / API mistakes without the ESP32 SDK.
set -u
cd "$(dirname "$0")/../.."
TMP=$(mktemp -d)
[ -f lib/Config/src/Gw_Secrets.h ] || cp lib/Config/src/Gw_Secrets.example.h "$TMP/Gw_Secrets.h"
INC="-Itest/host/stub -Itest/host/third_party/ArduinoJson/src -I$TMP"
for d in lib/*/src; do INC="$INC -I$d"; done
D="-DARDUINO=10819 -DARDUINOJSON_ENABLE_ARDUINO_STRING=1 -DARDUINOJSON_ENABLE_PROGMEM=1 -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0"
fail=0; n=0
for f in src/main.cpp lib/*/src/*.cpp; do
  n=$((n+1))
  out=$(g++ -std=gnu++17 -fsyntax-only -Wall -Wextra -Wno-unused-parameter $D $INC "$f" 2>&1 | grep -E "error|warning")
  if [ -n "$out" ]; then echo "== $f"; echo "$out" | head -8; fail=1; fi
done
if [ $fail -eq 0 ]; then echo "*** ESP32 HOST CHECK: $n files, 0 errors, 0 warnings"; else echo "*** ESP32 HOST CHECK FAILED"; exit 1; fi
