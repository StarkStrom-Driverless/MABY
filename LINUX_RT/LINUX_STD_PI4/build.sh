#!/usr/bin/env bash
# Thin wrapper around kas: creates/uses a local venv and pins KAS_WORK_DIR
# so all fetched layers and the build/ dir stay under LINUX_RT/.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VENV="$HERE/.venv"

if [ ! -x "$VENV/bin/kas" ]; then
    python3 -m venv "$VENV"
    "$VENV/bin/pip" install --quiet --upgrade pip kas
fi

export KAS_WORK_DIR="$HERE"
exec "$VENV/bin/kas" "$@"
