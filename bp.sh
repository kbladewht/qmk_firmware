#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

export PICO_SDK_PATH="${PICO_SDK_PATH:-$SCRIPT_DIR/../Pico-PIO-USB_offical/pico-sdk}"
export AUTO_COPY="${AUTO_COPY:-1}"

exec bash "$SCRIPT_DIR/host_cmake/u2u_qmk/build.sh"
