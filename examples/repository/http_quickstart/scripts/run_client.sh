#!/usr/bin/env sh
set -eu

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
PORT="${1:-18081}"

"$ROOT_DIR/build/tui_client" --host 127.0.0.1 --port "$PORT" --path /health
