#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
CACHE="${MABY_BUILD_CACHE:-$HOME/.cache/maby-webapp}"
IMAGE=maby-webapp-build

usage() {
    cat <<USAGE
Aufruf: $0 <Befehl>
  image             Toolchain-Image bauen
  ui                Webapp bauen
  test              Tests von core, ui und firmware (Host)
  can [can0]        CAN-Interface auf CAN FD 1/2 Mbit/s stellen und einschalten (sudo)
  a2l [board]       A2L mit Adressen aus der gebauten ELF erzeugen (Standard maby_lp, linux = Emulation)
  serve [can0]      Webapp gegen MABY am SocketCAN-Interface, http://localhost:4000
  sim               Webapp gegen die Linux-Emulation von MABY (Container, vcan), http://localhost:4000
  firmware          Nerves-Firmware und SD-Karten-Image bauen
  run <Ordner> ...  beliebiger Befehl in WEBAPP/<Ordner>
USAGE
    exit 1
}

image() {
    docker build -t "$IMAGE" --build-arg UID="$(id -u)" --build-arg GID="$(id -g)" - < "$HERE/Dockerfile.build"
}

run() {
    local dir="$1"
    shift
    docker image inspect "$IMAGE" >/dev/null 2>&1 || image
    mkdir -p "$CACHE/.ssh"
    local args=(--rm --init --network "${NETWORK:-host}" --user "$(id -u):$(id -g)" --security-opt label=disable
        -e HOME=/home/build -v "$CACHE:/home/build" -v "$REPO:$REPO" -w "$REPO/WEBAPP/$dir")
    local key var
    for key in "$HOME"/.ssh/id_{rsa,ecdsa,ed25519}.pub; do
        [ -f "$key" ] && args+=(-v "$key:/home/build/.ssh/$(basename "$key"):ro")
    done
    for var in $(compgen -e | grep -E '^(MABY_|MIX_|PORT$)' || true); do
        [ "$var" = MIX_HOME ] || args+=(-e "$var")
    done
    if [ -n "${MABY_A2L:-}" ]; then
        MABY_A2L="$(realpath "$MABY_A2L")"
        export MABY_A2L
        args+=(-v "$MABY_A2L:$MABY_A2L:ro")
    fi
    [ -t 0 ] && [ -t 1 ] && args+=(-it)
    docker run "${args[@]}" "$IMAGE" "$@"
}

a2l() {
    local rt="$REPO/REALTIME" board="$1"
    mkdir -p "$CACHE/a2l"
    local elf="$rt/_BUILD/am263p4/$board/model.out" gen="$rt/_BUILD/gen/am263p4/$board"
    if [ "$board" = linux ]; then
        elf="$rt/_BUILD/linux/linux/maby"
        gen="$rt/_BUILD/gen/linux"
    fi
    python3 "$rt/TOOLS/SIL/fill_a2l.py" "$elf" "$gen/model_ert_rtw/model.a2l" "$CACHE/a2l/$board.a2l"
}

case "${1:-}" in
    image) image ;;
    ui) run ui sh -c 'mix deps.get && mix compile' ;;
    test)
        run core mix test
        run ui sh -c 'mix deps.get && mix test'
        MIX_TARGET=host run nerves/firmware sh -c 'mix deps.get && mix test'
        ;;
    can)
        bus="${2:-can0}"
        sudo ip link set "$bus" down
        sudo ip link set "$bus" type can bitrate 1000000 dbitrate 2000000 fd on restart-ms 100
        sudo ip link set "$bus" up
        ;;
    a2l) a2l "${2:-maby_lp}" ;;
    serve)
        export MABY_CAN_INTERFACE="${2:-${MABY_CAN_INTERFACE:-can0}}"
        export MABY_CAN_FD="${MABY_CAN_FD:-1}" MABY_CAN_BRS="${MABY_CAN_BRS:-1}"
        export MABY_EVENT_CYCLES="${MABY_EVENT_CYCLES:-model_step=2}"
        export MABY_A2L_OVERRIDE="${MABY_A2L_OVERRIDE:-/tmp/maby_upload.a2l}"
        if [ -z "${MABY_A2L:-}" ]; then
            a2l "${MABY_BOARD:-maby_lp}"
            export MABY_A2L="$CACHE/a2l/${MABY_BOARD:-maby_lp}.a2l"
        fi
        run ui sh -c 'mix deps.get && exec mix phx.server'
        ;;
    sim)
        compose=(docker compose -f "$HERE/docker-compose.yml")
        "${compose[@]}" up -d --build --wait slave
        trap '"${compose[@]}" stop slave' EXIT
        "${compose[@]}" cp slave:/shared/maby.a2l "$CACHE/sim.a2l"
        export MABY_CAN_INTERFACE=can6 MABY_CAN_FD=1 MABY_EVENT_CYCLES=model_step=2
        export MABY_A2L="$CACHE/sim.a2l" MABY_A2L_OVERRIDE=/tmp/maby_upload.a2l
        NETWORK="container:$("${compose[@]}" ps -q slave)"
        run ui sh -c 'mix deps.get && exec mix phx.server'
        ;;
    firmware)
        export MIX_TARGET="${MIX_TARGET:-maby_cm4}"
        run nerves/firmware sh -c 'mix deps.get && mix firmware && mix firmware.image maby.img'
        ;;
    run)
        [ $# -ge 3 ] || usage
        shift
        run "$@"
        ;;
    *) usage ;;
esac
