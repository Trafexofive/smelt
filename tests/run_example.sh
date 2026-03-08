#!/usr/bin/env sh
set -eu

print_usage() {
    cat <<USAGE 1>&2
usage: $0 <example-path>

Runs the Smelt pipeline against a single example, ensuring check/emit/build/run succeed and smoke hooks execute.
USAGE
}

if [ "$#" -ne 1 ]; then
    print_usage
    exit 1
fi

EXAMPLE_DIR="$1"
if [ ! -d "$EXAMPLE_DIR" ]; then
    echo "error: example directory not found: $EXAMPLE_DIR" >&2
    exit 1
fi

MAIN_SRC="$EXAMPLE_DIR/src/main.smt"
if [ ! -f "$MAIN_SRC" ]; then
    echo "error: missing src/main.smt in $EXAMPLE_DIR" >&2
    exit 1
fi

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
SMELT_BIN="${SMELT_BIN:-$ROOT_DIR/build/smelt}"
BUILD_DIR="$EXAMPLE_DIR/build"
OUT_C="$BUILD_DIR/out.c"
OUT_BIN="$BUILD_DIR/app"

mkdir -p "$BUILD_DIR"

"$SMELT_BIN" check "$MAIN_SRC"
"$SMELT_BIN" emit "$MAIN_SRC" -o "$OUT_C"
"$SMELT_BIN" build "$MAIN_SRC" -b "$BUILD_DIR" -o "$OUT_BIN"

RUN_OUT="$("$SMELT_BIN" run "$MAIN_SRC" -b "$BUILD_DIR" -o "$OUT_BIN")"
if echo "$RUN_OUT" | grep -q "hello from generated smelt C"; then
    echo "unexpected placeholder output: $EXAMPLE_DIR" >&2
    exit 1
fi

if [ -x "$EXAMPLE_DIR/tests/smoke.sh" ]; then
    SMELT_BIN="$SMELT_BIN" "$EXAMPLE_DIR/tests/smoke.sh"
fi
