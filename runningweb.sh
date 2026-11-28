#!/bin/sh
# runningweb.sh — boot HypeAI OS in QEMU and watch/control it from a browser.
#
# Usage:
#   ./runningweb.sh           BIOS boot, browser console on port 6080
#   ./runningweb.sh uefi      UEFI boot through OVMF
#   ./runningweb.sh 6081      custom web port
#
# Then open:  http://localhost:6080/vnc.html
# (or http://<machine-ip>:6080/vnc.html from another host)
#
# The image is built first when missing or older than the sources.
set -e
cd "$(dirname "$0")"

IMG=build/hypeai-os.img

if [ ! -f "$IMG" ] || [ Makefile -nt "$IMG" ]; then
    echo "runningweb: building the image first"
    ./build.sh all
fi

MODE=bios
PORT=6080
for arg in "$@"; do
    case "$arg" in
        uefi) MODE=uefi ;;
        ''|*[!0-9]*) ;;
        *) PORT="$arg" ;;
    esac
done

# --- dependencies -----------------------------------------------------------

NOVNC_DIR=""
for d in /usr/share/novnc /usr/local/share/novnc "$HOME/.cache/hypeai-novnc"; do
    if [ -f "$d/vnc.html" ]; then
        NOVNC_DIR="$d"
        break
    fi
done

websockify_cmd() {
    if command -v websockify >/dev/null 2>&1; then
        echo "websockify"
    elif python3 -c "import websockify" 2>/dev/null; then
        echo "python3 -m websockify"
    else
        return 1
    fi
}

WS="$(websockify_cmd)" || {
    echo "runningweb: websockify not found - installing with pip" >&2
    pip3 install --user websockify || {
        echo "runningweb: pip install failed - run ./install.sh or:" >&2
        echo "  sudo apt install websockify novnc" >&2
        exit 1
    }
    WS="$(websockify_cmd)" || {
        echo "runningweb: websockify still unavailable after install" >&2
        exit 1
    }
}

if [ -z "$NOVNC_DIR" ]; then
    echo "runningweb: noVNC not found - cloning into ~/.cache/hypeai-novnc"
    mkdir -p "$HOME/.cache"
    git clone --depth 1 https://github.com/novnc/noVNC "$HOME/.cache/hypeai-novnc" || {
        echo "runningweb: clone failed - run ./install.sh or:" >&2
        echo "  sudo apt install novnc" >&2
        exit 1
    }
    NOVNC_DIR="$HOME/.cache/hypeai-novnc"
fi

# --- qemu -------------------------------------------------------------------

VNC_PORT=5900
qemu_common="-vnc 127.0.0.1:$((VNC_PORT - 5900)) -no-reboot"

case "$MODE" in
    bios)
        qemu-system-x86_64 -drive format=raw,file="$IMG" \
            $qemu_common -serial file:build/serial-web.log \
            -display none &
        ;;
    uefi)
        OVMF_FW=""
        for f in \
            /usr/share/OVMF/OVMF_CODE.fd \
            /usr/share/OVMF/OVMF_CODE_4M.fd \
            /usr/share/ovmf/OVMF.fd \
            /usr/share/edk2/ovmf/OVMF_CODE.fd \
            /usr/share/qemu/OVMF.fd; do
            [ -f "$f" ] && OVMF_FW="$f" && break
        done
        [ -n "$OVMF_FW" ] || {
            echo "runningweb: OVMF firmware not found - run ./install.sh first" >&2
            exit 1
        }
        qemu-system-x86_64 -drive if=pflash,format=raw,readonly=on,file="$OVMF_FW" \
            -drive format=raw,file="$IMG" \
            $qemu_common -serial file:build/serial-web.log \
            -display none &
        ;;
esac

QEMU_PID=$!
trap 'kill $QEMU_PID 2>/dev/null' EXIT INT TERM

sleep 1
if ! kill -0 "$QEMU_PID" 2>/dev/null; then
    echo "runningweb: qemu failed to start" >&2
    exit 1
fi

echo "runningweb: qemu pid $QEMU_PID, vnc on :$VNC_PORT"
echo ""
echo "  open in your browser:"
echo ""
echo "      http://localhost:$PORT/vnc.html?autoconnect=true&resize=scale"
echo ""
echo "  (remote machine: replace localhost with its IP)"
echo "  serial log: build/serial-web.log"
echo "  Ctrl-C stops both qemu and the web console"
echo ""

# websockify serves the noVNC page and bridges websocket <-> VNC.
# If the requested port is taken, walk upward until one binds.
while [ "$PORT" -lt 6120 ]; do
    $WS --web "$NOVNC_DIR" "$PORT" "127.0.0.1:$VNC_PORT" 2>build/websockify.err &
    WS_PID=$!
    sleep 1
    if kill -0 "$WS_PID" 2>/dev/null; then
        break
    fi
    PORT=$((PORT + 1))
done
kill -0 "$WS_PID" 2>/dev/null || {
    echo "runningweb: no free port in 6080-6119" >&2
    cat build/websockify.err >&2
    exit 1
}
echo "runningweb: web console live on port $PORT"
wait $WS_PID
