#!/usr/bin/env bash
# [TEST ONLY] Compile-check (gcc -fsyntax-only, 32-bit, freestanding, -Wall -Wextra -Wshadow) of every
# firmware source exactly as the Makefile groups them: 3 ECUs x (bootloader, app, app+self-test, OTA tester).
# Catches errors / warnings of #if variants without arm-none-eabi-gcc. Does not link (no size check).
cd "$(dirname "$0")/.."
INC="-ICommon -IPlatform -IConfig -IMCAL -IECUAL -IServices -IBootloader -IApp -ITest_Target"
FL="-m32 -std=c99 -fsyntax-only -Wall -Wextra -Wshadow -Wno-unused-parameter -ffreestanding $INC"
SRC_MCAL=$(make -s -p -n ECU=1 2>/dev/null | sed -n 's/^SRC_MCAL := //p')
srcs() { make -s -p -n ECU=$1 TESTER=$2 2>/dev/null | sed -n "s/^$3 := //p"; }
out=""; n=0
for e in 1 2 3; do
  for f in $(srcs $e self SRC_BOOT); do n=$((n+1)); out+=$(gcc $FL -DECU_ID=$e -DBUILD_BOOT -DTST_TARGET=0 -DCAN_LOOPBACK=0 $f 2>&1); done
  for f in $(srcs $e 0 SRC_APP);     do n=$((n+1)); out+=$(gcc $FL -DECU_ID=$e -DBUILD_APP -DTST_TARGET=0 -DCAN_LOOPBACK=0 -DAPP_VER_MAJOR=1 -DAPP_VER_MINOR=0 -DAPP_VER_PATCH=0 $f 2>&1); done
  for f in $(srcs $e self SRC_APP);  do n=$((n+1)); out+=$(gcc $FL -DECU_ID=$e -DBUILD_APP -DTST_TARGET=$e -DCAN_LOOPBACK=1 -DAPP_VER_MAJOR=1 -DAPP_VER_MINOR=0 -DAPP_VER_PATCH=0 $f 2>&1); done
  for f in $(srcs $e self SRC_TST);  do n=$((n+1)); out+=$(gcc $FL -DECU_ID=$e -DBUILD_TESTER -DTST_TARGET=1 -DCAN_LOOPBACK=0 $f 2>&1); done
done
if [ -n "$out" ]; then echo "$out" | grep -E "error|warning" | sort -u | head -30; echo "*** STM32 TARGET CHECK FAILED"; exit 1; fi
echo "*** STM32 TARGET CHECK: $n compilations (3 ECUs x boot/app/self-test/tester), 0 errors, 0 warnings"
