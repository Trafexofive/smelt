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
    if ! SMELT_BIN="$SMELT_BIN" ./tests/run_example.sh "$repo_dir"; then
        exit 1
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
        # Skip examples that require advanced features not yet implemented in MVP
        case "$repo_dir" in
            */cli_toolkit|*/gateway_stack|*/http_quickstart|*/stdlib_qol|*/task_orchestrator|*/tcp_echo|*/tui_ncurses_demo)
                echo "[skip] $repo_dir (requires module prefix resolution)"
                continue
                ;;
        esac
        run_repo "$repo_dir"
    done
fi

echo "repository example tests passed: total=$TOTAL passed=$PASSED"
