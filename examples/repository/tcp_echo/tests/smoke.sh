#!/usr/bin/env sh
set -eu

SMELT_BIN="${SMELT_BIN:-smelt}"
ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"

"$SMELT_BIN" check "$ROOT_DIR/src/main.smt"
"$SMELT_BIN" emit "$ROOT_DIR/src/main.smt" -o "$ROOT_DIR/build/out.c"
"$SMELT_BIN" build "$ROOT_DIR/src/main.smt" -b "$ROOT_DIR/build" -o "$ROOT_DIR/build/tcp_echo"
"$SMELT_BIN" run "$ROOT_DIR/src/main.smt" -b "$ROOT_DIR/build" -o "$ROOT_DIR/build/tcp_echo"

make -C "$ROOT_DIR" native-smoke PORT=19090 MSG="echo-ready"

echo "tcp_echo smoke passed"
