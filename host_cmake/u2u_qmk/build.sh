#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="$REPO_ROOT/build_out/u2u_qmk"

export PICO_SDK_PATH="${PICO_SDK_PATH:-$REPO_ROOT/../Pico-PIO-USB_offical/pico-sdk}"

if [ ! -f "$PICO_SDK_PATH/external/pico_sdk_import.cmake" ]; then
    printf 'Pico SDK not found: %s\n' "$PICO_SDK_PATH" >&2
    printf 'Set PICO_SDK_PATH to your Pico SDK directory.\n' >&2
    exit 1
fi

for tool in qmk cmake make; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required command not found: %s\n' "$tool" >&2
        printf 'Run this script from an MSYS2 MINGW64 shell with QMK and Pico tools on PATH.\n' >&2
        exit 1
    fi
done

cd "$REPO_ROOT"

qmk compile -kb u2u/ull/v17 -km core0test \
    -e BUILD_DIR=build_out/qmk_core0 \
    -e SILENT=true -j 8

cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" -DPICO_BOARD=pico2 -G "Unix Makefiles"
cmake --build "$BUILD_DIR" -j 8

if [ "${AUTO_COPY:-0}" != "0" ]; then
    "$REPO_ROOT/cp.sh" "$BUILD_DIR/usb_device/usb_device.uf2"
fi

printf 'UF2 ready: %s\n' "$BUILD_DIR/usb_device/usb_device.uf2"
