#!/usr/bin/env bash
set -euo pipefail

MODE=""
PORT=""
TIMEOUT=60

usage() {
    cat <<'EOF'
Usage: ./common.sh [mode] [options]

Modes:
  dfu       Send the CDC command "dfu" to put RP2350 into BOOTSEL
  ping      Send "ping" and print firmware reply ("ok")
  monitor   Open serial monitor
  serial    Read serial output for a few seconds

Options:
  --port COMx      specify the serial port
  --timeout N      serial read timeout, default 60
  -h, --help       show this help
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        dfu|ping|monitor|serial) MODE="$1"; shift ;;
        --port) PORT="$2"; shift 2 ;;
        --timeout) TIMEOUT="$2"; shift 2 ;;
        -h|--help) usage; exit 0 ;;
        *) echo "ERROR: unknown argument: $1" >&2; usage >&2; exit 2 ;;
    esac
done

list_ports() {
    powershell.exe -NoProfile -Command 'Get-PnpDevice -Class Ports -ErrorAction SilentlyContinue | Where-Object { $_.Status -eq "OK" } | ForEach-Object { $id = $_.InstanceId; $name = $_.FriendlyName; if ($id -match "VID_2E8A|VID_CAFE" -or $name -match "Pico|RP2350|USB Serial Device|qmk_pico|TinyUSB") { if ($name -match "(COM[0-9]+)") { $Matches[1] } } }' 2>/dev/null | tr -d '\r' | sort -u
}

resolve_port() {
    if [ -n "$PORT" ]; then
        echo "$PORT"
        return 0
    fi

    local ports count
    ports="$(list_ports)"
    count="$(echo "$ports" | grep -c . || true)"

    if [ "$count" -eq 0 ]; then
        return 1
    fi

    if [ "$count" -gt 1 ]; then
        echo "==> Multiple serial ports found:" >&2
        echo "$ports" >&2
    fi

    echo "$ports" | grep . | head -n 1
}

request_dfu() {
    local port="$1"
    echo "==> Sending dfu command to $port"
    if powershell.exe -NoProfile -Command "\$ErrorActionPreference='Stop'; \$s=New-Object System.IO.Ports.SerialPort('$port',115200); \$s.DtrEnable=\$true; \$s.Open(); \$s.WriteLine('dfu'); Start-Sleep -Milliseconds 100; \$s.Close()"; then
        echo "==> Command sent; the board should reappear as an RP2350 UF2 drive"
        return 0
    fi

    echo "==> WARN: cannot open $port" >&2
    return 1
}

monitor_serial() {
    local port="$1"
    echo "==> Monitoring $port @115200, Ctrl+C to exit"
    powershell.exe -NoProfile -Command "\$s=New-Object System.IO.Ports.SerialPort('$port',115200); \$s.ReadTimeout=200; \$s.DtrEnable=\$true; \$s.Open(); while(\$true){ if(\$s.BytesToRead -gt 0){ Write-Host -NoNewline \$s.ReadExisting() }; Start-Sleep -Milliseconds 50 }"
}

capture_serial() {
    local port="$1" secs="$2"
    powershell.exe -NoProfile -Command "\$s=New-Object System.IO.Ports.SerialPort('$port',115200); \$s.ReadTimeout=200; \$s.DtrEnable=\$true; \$s.Open(); \$end=(Get-Date).AddSeconds($secs); while((Get-Date) -lt \$end){ if(\$s.BytesToRead -gt 0){ Write-Host -NoNewline \$s.ReadExisting() }; Start-Sleep -Milliseconds 50 }; \$s.Close()" | tr -d '\r'
}

ping_port() {
    local port="$1"
    powershell.exe -NoProfile -NonInteractive -Command "\$s=New-Object System.IO.Ports.SerialPort('$port',115200); \$s.ReadTimeout=100; \$s.DtrEnable=\$true; \$s.Open(); \$s.WriteLine('ping'); \$end=(Get-Date).AddSeconds(2); \$r=''; while((Get-Date) -lt \$end){ if(\$s.BytesToRead -gt 0){ \$r += \$s.ReadExisting() }; if(\$r -match 'ok stage='){ break }; Start-Sleep -Milliseconds 10 }; \$s.Close(); if(\$r -match 'ok stage='){ Write-Host \$r } else { Write-Host 'NO_RESPONSE'; exit 1 }" | tr -d '\r' | grep -v -e 'heartbeat' -e 'core1 alive' || true
}

case "$MODE" in
    dfu)
        if [ -z "$PORT" ]; then
            PORT="$(resolve_port || true)"
            if [ -n "$PORT" ]; then
                echo "==> Auto-detected serial port: $PORT"
            fi
        fi

        if [ -z "$PORT" ]; then
            echo "==> WARN: no CDC serial port found, continue waiting for BOOTSEL" >&2
            exit 0
        fi

        if ! request_dfu "$PORT"; then
            echo "==> WARN: dfu command failed, continue waiting for BOOTSEL" >&2
            exit 0
        fi
        ;;
    ping)
        if [ -z "$PORT" ]; then
            PORT="$(resolve_port || true)"
            if [ -n "$PORT" ]; then
                echo "==> Auto-detected serial port: $PORT"
            fi
        fi
        if [ -z "$PORT" ]; then
            echo "ERROR: no CDC serial port found" >&2
            exit 2
        fi
        ping_port "$PORT"
        ;;
    monitor)
        if [ -z "$PORT" ]; then
            echo "ERROR: monitor mode needs --port COMx" >&2
            exit 2
        fi
        monitor_serial "$PORT"
        ;;
    serial)
        if [ -z "$PORT" ]; then
            echo "ERROR: serial mode needs --port COMx" >&2
            exit 2
        fi
        capture_serial "$PORT" "$TIMEOUT"
        ;;
    *)
        echo "ERROR: mode is required: dfu|monitor|serial" >&2
        usage >&2
        exit 2
        ;;
esac
