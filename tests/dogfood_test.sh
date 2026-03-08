#!/usr/bin/env sh
set -eu

SMELT_BIN="$(pwd)/build/smelt"
TMP_ROOT="$(mktemp -d)"
trap 'rm -rf "$TMP_ROOT"' EXIT INT TERM

# 1) Scaffold and use a real app project end-to-end.
"$SMELT_BIN" new "$TMP_ROOT/dogfood_app" --type app
(cd "$TMP_ROOT/dogfood_app" && "$SMELT_BIN" check)
(cd "$TMP_ROOT/dogfood_app" && "$SMELT_BIN" emit -o build/generated.c)
[ -f "$TMP_ROOT/dogfood_app/build/generated.c" ]
(cd "$TMP_ROOT/dogfood_app" && "$SMELT_BIN" build -o build/dogfood_app)
[ -x "$TMP_ROOT/dogfood_app/build/dogfood_app" ]
DOGFOOD_APP_OUT="$(cd "$TMP_ROOT/dogfood_app" && "$SMELT_BIN" run -- --dogfood)"
echo "$DOGFOOD_APP_OUT" | grep -q "hello from"

# 2) Scaffold and validate a library layout.
"$SMELT_BIN" new "$TMP_ROOT/dogfood_lib" --type lib
(cd "$TMP_ROOT/dogfood_lib" && "$SMELT_BIN" check)

# 3) Use in-repo examples as users would.
"$SMELT_BIN" check examples/micro/hello/main.smt
"$SMELT_BIN" build examples/micro/hello/main.smt -b "$TMP_ROOT/build_micro" -o "$TMP_ROOT/build_micro/hello"
[ -x "$TMP_ROOT/build_micro/hello" ]
DOGFOOD_MICRO_OUT="$("$SMELT_BIN" run examples/micro/hello/main.smt -b "$TMP_ROOT/build_micro_run" -o "$TMP_ROOT/build_micro_run/hello")"
echo "$DOGFOOD_MICRO_OUT" | grep -q "hello from smelt micro example"

# 4) Verify clean command against project config defaults.
(cd "$TMP_ROOT/dogfood_app" && "$SMELT_BIN" clean)
[ ! -d "$TMP_ROOT/dogfood_app/build" ]

echo "dogfood tests passed"
