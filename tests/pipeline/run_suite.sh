#!/usr/bin/env sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
# shellcheck source=tests/pipeline/bin/testlib.sh
. "${SCRIPT_DIR}/bin/testlib.sh"

if [ "$#" -eq 0 ]; then
    set -- "${SMELT_SUITE_DIR}/current.tsv"
fi

total=0
passed=0
failed=0

for suite in "$@"; do
    if [ ! -f "${suite}" ]; then
        printf 'suite file not found: %s\n' "${suite}" >&2
        exit 1
    fi

    while IFS="$(printf '\t')" read -r case_id mode expect target notes; do
        [ -z "${case_id}" ] && continue
        case "${case_id}" in
            \#*) continue ;;
        esac

        total=$((total + 1))

        if run_case "${case_id}" "${mode}" "${expect}" "${target}"; then
            passed=$((passed + 1))
            printf '[PASS] %s\n' "${case_id}"
        else
            failed=$((failed + 1))
            printf '[FAIL] %s (%s %s expect=%s)\n' "${case_id}" "${mode}" "${target}" "${expect}"
            printf '       log: %s/%s.log\n' "${SMELT_LOG_DIR}" "${case_id}"
            if [ "${SMELT_FAIL_FAST}" = "1" ]; then
                break
            fi
        fi
    done < "${suite}"
done

printf '\nSummary: total=%s passed=%s failed=%s\n' "${total}" "${passed}" "${failed}"

if [ "${failed}" -ne 0 ]; then
    exit 1
fi
