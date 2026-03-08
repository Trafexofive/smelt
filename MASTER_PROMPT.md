# Smelt Language Compiler - Master Context Prompt

## Project Overview
**Smelt** is a statically typed, GC-managed language that transpiles to clean readable C. Written in C++98, it compiles with `-std=c++98`.

**Current Version:** MVP v0.1

## Core Features (IMPLEMENTED)

### Language Features
- **Type inference**: `x = 10` (infers int), `s = "hello"` (infers str)
- **Explicit types**: `int x = 10`, `str s = "hello"`, `f32 ratio = 3.14`
- **Functions**: Return type leading, default args, member functions with `self`
- **Control flow**: `if/else`, `while`, `for` (C-style with `++`/`--`), `loop`
- **Match statements**: `match x { 0 => ..., 1, 2 => ..., _ => ... }`
- **Instances**: Struct-like types with fields and methods
- **Arrays**: Literals `[1, 2, 3]`, indexing `arr[0]`, fixed-size `int[5]`
- **Pointers**: `int* ptr`, nullable `int?`
- **Maps**: `map<K,V>` syntax (void* backend)
- **const declarations**: `const NAME = value`
- **fn keyword**: Alias for `void` return type

### C Library Auto-Bindings (`smelt bind`)
```bash
./build/smelt bind /usr/include/raylib.h -o std/raylib.smt
./build/smelt bind /usr/include/ncurses.h -o std/ncurses.smt
```

**Features:**
- Proper C → Smelt type mapping (void, bool, f32, f64, i8, u8, etc.)
- Struct types pass through as opaque instance types
- extern blocks support variable declarations (`void* stdscr`)
- Auto-linking for ncurses and raylib in build pipeline

### CLI Commands
- `smelt check` - Typecheck only
- `smelt emit` - Generate C code
- `smelt build` - Transpile + compile
- `smelt run` - Build + execute
- `smelt new` - Scaffold projects
- `smelt bind` - Generate extern stubs from C headers
- `smelt clean` - Remove build artifacts

### Project Configuration
- `.smelt.yml` for project metadata (name, entry, build, cc, cflags)
- Caching with `.smeltcache/` for faster rebuilds

## Architecture

```
src/
├── core/       # AST, tokens, common types
├── frontend/   # Lexer, parser
├── middle/     # Resolver, IR passes
├── backend/    # C emitter
├── cli/        # Command implementations
└── runtime/    # C runtime (gc, str, thread, channel, etc.)

std/            # Standard library (.smt files)
examples/       # Example programs
tests/          # Test suite
```

## Build & Test

```bash
make                    # Build compiler
make test               # Run all tests
make test-smoke         # Quick smoke tests
make test-pipeline      # Suite-driven tests (13/13 passing)
make test-runtime       # Runtime library tests
./build/smelt run examples/pomodoro/main.smt  # Run Pomodoro TUI
./build/smelt run examples/raylib_hello/main.smt  # Run raylib demo
```

## Key Files

- `src/frontend/parser.cpp` - Parser with scope tracking for variables
- `src/backend/emitter.cpp` - C code generator
- `src/cli/commands.cpp` - `smelt bind` implementation
- `src/cli/pipeline.cpp` - Build pipeline with auto-linking
- `std/raylib.smt` - Auto-generated raylib bindings
- `std/ncurses.smt` - Auto-generated ncurses bindings
- `examples/pomodoro/main.smt` - Working TUI example

## Known Limitations (Post-MVP)

- Generics (`Box<T>`, `fn<T>()`) - syntax parsed, not implemented
- Thread/channel runtime bindings need language-level syntax
- Some complex C macros in headers may not parse correctly

## Test Status
- ✅ 13/13 pipeline tests passing
- ✅ Smoke tests passing
- ✅ CLI tests passing
- ✅ Runtime tests passing
- ✅ Cache tests passing
- ✅ Dogfood tests passing

## Example: Pomodoro TUI

```smelt
module main

import ncurses

const WORK_SECS = 25 * 60
const BREAK_SECS = 5 * 60

fn draw_screen(void* win, int mins, int secs, int work_mode) {
    ncurses.wclear(win)
    ncurses.mvwaddstr(win, 2, 15, "=== POMODORO TIMER ===")
    // ... display logic
}

int main() {
    ncurses.initscr()
    ncurses.cbreak()
    ncurses.noecho()
    ncurses.keypad(ncurses.stdscr, true)
    
    int total_secs = WORK_SECS
    int work_mode = 1
    
    while work_mode {
        draw_screen(ncurses.stdscr, total_secs / 60, total_secs % 60, work_mode)
        int ch = ncurses.wgetch(ncurses.stdscr)
        if ch == 113 { break }  // 'q'
        // ... handle input
    }
    
    ncurses.endwin()
    return 0
}
```

## Example: C Library Binding

```smelt
// std/raylib.smt (auto-generated)
module raylib

extern "raylib.h" {
    void InitWindow(int width, int height, str title)
    void CloseWindow()
    bool WindowShouldClose()
    void BeginDrawing()
    void EndDrawing()
    void ClearBackground(int color)
    void DrawText(str text, int posX, int posY, int fontSize, int color)
    void* stdscr  // Variable declaration support
}
```

## Usage Patterns

### Using Auto-Bound Libraries
```smelt
module main

import raylib

int main() {
    raylib.InitWindow(800, 600, "My App")
    while !raylib.WindowShouldClose() {
        raylib.BeginDrawing()
        raylib.ClearBackground(RAYWHITE)
        raylib.DrawText("Hello!", 100, 100, 20, BLACK)
        raylib.EndDrawing()
    }
    raylib.CloseWindow()
    return 0
}
```

### Type Inference vs Explicit
```smelt
// Inferred
x = 10           // int
s = "hello"      // str
ratio = 3.14     // f32
flag = true      // bool

// Explicit
int x = 10
str s = "hello"
f32 ratio = 3.14
bool flag = true
```

## Development Notes

- Compiler is C++98 compliant
- Generated C should be readable and debuggable
- Auto-binding parses C headers and generates Smelt extern blocks
- Build pipeline auto-detects ncurses/raylib and links appropriate libraries
- Scope tracking prevents variable redeclaration in nested blocks
