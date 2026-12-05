#!/usr/bin/env bash
set -e

export MSYSTEM=MINGW64
export PATH="/mingw64/bin:/usr/bin:$PATH"
export PYTHONUTF8=1

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

qmk compile -kb u2u/ull/v18 -km core0test -e MCU=RP2350 -j 8

if [ "${AUTO_COPY:-1}" != "0" ]; then
    "$SCRIPT_DIR/cp.sh" "$SCRIPT_DIR/.build/u2u_ull_v18_core0test.uf2"
fi
