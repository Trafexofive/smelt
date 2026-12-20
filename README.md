# Smelt

A statically typed, GC-managed language that transpiles to readable C. The compiler is C++98; the runtime is a
small set of C files linked into every program.

**Status:** MVP · v0.1 · checked 2026-12-20
Works: the compiler builds, the pipeline suite passes (13/13), the CLI tests pass, and programs that use
only the core language and the built-in runtime compile and run. Broken right now: anything that imports the
`string` module, and the runtime C tests. Both come from the March 2026 change that merged the runtime headers
into `smelt_runtime.h`. See Limitations.

## Build

Needs g++, gcc, GNU make and pthreads. Programs that use the TUI or raylib examples also need ncurses or raylib.

```sh
make                       # -> build/smelt
make test                  # pipeline + CLI suites (the runtime suite fails, see Limitations)
```

Run `build/smelt` from the repo build directory: it finds its runtime at `../src/runtime` next to the binary.
`make install` copies only the binary to `/usr/local/bin`, where it can't find the runtime, so an installed
`smelt` can check and emit but can't build.

## Run

```smelt
module main

instance Vec2 {
    f32 x
    f32 y

    f32 len2(self) {
        return self.x * self.x + self.y * self.y
    }
}

int main() {
    Vec2 v = Vec2(3.0, 4.0)
    print("len2 = {v.len2()}")
    return 0
}
```

```sh
./build/smelt run vec.smt
```

```text
len2 = 25.000000
```

Other commands: `check` (typecheck only), `emit` (print the generated C), `build`, `new` (scaffold an app, lib
or bare project from a template), `bind` (extern stubs from a C header), `clean`. `./build/smelt --help` lists
the flags.

## Language

- Types: `int`, `float`/`f32`, `str`, `bool`, `void`, and instance types.
- Local type inference (`x = 10`) or explicit types (`int x = 10`).
- Functions with the return type first, default arguments, member functions with `self`.
- Instances (structs with methods), constructors (`Vec2(3.0, 4.0)`), operator overloading.
- `if/else`, `while`, C-style `for` with `++`/`--`, `loop`.
- Modules: `import pkg.module`, `import pkg.*`. Maps (`{a: 1}`), `{expr}` string interpolation.
- Stdlib in `std/`: `io`, `string`, `math`, `shell`, `http`, `net`, `thread`, `channel`.
- Project config in `.smelt.yml` (`name`, `entry`, `build`, `cc`, `cflags`); builds cache in `.smeltcache/`.

Full reference: [`CHEATSHEET.md`](CHEATSHEET.md), [`docs/spec.md`](docs/spec.md), progress in
[`STATUS.md`](STATUS.md).

## Layout

```text
src/            compiler: frontend (lexer, parser), middle (resolver, IR passes), backend (C emitter), cli
src/runtime/    C runtime: GC, strings, arrays, maps, threads, channels, http, net, shell, os
std/            standard library in Smelt
examples/       sample programs and small projects
tests/          pipeline suites, CLI tests, runtime C tests
templates/      project template files
```

## Limitations

- `std/string.smt` still declares its externs from `smelt_str.h`, which no longer exists. Any program that
  imports `string` fails at the C compile step, so only 2 of the 13 programs at the top of `examples/` build
  (`array_assign`, `map_test`). Pointing that extern block at `smelt_runtime.h` brings it to 8 of 13.
- `make test-runtime` fails the same way: `tests/runtime_thread_channel_test.c` includes
  `runtime/smelt_channel.h`, which was merged away too.
- `make install` doesn't install the runtime (see Build).
- No LICENSE file yet.
