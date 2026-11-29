#!/bin/sh
# Boots the kernel in QEMU for 2 seconds; passes if both tasks produced output.
OUT=$(timeout 2 qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic \
      -kernel build/kernel.elf -serial stdio -monitor none 2>&1)
echo "$OUT" | head -c 600; echo
echo "$OUT" | grep -q "AAA" && echo "$OUT" | grep -q "BBB" && echo PASS || { echo FAIL; exit 1; }
