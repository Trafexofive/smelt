# Test Pipeline

Configurable suite-based test runner for Smelt.

## Run

```sh
./tests/pipeline/run_suite.sh
./tests/pipeline/run_suite.sh tests/pipeline/suites/current.tsv
./tests/pipeline/run_suite.sh tests/pipeline/suites/escalation.tsv
```

## Suite Format

Tab-separated fields:

1. `case_id`
2. `mode` (`check` or `emit`)
3. `expect` (`pass`, `fail`, `xfail`)
4. `target` (`.smt` file)
5. `notes` (optional)

## Config

Environment variables:

- `SMELT_BIN` (default `./build/smelt`)
- `SMELT_FAIL_FAST` (`0|1`, default `0`)
- `SMELT_VERBOSE` (`0|1`, default `0`)
- `SMELT_STRICT_XPASS` (`0|1`, default `0`)
- `SMELT_LOG_DIR` (default `build/test-logs`)
- `SMELT_SUITE_DIR` (default `tests/pipeline/suites`)
