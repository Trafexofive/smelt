# Smelt Cheatsheet

## Core CLI

```sh
smelt --help
smelt --version
smelt check <entry.smt>
smelt emit  <entry.smt> -o build/out.c
smelt build <entry.smt> -b build -o build/app
smelt run   <entry.smt> -b build -o build/app -- --arg1 foo
smelt clean
smelt clean --all
```

## Useful Flags

```sh
--no-cache                 # bypass .smeltcache reuse
--verbose                  # show shell commands/cache events
--debug                    # C compile flags: -g -O0 -DDEBUG
--release                  # C compile flags: -O3 -DNDEBUG
--cc clang                 # choose C compiler
--cflags "-O2 -Wall"      # override C flags
```

## Project Scaffolding

```sh
smelt new myapp
smelt new mylib --type lib
smelt new baretoy --type bare
smelt new webapp --template http-app
smelt new toolx --template cli-tool
```

## Import Resolution Order

1. Relative to importing file
2. Project `src/`
3. `std/`

Examples:

```smelt
import app.server
import app.server as srv
import app.*
```

## Build Caching

- Check cache: `.smeltcache/check/*.ok`
- Emit/build cache: `.smeltcache/emit/*.c`
- Disable cache per command with `--no-cache`

## Repository Tests

```sh
make test                 # full suite
make test-escalation      # escalation syntax corpus
make test-examples        # repository examples end-to-end
make examples-list        # list repository examples
make example/tcp_echo     # run one repository example
make example/http_quickstart
make dogfood              # scaffold/build/run workflow
```

## Example Repos

- `examples/repository/tcp_echo`
- `examples/repository/http_quickstart`
- `examples/repository/cli_toolkit`
- `examples/repository/tui_ncurses_demo`

Each repo supports:

```sh
make check
make emit
make build
make run
make smoke
```

`http_quickstart` also supports native runtime demo:

```sh
cd examples/repository/http_quickstart
make native
make native-smoke
make run-server PORT=18081
make run-client PORT=18081
```

`tcp_echo` native runtime demo:

```sh
cd examples/repository/tcp_echo
make native
make native-smoke
make run-server PORT=19090
make run-client PORT=19090 MSG="hello"
```

## Runtime C APIs (Current)

- Threads/mutex/threadgroup: `src/runtime/smelt_thread.{h,c}`
- Channels: `src/runtime/smelt_channel.{h,c}`
- Strings: `src/runtime/smelt_str.{h,c}`
- Math: `src/runtime/smelt_math.{h,c}`
- HTTP socket helpers: `src/runtime/smelt_http.{h,c}`
- Shell exec helper: `src/runtime/smelt_shell.{h,c}`

## C Wrapping Foundation

- Global wrapper seed: `wrappers/ncurses.h`
- Smelt extern module: `std/ncurses.smt`
- Template wrapper output: `smelt new --template cli-tool`
