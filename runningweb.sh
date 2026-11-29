#!/usr/bin/env bash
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

# Audio backend: none (default, silent), wav (records build/hdaout.wav),
# pa/alsa (host sound). Override: HYPE_AUDIO_BACKEND=wav ./running.sh
case "${HYPE_AUDIO_BACKEND:-none}" in
  wav)  AUDIO_ARGS="-audiodev wav,id=snd0,path=build/hdaout.wav" ;;
  pa)   AUDIO_ARGS="-audiodev pa,id=snd0" ;;
  alsa) AUDIO_ARGS="-audiodev alsa,id=snd0" ;;
  *)    AUDIO_ARGS="-audiodev none,id=snd0" ;;
esac
cd "$(dirname "$0")"

# KVM acceleration when available: without it qemu falls back to pure
# emulation (TCG), which makes a 1080p software-rendered desktop crawl
# and starves input handling. On hosts without /dev/kvm we silently
# keep the emulation fallback.
KVM_ARG=""
if [ -w /dev/kvm ]; then
    KVM_ARG="-enable-kvm"
fi

IMG=build/hypeai-os.img

# Always go through make: the mtime heuristic misses git pulls (only
# changed files get fresh mtimes), and make itself is incremental, so a
# no-change rebuild costs nothing.
if [ ! -f "$IMG" ]; then
    echo "runningweb: building the image first"
fi
./build.sh all >/dev/null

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

# Pick a free VNC port: a stale qemu already bound to 5900 must not kill
# this boot or, worse, leave the web console bridging into a dead target.
port_free() {
    ! (echo >/dev/tcp/127.0.0.1/"$1") 2>/dev/null
}

VNC_PORT=""
scan=$$
for try in 0 1 2 3 4 5 6 7 8 9; do
    cand=$((5900 + ((scan + try) % 10)))
    if port_free "$cand"; then
        VNC_PORT="$cand"
        break
    fi
done
[ -n "$VNC_PORT" ] || {
    echo "runningweb: no free VNC port in 5900-5909" >&2
    exit 1
}
qemu_common="-vnc 127.0.0.1:$((VNC_PORT - 5900)) -device intel-hda -device hda-duplex,audiodev=snd0 -netdev user,id=net0 -device virtio-net-pci,netdev=net0 $AUDIO_ARGS"

QLOG=build/qemu-web.err

# Boot a private copy of the image: qemu takes a write lock on whatever
# file it opens, so sharing $IMG with any other qemu (or a zombie one)
# fails hard. A per-instance copy makes the lock impossible by design
# and keeps the master image pristine.
BOOT_IMG="build/hypeai-os-web.$$.img"
cp "$IMG" "$BOOT_IMG"

start_qemu() {
    case "$MODE" in
        bios)
            qemu-system-x86_64 $KVM_ARG -drive format=raw,file="$BOOT_IMG" \
                $qemu_common -serial file:build/serial-web.log \
                -display none 2>"$QLOG" &
            ;;
        uefi)
            qemu-system-x86_64 $KVM_ARG -drive if=pflash,format=raw,readonly=on,file="$OVMF_FW" \
                -drive format=raw,file="$BOOT_IMG" \
                $qemu_common -serial file:build/serial-web.log \
                -display none 2>"$QLOG" &
            ;;
    esac
    QEMU_PID=$!
}

case "$MODE" in
    bios)
        : # handled by start_qemu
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
        ;;
esac

start_qemu
trap 'kill $QEMU_PID 2>/dev/null; rm -f "$BOOT_IMG"' EXIT INT TERM

sleep 1
if ! kill -0 "$QEMU_PID" 2>/dev/null; then
    echo "runningweb: qemu failed to start" >&2
    cat "$QLOG" >&2 2>/dev/null
    exit 1
fi

# The VNC server must answer with the RFB banner, otherwise the browser
# console would bridge into a dead target ("server connection error").
vnc_ready=0
for _ in 1 2 3 4 5 6 7 8 9 10; do
    if (exec 3<>/dev/tcp/127.0.0.1/"$VNC_PORT" && IFS= read -r -t 2 -u 3 banner && exec 3<&- && case "$banner" in RFB*) true;; *) false;; esac) 2>/dev/null; then
        vnc_ready=1
        break
    fi
    sleep 1
done
if [ "$vnc_ready" -ne 1 ]; then
    echo "runningweb: qemu VNC server not reachable on :$VNC_PORT" >&2
    exit 1
fi

echo "runningweb: qemu pid $QEMU_PID, vnc on :$VNC_PORT (verified RFB)"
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
