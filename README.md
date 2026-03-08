# Smelt

Smelt language compiler/transpiler.

**MVP v0.1** — A statically typed, GC-managed language that transpiles to clean readable C.

## MVP Features

### Core Language
- **Types**: `int`, `float`, `str`, `bool`, `void`, and instance types
- **Variables**: Type inference and explicit type declarations
- **Functions**: Return type leading syntax, default arguments, member functions
- **Control Flow**: `if/else`, `while`, `for` (classic C-style with `++`/`--`), `loop`
- **Instances**: Struct-like types with fields and methods, including `self` parameter
- **Modules**: `import` statements with wildcard support (`import pkg.*`)
- **Member Access**: Dot notation for field/method access (`obj.field`, `obj.method()`)

### Standard Library
- `io`: `print()` builtin
- `string`: String utilities
- `math`: Math utilities (`clamp`)
- `shell`: Shell command execution
- `http`: HTTP server/client bindings
- `net`: TCP networking
- `thread`: pthread-backed threading
- `channel`: Bounded FIFO channels

### CLI Commands
- `smelt check` — Typecheck only
- `smelt emit` — Generate C code
- `smelt build` — Transpile and compile
- `smelt run` — Build and execute
- `smelt new` — Scaffold new projects
- `smelt bind` — Generate extern stubs from C headers
- `smelt clean` — Remove build artifacts

### Project Configuration
- `.smelt.yml` for project metadata (`name`, `entry`, `build`, `cc`, `cflags`)
- Caching with `.smeltcache/` for faster rebuilds

## Build

```sh
make
./build/smelt --help
```

## Test

```sh
make test           # Run full test suite
make test-smoke     # Quick smoke tests
make test-pipeline  # Suite-driven compiler tests
make test-runtime   # Runtime library tests
make dogfood        # Test scaffolding commands
```

## Example

```smelt
module main

instance Vec2 {
    f32 x
    f32 y

    f32 len(self) {
        return self.x * self.x + self.y * self.y
    }
}

int main() {
    v = Vec2.new(3.0, 4.0)
    print(v.len())
    return 0
}
```

## Layout

- `src/` — Compiler source (C++98)
- `src/runtime/` — Runtime C support files
- `std/` — Standard library `.smt` files
- `examples/` — Example programs
- `tests/` — Test suite
- `docs/` — Language specification
