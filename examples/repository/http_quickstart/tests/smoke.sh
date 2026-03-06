#!/usr/bin/env sh
set -eu

SMELT_BIN="${SMELT_BIN:-smelt}"
ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"

"$SMELT_BIN" check "$ROOT_DIR/src/main.smt"
"$SMELT_BIN" emit "$ROOT_DIR/src/main.smt" -o "$ROOT_DIR/build/out.c"
"$SMELT_BIN" build "$ROOT_DIR/src/main.smt" -b "$ROOT_DIR/build" -o "$ROOT_DIR/build/http_quickstart"
"$SMELT_BIN" run "$ROOT_DIR/src/main.smt" -b "$ROOT_DIR/build" -o "$ROOT_DIR/build/http_quickstart"

make -C "$ROOT_DIR" native-smoke PORT=18081

echo "http_quickstart smoke passed"
