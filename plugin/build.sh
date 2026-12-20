#!/bin/sh
# Builds out/hd_hunter_font.nro (the kerning plugin) for a built font.
#   sh plugin/build.sh <built resident.arc> [version]
# Needs Zig (on PATH, or ZIG=/path/to/zig) and Python 3 + numpy.
set -e
ARC=$(realpath "$1")
VERSION=${2:-dev}
cd "$(dirname "$0")"
ZIG=${ZIG:-zig}
OUT=../out
mkdir -p "$OUT"
python -I ../tools/make_kerning.py "$ARC" "$OUT/kerning_table.h"
CFLAGS="-target arm-freestanding-eabihf -mcpu=cortex_a57 -marm -O2 -fPIC -ffreestanding -fno-builtin
        -fno-stack-protector -fvisibility=hidden -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall
        -I$OUT -DPLUGIN_VERSION=\"$VERSION\""
"$ZIG" cc $CFLAGS -c kerning.c -o "$OUT/kerning.o"
"$ZIG" cc $CFLAGS -c start.S -o "$OUT/start.o"
"$ZIG" ld.lld -shared -T nro.ld --no-undefined-version -z undefs --hash-style=sysv \
    -soname hd_hunter_font.nro "$OUT/start.o" "$OUT/kerning.o" -o "$OUT/hd_hunter_font.elf"
python -I elf2nro.py "$OUT/hd_hunter_font.elf" "$OUT/hd_hunter_font.nro"
