#!/bin/sh
# Builds and runs the Crash/GOOL module tests on an x86 Linux host, as a 32-bit freestanding
# program (GOOL keeps pointers in 32-bit registers, so the tests must be 32-bit).
#
#   sh tools/crash/build.sh        # both byte orders
#   sh tools/crash/build.sh be     # one: le (PS1 data on a little-endian host)
#                                  #      be (byte-swapped data, CRASH_HOST_BIG_ENDIAN=1: the GameCube path)
#
# Needs gcc/g++ with -m32 code generation (no 32-bit libc required) and python3.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
OUT="$ROOT/build/crash_test"
mkdir -p "$OUT/mock"

# EvilEngine headers the bridge needs, without the engine around them
sed -e 's/#include "xDebug.h"//' -e 's/    xASSERT_L(130, xb != NULL);//' "$ROOT/src/Engine/Core/x/xBase.h" > "$OUT/mock/xBase.h"
cp "$ROOT/src/Engine/Core/x/xBaseAsset.h" "$ROOT/src/Engine/Core/x/xLinkAsset.h" "$ROOT/src/Engine/Game/zEvent.h" "$OUT/mock/"
cp "$HERE/mock/xEvent.h" "$HERE/mock/xCommon.h" "$HERE/mock/xMath.h" "$HERE/mock/xMath3.h" "$HERE/mock/xCollide.h" "$OUT/mock/"
cp "$ROOT/include/types.h" "$OUT/mock/"

run() {
    ORDER=$1
    SWAP=0; [ "$ORDER" = be ] && SWAP=1
    python3 "$HERE/gen_level.py" "$ORDER" "$OUT/lvl_$ORDER"
    FLAGS="-m32 -ffreestanding -fno-builtin -nostdlib -fno-exceptions -fno-rtti -fno-pie -no-pie -fno-stack-protector -O2 -g
           -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -Wno-array-bounds
           -I $OUT/mock -I $OUT -I $ROOT/src/Engine/Game -DCRASH_HOST_BIG_ENDIAN=$SWAP"
    OBJS=""
    for f in cMath cNS cGool cGoolHost cGfx cSolid zGoolCollide zGoolEventBridge; do
        g++ $FLAGS -c "$ROOT/src/Engine/Game/crash/$f.cpp" -o "$OUT/${f}_$ORDER.o"
        OBJS="$OBJS $OUT/${f}_$ORDER.o"
    done
    g++ $FLAGS -c "$HERE/rt.cpp" -o "$OUT/rt_$ORDER.o"
    g++ $FLAGS -DLEVEL_HEADER="\"lvl_$ORDER.h\"" -DLEVEL_NAME="\"level: $ORDER (host swap=$SWAP)\"" \
        -c "$HERE/test.cpp" -o "$OUT/test_$ORDER.o"
    g++ $FLAGS -static $OBJS "$OUT/rt_$ORDER.o" "$OUT/test_$ORDER.o" -o "$OUT/test_$ORDER"
    "$OUT/test_$ORDER"
}

if [ -n "$1" ]; then run "$1"; else run le; run be; fi
