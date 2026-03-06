#!/usr/bin/env sh
set -eu

SMELT_BIN="${SMELT_BIN:-$(pwd)/build/smelt}"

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

run_repo examples/repository/tcp_echo
run_repo examples/repository/http_quickstart
run_repo examples/repository/cli_toolkit
run_repo examples/repository/tui_ncurses_demo

echo "repository example tests passed"
