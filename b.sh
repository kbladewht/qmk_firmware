#!/usr/bin/env bash
set -e
export MSYSTEM=MINGW64
export PATH="/mingw64/bin:/usr/bin:$PATH"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

qmk compile -kb handwired/onekey/rp2350 -km default -e MCU=RP2350 -j 8

if [ "${AUTO_COPY:-1}" != "0" ]; then
    "$SCRIPT_DIR/cp.sh" ".build/handwired_onekey_rp2350_default.uf2"
fi
