# Smelt Language - Current Status & Roadmap

**Version:** 0.1.0-draft  
**Date:** March 2026

---

## ✅ MVP v0.1.0 - COMPLETE

### Core Language Features
- [x] Type inference for local variables (`x = 10`)
- [x] Explicit type declarations (`int x = 10`, `f32 x = 3.14`)
- [x] Function declarations with return type leading syntax
- [x] Default function arguments
- [x] C-style for loops (`for i = 0; i < 10; i++`)
- [x] While loops, if/else chains
- [x] Instance declarations (structs)
- [x] Instance methods with `self` parameter
- [x] Instance constructors (`Vec2.new(x, y)`)
- [x] Operator overloading (`+`, `-`, `*`, `/`, `==`, etc.)
- [x] Module imports (`import pkg.module`)
- [x] Args blocks for CLI arguments
- [x] Comptime blocks (basic)
- [x] Const declarations

### Standard Library
- [x] `io.print()` with format specifier detection
- [x] `string` module - full string manipulation (format, pad, substr, repeat, etc.)
- [x] `math` module - basic math utilities
- [x] `shell` module - shell command execution
- [x] `http` module - HTTP server/client bindings
- [x] `net` module - TCP socket bindings
- [x] `thread` module - pthread bindings
- [x] `channel` module - bounded FIFO channels
- [x] `os` module - OS utilities (sleep, etc.)
- [x] `ncurses` module - terminal UI bindings (auto-generated)
- [x] `raylib` module - game dev bindings (auto-generated)

### C Auto-Binding System (`smelt bind`)
**Tested and working with:**
- [x] `math.h` - C math library
- [x] `stdlib.h` - Standard library
- [x] `pthread.h` - POSIX threads
- [x] `curl/curl.h` - HTTP client (libcurl)
- [x] `microhttpd.h` - HTTP server (libmicrohttpd)
- [x] `zlib.h` - Compression
- [x] `ncurses.h` - Terminal UI
- [x] `raylib.h` - Game development

**Type mapping:**
- `void` → `void`
- `bool`, `_Bool` → `bool`
- `char*` → `str`
- `int`, `long`, etc. → `int`, `i64`, `uint`, etc.
- `float`, `double` → `f32`, `f64`
- Structs → Instance types (passthrough)
- Pointers → `any`

### CLI Commands
- [x] `smelt check` - Typecheck only
- [x] `smelt emit` - Generate C code
- [x] `smelt build` - Transpile + compile
- [x] `smelt run` - Build + execute
- [x] `smelt new` - Scaffold projects
- [x] `smelt bind` - Generate extern stubs from C headers
- [x] `smelt clean` - Remove build artifacts
- [x] `--help`, `--version`, `--verbose`, `--no-cache`

### Project System
- [x] `.smelt.yml` configuration
- [x] Build caching (`.smeltcache/`)
- [x] Module resolution (relative, `src/`, `std/`)
- [x] Import cycle detection

### Test Suite
- [x] 13/13 pipeline tests passing
- [x] Smoke tests
- [x] Runtime tests (thread/channel stress)
- [x] Cache tests
- [x] Dogfood tests (scaffold/build/run cycle)

### Repository Examples Working
- [x] `cli_toolkit` - CLI utility starter
- [x] `tcp_echo` - TCP chat example
- [ ] `gateway_stack` - Needs post-MVP features
- [ ] `http_quickstart` - Needs post-MVP features
- [ ] `stdlib_qol` - Needs post-MVP features
- [ ] `task_orchestrator` - Needs post-MVP features
- [ ] `tui_ncurses_demo` - Needs ncurses testing

---

## 🔧 POST-MVP ROADMAP

### High Priority (v0.2.0)
1. **Import module codegen** - Emit imported module functions to C
   - Currently `chat.server.run()` works but imported types need better handling
   - Blocks: `gateway_stack`, `http_quickstart`

2. **Nullable types proper codegen** - `int?` → pointer conversion
   - Currently parses but emits invalid C
   - Needed for: error handling patterns

3. **For-in-range loops** - `for i in 1..=20`
   - Syntax exists but not implemented
   - Example: `level_06_threads_channels` uses this

4. **Arrays** - `T[]`, `T[N]` literals and indexing
   - Parser support exists, codegen incomplete
   - Critical for: collections, buffers

5. **Lambda expressions** - `(int x) -> x * x`
   - Needed for: `thread.spawn()`, callbacks
   - Example: `level_06_threads_channels` uses lambdas

### Medium Priority (v0.3.0)
6. **Generic types and functions** - `Box<T>`, `fn max<T>(T a, T b)`
   - Syntax parsed, not implemented
   - Example: `level_03_generics`

7. **Match statements** - `match x { 0 => ..., _ => ... }`
   - Cleaner than if/else chains

8. **First-class functions** - Function pointers, callbacks
   - Needed for: event handlers, higher-order functions

9. **Multiple return values** - `int, str fn()`
   - Go-style error returns

10. **Break/continue with labels** - Labeled loop control
    - Clean nested loop exit

### Lower Priority (v0.4.0+)
11. **Instance inheritance** - Not planned for MVP
12. **Interfaces/protocols** - Contract-based polymorphism
13. **Type aliases** - `type UserId = int`
14. **Annotations** - `@inline`, `@export`
15. **Formatter** - `smelt fmt`
16. **Doc generation** - `smelt doc`

---

## 📊 METRICS

| Category | Complete | In Progress | Planned | % Done |
|----------|----------|-------------|---------|--------|
| Core Language | 17 | 0 | 11 | 61% |
| Types | 6 | 0 | 6 | 50% |
| Instances | 8 | 0 | 2 | 80% |
| Imports/Modules | 5 | 1 | 1 | 71% |
| CLI | 11 | 0 | 3 | 79% |
| Runtime | 8 | 0 | 0 | 100% |
| Tests | 6 | 0 | 0 | 100% |
| Auto-binding | 8 | 0 | ∞ | N/A |
| **Overall** | **69** | **1** | **23** | **75%** |

---

## 🎯 NEXT SPRINT GOALS

1. Fix import module codegen (unblocks 4 repo examples)
2. Implement for-in-range loops
3. Add lambda expression support
4. Enable `gateway_stack` and `http_quickstart` examples
5. Write comprehensive auto-binding tests

---

## 📝 KNOWN LIMITATIONS

### Type Inference
- Operator return values need explicit types: `Vec2 v3 = v1 + v2`
- Being improved incrementally

### String Concatenation
- Chained `+` works: `"a" + b + "c"` → `smelt_str_concat_raw(smelt...`
- Type inference for string functions now working

### Module Prefix Resolution
- `chat.server.run()` → `run()` ✓
- Imported module types need better handling

### `*` Operator
- Conflicts with pointer syntax in parser
- Workaround: use method names like `mul()` instead

---

## 🚀 QUICK START

```bash
# Build
make

# Test
make test

# Generate bindings
./build/smelt bind /usr/include/curl/curl.h -o std/curl.smt

# Run example
./build/smelt run examples/tui_demo.smt
```

---

## 📚 EXAMPLES

### Operator Overloading
```smelt
instance Vec2 {
    f32 x
    f32 y

    Vec2 +(self, Vec2 other) {
        return Vec2.new(self.x + other.x, self.y + other.y)
    }
}

v1 = Vec2.new(1.0, 2.0)
v2 = Vec2.new(3.0, 4.0)
v3 = v1 + v2  // Vec2_add(&v1, &v2)
```

### String Utilities
```smelt
import string

print(string.format_int(42))           // "42"
print(string.pad_left("7", 3, "0"))    // "007"
print(string.repeat("-", 10))          // "----------"
print(string.center("X", 5, " "))      // "  X  "
```

### Auto-Binding
```smelt
// Generated by: smelt bind /usr/include/curl/curl.h -o std/curl.smt
module curl

extern "curl.h" {
    int curl_easy_init()
    int curl_easy_setopt(int curl, int option, str param)
    int curl_easy_perform(int curl)
}

// Usage
import curl

int main() {
    curl = curl_easy_init()
    curl_easy_setopt(curl, "url", "https://example.com")
    curl_easy_perform(curl)
    return 0
}
```
