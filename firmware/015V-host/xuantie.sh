#!/bin/sh
# Offline layout experiment. Run with sh from the repository root on Linux.
set -eu
cd "$(dirname "$0")"
out=../../build/xuantie
mkdir -p "$out"
cc=riscv64-unknown-elf-gcc
"$cc" --version
cat > "$out/unity.c" <<'EOF'
#include "src/crush.c"
#include "src/host.c"
extern __typeof__(abyss_host) abyss_host __attribute__((externally_visible));
EOF
"$cc" -I. -march=rv32imafdcpzpsfoperand_xtheade -mabi=ilp32d -Os -std=c11 \
    -ffreestanding -fno-builtin -ffunction-sections -fdata-sections \
    -msmall-data-limit=0 -mno-relax -ffp-contract=off -Wall -Wextra -Werror \
    -fwhole-program -fstack-usage -nostdlib -nostartfiles \
    -Wl,-T,review-align.ld,--no-relax,--gc-sections,-Map,"$out/unity.map" \
    "$out/unity.c" -o "$out/host.elf"
riscv64-unknown-elf-size -A "$out/host.elf"
