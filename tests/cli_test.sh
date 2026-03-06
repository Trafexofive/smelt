#!/usr/bin/env sh
set -eu

SMELT_BIN="$(pwd)/build/smelt"
TMP_ROOT="$(mktemp -d)"
trap 'rm -rf "$TMP_ROOT"' EXIT INT TERM

# new + check/build/run/clean in generated app
"$SMELT_BIN" new "$TMP_ROOT/demo_app" --type app
[ -f "$TMP_ROOT/demo_app/Makefile" ]
"$SMELT_BIN" check "$TMP_ROOT/demo_app/src/main.smt"
"$SMELT_BIN" build "$TMP_ROOT/demo_app/src/main.smt" -b "$TMP_ROOT/demo_app/build" -o "$TMP_ROOT/demo_app/build/demo"
"$SMELT_BIN" run "$TMP_ROOT/demo_app/src/main.smt" -b "$TMP_ROOT/demo_app/build" -o "$TMP_ROOT/demo_app/build/demo" -- --ping
(cd "$TMP_ROOT/demo_app" && "$SMELT_BIN" clean --verbose)

# emit with custom output path
"$SMELT_BIN" emit examples/micro/hello/main.smt -o "$TMP_ROOT/custom/out.c"
[ -f "$TMP_ROOT/custom/out.c" ]

# new bare scaffold
"$SMELT_BIN" new "$TMP_ROOT/demo_bare" --type bare
[ -f "$TMP_ROOT/demo_bare/main.smt" ]
[ -f "$TMP_ROOT/demo_bare/.smeltconf" ]

"$SMELT_BIN" new "$TMP_ROOT/demo_http" --template http-app
[ -f "$TMP_ROOT/demo_http/src/main.smt" ]
grep -q "import http" "$TMP_ROOT/demo_http/src/main.smt"

"$SMELT_BIN" new "$TMP_ROOT/demo_cli" --template cli-tool
[ -f "$TMP_ROOT/demo_cli/wrappers/ncurses.h" ]
[ -f "$TMP_ROOT/demo_cli/extern/ncurses.smt" ]

echo "cli tests passed"
