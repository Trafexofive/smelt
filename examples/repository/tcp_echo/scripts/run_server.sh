#!/usr/bin/env sh
set -eu

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
PORT="${1:-19090}"

"$ROOT_DIR/build/tcp_server" --port "$PORT"
