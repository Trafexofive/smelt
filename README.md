# Smelt

Smelt language compiler/transpiler.

Current focus:
- C++98 compiler pipeline skeleton
- Layered architecture (`core -> frontend -> middle -> backend`)
- CLI command surface (`new`, `build`, `run`, `check`, `emit`, `clean`)

## Build

```sh
make
./build/smelt --help
```

## Test

```sh
make test
make test-escalation
make dogfood
```

Configurable pipeline knobs:

- `SMELT_BIN` compiler path (default `./build/smelt`)
- `SMELT_FAIL_FAST=1` stop on first failing case
- `SMELT_STRICT_XPASS=1` fail when an `xfail` case unexpectedly passes
- `SMELT_VERBOSE=1` print command-level case execution

CLI status:

- Implemented: `new`, `build`, `run`, `check`, `emit`, `clean`
- Config defaults are read from `.smeltconf` when present (`name`, `entry`, `build`, `cc`, `cflags`)
- `make dogfood` exercises real scaffold/build/run/clean flows in temp projects

## Layout

- `src/` compiler source
- `src/runtime/` runtime C support files
- `std/` standard library `.smt` files
- `examples/` folder-based micro and repository-style examples
- `tests/pipeline/` suite-driven, configurable compiler test harness
- `docs/spec.md` language specification draft
