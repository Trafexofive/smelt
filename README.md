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
make test-runtime
make test-cache-module
make test-examples
make examples-list
make example/tcp_echo
```

Configurable pipeline knobs:

- `SMELT_BIN` compiler path (default `./build/smelt`)
- `SMELT_FAIL_FAST=1` stop on first failing case
- `SMELT_STRICT_XPASS=1` fail when an `xfail` case unexpectedly passes
- `SMELT_VERBOSE=1` print command-level case execution

Compiler caching:

- `.smeltcache/check/*.ok` caches successful `smelt check` inputs
- `.smeltcache/emit/*.c` caches generated C for `emit/build/run`
- disable per-invocation with `--no-cache`
- use `--verbose` to print cache hit/miss traces

CLI status:

- Implemented: `new`, `build`, `run`, `check`, `emit`, `clean`
- Config defaults are read from `.smeltconf` when present (`name`, `entry`, `build`, `cc`, `cflags`)
- `make dogfood` exercises real scaffold/build/run/clean flows in temp projects
- `smelt new` templates: `default`, `http-app`, `cli-tool`

Runtime status:

- pthread-backed `thread`, `threadgroup`, `mutex` implemented in `src/runtime/smelt_thread.c`
- bounded FIFO `channel` implemented in `src/runtime/smelt_channel.c`
- utility/runtime helpers available for `str`, `math`, and `http` in `src/runtime/`
- `make test-runtime` compiles and runs concurrent runtime stress tests

Module/import status:

- `import` resolution follows source-relative, `src/`, then `std/`
- `check/emit/build/run` now parse transitive imported modules before continuing
- wildcard imports are supported (`import pkg.*`)
- import cycle detection reports explicit dependency cycles

C wrapper foundation:

- stdlib extern wrappers include `std/http.smt`, `std/shell.smt`, and `std/ncurses.smt`
- `cli-tool` scaffolding creates `wrappers/ncurses.h` and `extern/ncurses.smt`

## Layout

- `src/` compiler source
- `src/runtime/` runtime C support files
- `std/` standard library `.smt` files
- `examples/` folder-based micro and repository-style examples
- `tests/pipeline/` suite-driven, configurable compiler test harness
- `docs/spec.md` language specification draft
