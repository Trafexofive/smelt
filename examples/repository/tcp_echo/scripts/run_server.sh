#!/usr/bin/env sh
set -eu

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
PORT="${1:-19090}"
SMELT_BIN="${SMELT_BIN:-smelt}"

"$SMELT_BIN" run "$ROOT_DIR/src/main.smt" -b "$ROOT_DIR/build" -o "$ROOT_DIR/build/tcp_echo" -- --mode server --port "$PORT"
