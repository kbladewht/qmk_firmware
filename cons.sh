#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

if [ "${MSYSTEM:-}" != "MINGW64" ]; then
    exec /usr/bin/env MSYSTEM=MINGW64 PATH="/mingw64/bin:/usr/bin:${PATH}" \
        /usr/bin/bash.exe -c 'cd "$1" || exit 1; shift; exec bash ./cons.sh "$@"' \
        cons "$SCRIPT_DIR" "$@"
fi

cd "$SCRIPT_DIR"

export MSYSTEM=MINGW64
export PATH="/mingw64/bin:/usr/bin:$PATH"

 qmk console
