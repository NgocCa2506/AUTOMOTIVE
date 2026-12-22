#!/usr/bin/env bash
# [TEST ONLY] g++ -fsyntax-only of the C++ files added / rewritten since phase 7 against qt_mock.h.
cd "$(dirname "$0")/../.."
fail=0
for f in src/esp32controller.cpp src/vehicledatacontroller.cpp src/settingssync.cpp src/updatecontroller.cpp src/notificationcontroller.cpp; do
  out=$(g++ -std=c++11 -fsyntax-only -Wall -Wextra -Itests/qtmock -Isrc "$f" 2>&1 | grep -E "error|warning")
  if [ -n "$out" ]; then echo "== $f"; echo "$out" | head -10; fail=1; fi
done
[ $fail -eq 0 ] && echo "*** APP_QT MOCK CHECK: 0 errors, 0 warnings" || { echo "*** APP_QT MOCK CHECK FAILED"; exit 1; }
