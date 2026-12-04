#!/bin/bash
# Wait for the RP2350 BOOTSEL drive on E:, copy the firmware, then wait for
# the board to reboot out of BOOTSEL (drive disappears).
# Usage: cp.sh [UF2_PATH]
#   UF2_PATH defaults to the newest .build/*.uf2.

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

UF2="${1:-${UF2_PATH:-}}"

if [ -z "$UF2" ]; then
    UF2="$(ls -t .build/*.uf2 2>/dev/null | head -n 1)"
fi
if [ -z "$UF2" ] && [ -d out ]; then
    UF2="$(ls -t out/*.uf2 2>/dev/null | head -n 1)"
fi
if [ -z "$UF2" ]; then
    printf 'ERROR: no UF2 found. Pass one as argument or set UF2_PATH.\n' >&2
    exit 1
fi
if [ ! -f "$UF2" ]; then
    printf 'ERROR: UF2 not found: %s\n' "$UF2" >&2
    exit 1
fi

printf 'Using firmware: %s\n' "$UF2"

polling_check() {
    printf 'Waiting for drive E, checking every 2 seconds (60s timeout)...\n'

    for count in $(seq 1 30); do
        [ -d /e/ ] && break
        sleep 2
    done
    if [ ! -d /e/ ]; then
        printf 'ERROR: BOOTSEL drive E: not found. Check DFU port / board state.\n' >&2
        exit 1
    fi
}

polling_check

if cp -f "$UF2" "/e/flash.uf2"; then
    printf 'Firmware copied at %s. Waiting for drive E to disconnect.\n' "$(date +%H:%M:%S)"

    for count in $(seq 1 30); do
        [ -d /e/ ] || break
        sleep 1
    done
    if [ -d /e/ ]; then
        printf 'WARN: drive E: still present after 30s, giving up waiting.\n' >&2
    fi
else
    printf 'Copy failed. Retrying in 2 seconds.\n' >&2
    sleep 2
    exit 1
fi
