#!/usr/bin/env sh
set -eu

./build/smelt --help >/dev/null
./build/smelt --version >/dev/null
./build/smelt check examples/micro/hello/main.smt >/dev/null
./build/smelt emit examples/micro/hello/main.smt >/dev/null

echo "smoke tests passed"
