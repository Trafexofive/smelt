#!/usr/bin/env sh
set -eu

HELP_OUT="$(./build/smelt --help)"
echo "$HELP_OUT" | grep -q "usage: smelt <command>"
echo "$HELP_OUT" | grep -q "bind"

VER_OUT="$(./build/smelt --version)"
echo "$VER_OUT" | grep -q "smelt 0.1.0-draft"

./build/smelt check examples/micro/hello/main.smt >/dev/null
./build/smelt emit examples/micro/hello/main.smt -o build/smoke_micro.c >/dev/null
[ -f build/smoke_micro.c ]
grep -q 'printf("%s\\n", "hello from smelt micro example")' build/smoke_micro.c

RUN_OUT="$(./build/smelt run examples/micro/hello/main.smt)"
echo "$RUN_OUT" | grep -q "hello from smelt micro example"
if echo "$RUN_OUT" | grep -q "hello from generated smelt C"; then
    echo "unexpected placeholder output"
    exit 1
fi

echo "smoke tests passed"
