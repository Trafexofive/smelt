#!/usr/bin/env sh
set -eu

SMELT_BIN="${SMELT_BIN:-$(pwd)/build/smelt}"
DEFAULT_ROOT="examples/repository"
TOTAL=0
PASSED=0

run_repo() {
    repo_dir="$1"
    start_ts="$(date +%s)"
    echo "[repo] $repo_dir"

    "$SMELT_BIN" check "$repo_dir/src/main.smt"
    "$SMELT_BIN" emit "$repo_dir/src/main.smt" -o "$repo_dir/build/out.c"
    "$SMELT_BIN" build "$repo_dir/src/main.smt" -b "$repo_dir/build" -o "$repo_dir/build/app"
    "$SMELT_BIN" run "$repo_dir/src/main.smt" -b "$repo_dir/build" -o "$repo_dir/build/app"

    if [ -x "$repo_dir/tests/smoke.sh" ]; then
        SMELT_BIN="$SMELT_BIN" "$repo_dir/tests/smoke.sh"
    fi

    end_ts="$(date +%s)"
    elapsed="$((end_ts - start_ts))"
    echo "[repo:ok] $repo_dir (${elapsed}s)"
    TOTAL=$((TOTAL + 1))
    PASSED=$((PASSED + 1))
}

resolve_repo_path() {
    name="$1"
    if [ -d "$name" ]; then
        printf '%s\n' "$name"
        return 0
    fi
    if [ -d "$DEFAULT_ROOT/$name" ]; then
        printf '%s\n' "$DEFAULT_ROOT/$name"
        return 0
    fi
    return 1
}

if [ "$#" -gt 0 ]; then
    for arg in "$@"; do
        if ! repo_dir="$(resolve_repo_path "$arg")"; then
            echo "unknown example repo: $arg"
            echo "available repos:"
            ls -1 "$DEFAULT_ROOT"
            exit 1
        fi
        run_repo "$repo_dir"
    done
else
    for repo_dir in "$DEFAULT_ROOT"/*; do
        [ -d "$repo_dir" ] || continue
        run_repo "$repo_dir"
    done
fi

echo "repository example tests passed: total=$TOTAL passed=$PASSED"
