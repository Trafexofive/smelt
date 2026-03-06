#!/usr/bin/env sh
set -eu

SMELT_BIN="${SMELT_BIN:-$(pwd)/build/smelt}"
DEFAULT_ROOT="examples/repository"

run_repo() {
    repo_dir="$1"
    echo "[repo] $repo_dir"

    "$SMELT_BIN" check "$repo_dir/src/main.smt"
    "$SMELT_BIN" emit "$repo_dir/src/main.smt" -o "$repo_dir/build/out.c"
    "$SMELT_BIN" build "$repo_dir/src/main.smt" -b "$repo_dir/build" -o "$repo_dir/build/app"
    "$SMELT_BIN" run "$repo_dir/src/main.smt" -b "$repo_dir/build" -o "$repo_dir/build/app"

    if [ -x "$repo_dir/tests/smoke.sh" ]; then
        SMELT_BIN="$SMELT_BIN" "$repo_dir/tests/smoke.sh"
    fi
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
    run_repo "$DEFAULT_ROOT/tcp_echo"
    run_repo "$DEFAULT_ROOT/http_quickstart"
    run_repo "$DEFAULT_ROOT/cli_toolkit"
    run_repo "$DEFAULT_ROOT/tui_ncurses_demo"
    run_repo "$DEFAULT_ROOT/stdlib_qol"
fi

echo "repository example tests passed"
