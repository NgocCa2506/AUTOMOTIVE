#!/usr/bin/env bash
# Runs every PC test of the whole project (no board needed). Linux / WSL / MSYS2 with gcc, g++, python3.
#   ./run_all_tests.sh            all
# Results: one summary line per suite, exit code != 0 if anything fails.
set -u
cd "$(dirname "$0")"
fail=0
step() { echo; echo "######## $1"; }
step "STM32 target compile check";             STM32/Test_Host/check_target.sh       || fail=1
step "STM32 host tests (3 ECUs)";              make -s -C STM32/Test_Host            || fail=1
step "ESP32 <-> STM32 co-simulation (3 ECUs)"; make -s -C STM32/Test_Host/cosim      || fail=1
step "ESP32 host check + unit tests";          make -s -C ESP32/test/host            || fail=1
step "APP_QT core unit tests";                 make -s -C APP_QT/tests/core          || fail=1
step "APP_QT C++ check (Qt mock)";             APP_QT/tests/qtmock/check.sh          || fail=1
step "APP_QT QML lint";                        python3 APP_QT/tests/qml_lint.py      || fail=1
step "WEBSITE JS syntax";                      python3 WEBSITE/check_js.py           || fail=1
echo
if [ $fail -eq 0 ]; then echo "==================== ALL TESTS PASSED ===================="; else echo "==================== SOME TESTS FAILED ===================="; fi
exit $fail
