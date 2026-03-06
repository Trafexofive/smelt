#!/usr/bin/env sh
set -eu

SMELT_BIN="${SMELT_BIN:-$(pwd)/build/smelt}"
ROOT="examples/repository"

start_all="$(date +%s)"
count=0

for repo in "$ROOT"/*; do
    [ -d "$repo" ] || continue
    t0="$(date +%s)"
    bench_out="$repo/build/app_bench"
    "$SMELT_BIN" check "$repo/src/main.smt" >/dev/null
    "$SMELT_BIN" build "$repo/src/main.smt" -b "$repo/build" -o "$bench_out" >/dev/null
    "$SMELT_BIN" run "$repo/src/main.smt" -b "$repo/build" -o "$bench_out" >/dev/null
    t1="$(date +%s)"
    echo "[bench] ${repo##*/}: $((t1 - t0))s"
    count=$((count + 1))
done

end_all="$(date +%s)"
echo "[bench] total examples=$count total_time=$((end_all - start_all))s"
