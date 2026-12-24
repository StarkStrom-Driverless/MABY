#!/usr/bin/env bash
set -euo pipefail

if [ $# -lt 3 ]; then
    echo "Usage: $0 <work dir> <board> <os> [kas command and arguments]" >&2
    exit 1
fi

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
mkdir -p "$1"
WORK="$(cd "$1" && pwd)"
BOARD="$2"
OS="$3"
shift 3
[ $# -gt 0 ] || set -- build

COMMAND="$1"
shift

VENV="$WORK/.venv"
if [ ! -x "$VENV/bin/kas" ]; then
    python3 -m venv "$VENV"
    "$VENV/bin/pip" install --quiet kas==5.5
fi

export KAS_WORK_DIR="$WORK"
export KAS_BUILD_DIR="$WORK/${BOARD}_${OS}"
exec flock -o "$WORK/.lock" "$VENV/bin/kas" "$COMMAND" \
    "$HERE/kas/base.yml:$HERE/kas/$BOARD.yml:$HERE/kas/$OS.yml" "$@"
