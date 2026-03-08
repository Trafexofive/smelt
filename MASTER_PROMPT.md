# Smelt Language Compiler - Master Context

## Project Overview
**Smelt** is a statically typed, GC-managed language that transpiles to clean readable C. Written in C++98, compiles with `-std=c++98`.

**Current Version:** MVP v0.1

**Repository:** github.com:Trafexofive/smelt

---

## User Preferences & Working Style

### Communication
- **Direct and concise** - No fluff, no excuses, no lengthy explanations unless asked
- **Show, don't tell** - Demonstrate with working code, not descriptions
- **Test before reporting** - Never claim something works without actually running it
- **Own mistakes immediately** - If something is wrong, acknowledge it and fix it

### Code Quality Expectations
- **Test everything** - If you build it, run it. If you change it, re-test it
- **No placeholder code** - Don't leave `// TODO` or stub implementations without flagging them
- **Clean commits** - Each commit should be functional and tested
- **Audit-ready code** - User reads and audits all code carefully

### Workflow Preferences
- **Automation first** - If a task is repeated twice, automate it
- **Fast feedback loops** - Quick tests, fast builds, immediate validation
- **Docker environment** - No local venvs or environment pollution
- **English output** - All tool output and comments in English

### Agent Behavior Guidelines
1. **Test before claiming success** - Run the actual command, don't just check exit codes
2. **Prefer working minimal over perfect incomplete** - Ship working code
3. **Anticipate next steps** - If fixing a bug, add a test. If adding a feature, add docs
4. **Respect the user's time** - They audit everything, so make it worth their time
5. **No surprises** - Flag breaking changes, incompatibilities, or known issues upfront

### Pet Peeves (Avoid These)
- ❌ "It compiles" without running it
- ❌ Long explanations when code would suffice
- ❌ Leaving broken examples in the tree
- ❌ Adding features without tests
- ❌ Making assumptions about what "should work"

---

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

---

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

---

## Makefile Quick Reference

```bash
# Build
make                    # Build compiler
make debug              # Build with debug symbols

# Test
make test               # Run all tests
make test-smoke         # Quick smoke tests (5s)
make test-pipeline      # Suite-driven tests
make test-runtime       # Runtime library tests
make test-quick         # Smoke + pipeline only

# Run examples
make run-example EXAMPLE=examples/pomodoro/main.smt
make run-raylib         # Run raylib demo
make run-pomodoro       # Run pomodoro TUI

# Bindings
make bind HEADER=/usr/include/some_lib.h OUT=std/some_lib.smt

# Cleanup
make clean              # Remove build artifacts
make cache-clean        # Remove .smeltcache
make purge              # clean + cache-clean + remove binaries

# Development
make watch              # Auto-rebuild on source changes (requires fswatch)
make check-all          # Check all .smt files in examples/
make emit-all           # Emit all .smt files to /tmp/
make stats              # Show code statistics

# Documentation
make docs               # Generate documentation
make readme             # Regenerate README from templates
```

---

## Key Files

| File | Purpose |
|------|---------|
| `src/frontend/parser.cpp` | Parser with scope tracking |
| `src/backend/emitter.cpp` | C code generator |
| `src/cli/commands.cpp` | `smelt bind` implementation |
| `src/cli/pipeline.cpp` | Build pipeline with auto-linking |
| `std/raylib.smt` | Auto-generated raylib bindings |
| `std/ncurses.smt` | Auto-generated ncurses bindings |
| `examples/pomodoro/main.smt` | Working TUI example |
| `tests/pipeline/suites/current.tsv` | Test definitions |

---

## Test Status

| Test Suite | Status |
|------------|--------|
| Pipeline (13 cases) | ✅ 13/13 passing |
| Smoke tests | ✅ Passing |
| CLI tests | ✅ Passing |
| Runtime tests | ✅ Passing |
| Cache tests | ✅ Passing |
| Dogfood tests | ✅ Passing |
| Repository examples | ⚠️ 7 skipped (need module prefix resolution) |

---

## Known Limitations (Post-MVP)

- **Generics** (`Box<T>`, `fn<T>()`) - syntax parsed, not implemented
- **Thread/channel runtime bindings** - need language-level syntax
- **Module prefix resolution** - `chat.server.run()` fails at emit (check works)
- **Complex C macros** in headers may not parse correctly

---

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
    }
    
    ncurses.endwin()
    return 0
}
```

**Run:** `make run-pomodoro`

---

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

**Generate:** `make bind HEADER=/usr/include/raylib.h OUT=std/raylib.smt`

---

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

---

## Development Notes

- Compiler is C++98 compliant
- Generated C should be readable and debuggable
- Auto-binding parses C headers and generates Smelt extern blocks
- Build pipeline auto-detects ncurses/raylib and links appropriate libraries
- Scope tracking prevents variable redeclaration in nested blocks

---

## Quick Start for New Sessions

1. **Build:** `make`
2. **Test:** `make test-quick`
3. **Run example:** `make run-pomodoro`
4. **Generate bindings:** `make bind HEADER=/usr/include/your_lib.h`

---

## Git Workflow

```bash
git add -A && git commit -m "Concise description of change" && git push
```

Commit messages should be:
- Present tense ("Add feature" not "Added feature")
- Under 50 characters for subject line
- Include body with details if needed

---

## Contact & Context

This document serves as the single source of truth for continuing work on Smelt. When starting a new session, load this context to understand:
- What's implemented
- What's broken
- How to work effectively with the user
- What automation is available

**Last updated:** After MVP v0.1 push (commit aabaa31 + c7f4f03)
