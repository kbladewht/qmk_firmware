#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"

qmk compile -kb u2u/ull/v17 -km default -j 8
