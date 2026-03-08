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
CLI_RUN_OUT="$("$SMELT_BIN" run "$TMP_ROOT/demo_app/src/main.smt" -b "$TMP_ROOT/demo_app/build" -o "$TMP_ROOT/demo_app/build/demo" -- --ping)"
echo "$CLI_RUN_OUT" | grep -q "hello from"
if echo "$CLI_RUN_OUT" | grep -q "hello from generated smelt C"; then
    echo "unexpected placeholder output"
    exit 1
fi
(cd "$TMP_ROOT/demo_app" && "$SMELT_BIN" clean --verbose)

# emit with custom output path
"$SMELT_BIN" emit examples/micro/hello/main.smt -o "$TMP_ROOT/custom/out.c"
[ -f "$TMP_ROOT/custom/out.c" ]
grep -q 'printf("%s\\n", "hello from smelt micro example")' "$TMP_ROOT/custom/out.c"

# new bare scaffold
"$SMELT_BIN" new "$TMP_ROOT/demo_bare" --type bare
[ -f "$TMP_ROOT/demo_bare/main.smt" ]
[ -f "$TMP_ROOT/demo_bare/.smelt.yml" ]

"$SMELT_BIN" new "$TMP_ROOT/demo_http" --template http-app
[ -f "$TMP_ROOT/demo_http/src/main.smt" ]
grep -q "import http" "$TMP_ROOT/demo_http/src/main.smt"

"$SMELT_BIN" new "$TMP_ROOT/demo_cli" --template cli-tool
[ -f "$TMP_ROOT/demo_cli/wrappers/ncurses.h" ]
[ -f "$TMP_ROOT/demo_cli/extern/ncurses.smt" ]

# bind from C header to smelt extern module
cat > "$TMP_ROOT/bind_demo.h" << 'EOF'
#ifndef BIND_DEMO_H
#define BIND_DEMO_H

int add(int a, int b);
const char* greet(const char* name);

double
avg(double a,
    double b);

#endif
EOF

"$SMELT_BIN" bind "$TMP_ROOT/bind_demo.h" -o "$TMP_ROOT/bind_demo.smt" --module extern.bind_demo
[ -f "$TMP_ROOT/bind_demo.smt" ]
grep -q 'module extern.bind_demo' "$TMP_ROOT/bind_demo.smt"
grep -q 'extern "bind_demo.h"' "$TMP_ROOT/bind_demo.smt"
grep -q 'int add(int a, int b)' "$TMP_ROOT/bind_demo.smt"
grep -q 'str greet(str name)' "$TMP_ROOT/bind_demo.smt"
grep -q 'f64 avg(f64 a, f64 b)' "$TMP_ROOT/bind_demo.smt"

echo "cli tests passed"
