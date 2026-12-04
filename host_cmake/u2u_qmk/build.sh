#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="$REPO_ROOT/build_out/u2u_qmk"

: "${PICO_SDK_PATH:?PICO_SDK_PATH must be set}"

cd "$REPO_ROOT"

qmk compile -kb u2u/ull/v17 -km core0test \
    -e BUILD_DIR=build_out/qmk_core0 \
    -e SILENT=true -j 8

cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" -DPICO_BOARD=pico2 -G "Unix Makefiles"
cmake --build "$BUILD_DIR" -j 8

if [ "${AUTO_COPY:-0}" != "0" ]; then
    "$REPO_ROOT/cp.sh" "$BUILD_DIR/usb_device/usb_device.uf2"
fi
