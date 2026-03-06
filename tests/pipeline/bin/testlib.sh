#!/usr/bin/env sh
set -eu

suite_dir_default="tests/pipeline/suites"

: "${SMELT_BIN:=./build/smelt}"
: "${SMELT_FAIL_FAST:=0}"
: "${SMELT_VERBOSE:=0}"
: "${SMELT_STRICT_XPASS:=0}"
: "${SMELT_SUITE_DIR:=${suite_dir_default}}"
: "${SMELT_LOG_DIR:=build/test-logs}"

mkdir -p "${SMELT_LOG_DIR}"

run_case() {
    case_id="$1"
    mode="$2"
    expect="$3"
    target="$4"

    logfile="${SMELT_LOG_DIR}/${case_id}.log"

    if [ "${SMELT_VERBOSE}" = "1" ]; then
        printf '[run] %s %s %s\n' "${mode}" "${target}" "(expect=${expect})"
    fi

    set +e
    "${SMELT_BIN}" "${mode}" "${target}" >"${logfile}" 2>&1
    status=$?
    set -e

    outcome=""
    if [ "${status}" -eq 0 ]; then
        outcome="pass"
    else
        outcome="fail"
    fi

    case "${expect}" in
        pass)
            [ "${outcome}" = "pass" ] && return 0 || return 1
            ;;
        fail)
            [ "${outcome}" = "fail" ] && return 0 || return 1
            ;;
        xfail)
            if [ "${outcome}" = "fail" ]; then
                return 0
            fi
            if [ "${SMELT_STRICT_XPASS}" = "1" ]; then
                return 1
            fi
            return 0
            ;;
        *)
            printf 'invalid expect value: %s\n' "${expect}" >&2
            return 1
            ;;
    esac
}
