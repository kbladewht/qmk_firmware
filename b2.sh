#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

BUILD_DIR="build_out/qmk"
qmk compile -e BUILD_DIR="$BUILD_DIR" -kb u2u/ull/v17 -km default -j 8

if [ "${AUTO_COPY:-1}" != "0" ]; then
    "$SCRIPT_DIR/cp.sh" "$BUILD_DIR/u2u_ull_v17_default.uf2"
fi
