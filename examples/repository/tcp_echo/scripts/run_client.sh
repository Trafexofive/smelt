#!/usr/bin/env sh
set -eu

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
PORT="${1:-19090}"
MSG="${2:-hello-from-client}"
SMELT_BIN="${SMELT_BIN:-smelt}"

"$SMELT_BIN" run "$ROOT_DIR/src/main.smt" -b "$ROOT_DIR/build" -o "$ROOT_DIR/build/tcp_echo" -- --mode client --host 127.0.0.1 --port "$PORT" --nick cli --msg "$MSG"
