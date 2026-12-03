#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"

qmk compile -kb handwired/onekey/rp2350 -km default -e MCU=RP2350_RISCV -j 8
