#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"

qmk compile -kb u2u/ull/v17 -km default -e MCU=RP2350_RISCV -j 8
