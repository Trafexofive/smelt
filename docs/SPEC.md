# Smelt Language Specification
> Draft v0.1 — in flux  
> Statically typed, GC-managed, transpiles to clean readable C  
> Compiler: C++98 — Binary: `smelt` — Extension: `.smt`

---

## Table of Contents

1. [Identity](#identity)
2. [Types](#types)
3. [Variables](#variables)
4. [Functions](#functions)
5. [Control Flow](#control-flow)
6. [Instances](#instances)
7. [Generics](#generics)
8. [Collections](#collections)
9. [Strings](#strings)
10. [Memory & GC](#memory--gc)
11. [Errors](#errors)
12. [Modules](#modules)
13. [C Interop](#c-interop)
14. [Threads](#threads)
15. [Comptime](#comptime)
16. [Program Args](#program-args)
17. [Compiler Architecture](#compiler-architecture)
18. [Transpiler CLI](#transpiler-cli)
19. [Error Reporting](#error-reporting)
20. [Code Style](#code-style)
21. [Adding Features](#adding-features)
22. [Implementation Status](#implementation-status)
23. [Grammar](#grammar)
24. [Open Questions](#open-questions)

---

## Identity

**Smelt.** You put ore in. Steel comes out.

- Feels like scripting. Outputs C you could have written yourself on a good day.
- Readable, debuggable transpiled C — that is the moat. The output should never embarrass you.
- GC by default (Boehm). Raw pointers available for interop. No borrow checker, no ownership hell.
- Minimum keywords. If a keyword can be cut without ambiguity, cut it.
- No inheritance. Compose, don't extend. Structs all the way down.
- C-flavored syntax — familiar to anyone who has written C or C++. Not alien.
- The compiler is written in C++98. No modern STL abuse. Builds with `-std=c++98` and nothing else.

---

## Types

### Primitives

| Type   | Alias   | Notes                              |
|--------|---------|------------------------------------|
| `i8`   |         | 8-bit signed                       |
| `i16`  |         | 16-bit signed                      |
| `i32`  | `int`   | 32-bit signed                      |
| `i64`  |         | 64-bit signed                      |
| `u8`   | `byte`  | 8-bit unsigned — raw memory        |
| `u16`  |         | 16-bit unsigned                    |
| `u32`  | `uint`  | 32-bit unsigned                    |
| `u64`  |         | 64-bit unsigned                    |
| `f32`  | `float` | 32-bit float                       |
| `f64`  |         | 64-bit float                       |
| `bool` |         | `true` / `false`                   |
| `char` |         | single UTF-8 codepoint             |
| `str`  |         | managed UTF-8 string, GC-backed    |
| `void` |         | no return value                    |
| `any`  |         | typed `void*` — escape hatch, use sparingly |

### Compound Types

| Syntax     | Meaning                                   |
|------------|-------------------------------------------|
| `T[]`      | dynamic array, GC-backed                  |
| `T[N]`     | fixed-size array, stack-allocated         |
| `map<K,V>` | hash map, GC-backed                       |
| `T?`       | nullable — T or null                      |
| `*T`       | raw C pointer — interop only              |
| `R(A, B)`  | function type: returns R, takes args A, B |

---

## Variables

Type leads for explicit declarations. Bare assignment for inference. No `let`, no `var`.

```
// inferred — type determined by RHS
x     = 10
name  = "hello"
ratio = 3.14
flag  = true
b     = 0xFF        // byte

// explicit
int    x     = 10
f32    ratio = 3.14
str    name  = "hello"
byte   b     = 0xFF
byte[] buf   = [0x00, 0xFF, 0xAB]

// constants — evaluated at transpile time, emits #define in C output
const MAX = 1024
const PI  = 3.14159265
```

---

## Functions

Return type leads. No `fn`, no `def`, no `func`.

```
// basic
int add(int a, int b) {
    return a + b
}

void greet(str name) {
    print("hey {name}")
}

// default args
void connect(str host, int port = 8080, bool verbose = false) { ... }

// named args at callsite
connect(host: "localhost", port: 9000, verbose: true)

// variadic
void log(str fmt, ...) { ... }

// multiple return — transpiles to output pointer params in C
int, str divide(int a, int b) {
    if b == 0 { return 0, "division by zero" }
    return a / b, null
}
result, err = divide(10, 2)
if err != null { ... }

// first class — function as value
int(int, int) op = add
result = op(1, 2)

// lambda — single expression
square = (int x) -> x * x
nums.map((int x) -> x * x)

// lambda — block body
process = (int x) -> {
    x = x * 2
    return x + 1
}
```

---

## Control Flow

```
// if / else if / else
if x > 0 {
    ...
} else if x < 0 {
    ...
} else {
    ...
}

// while
while x > 0 {
    x--
}

// for — classic C style
for i = 0; i < 10; i++ {
    print(i)
}

// for — range (exclusive / inclusive)
for i in 0..10  { ... }    // [0, 10)
for i in 0..=10 { ... }    // [0, 10]

// for — iterate collection
for item in my_array { ... }
for i, item in my_array { ... }    // with index

// for — iterate map
for key, val in my_map { ... }

// loop — infinite, explicit break required
loop {
    x = read_input()
    if x == 0 { break }
    if x < 0  { continue }
    process(x)
}

// labeled break — clean nested exit
outer: for i in 0..10 {
    for j in 0..10 {
        if i == j { break outer }
    }
}

// match — value switch, no fallthrough
match x {
    0    => print("zero")
    1, 2 => print("one or two")
    3..9 => print("three to nine")
    _    => print("other")           // required default
}

// match — multi-statement arm
match x {
    0 => {
        log("zero hit")
        handle_zero()
    }
    _ => handle_other()
}

// match on type
match typeof(val) {
    int  => print("int")
    str  => print("string")
    _    => print("unknown")
}
```

---

## Instances

No inheritance. Instances transpile to C structs + plain prefixed functions. No vtables, no RTTI.

```
instance Vec2 {
    // public by default
    f32 x
    f32 y

    // private — not accessible outside this instance
    priv f32 _cached_len

    // constructor — new() by convention, no magic
    Vec2 new(f32 x, f32 y) {
        self.x           = x
        self.y           = y
        self._cached_len = -1.0
    }

    // method — self is explicit, always first
    f32 len(self) {
        if self._cached_len >= 0.0 { return self._cached_len }
        self._cached_len = sqrt(self.x * self.x + self.y * self.y)
        return self._cached_len
    }

    // static method — no self
    Vec2 zero() {
        return Vec2.new(0.0, 0.0)
    }

    // operator overload
    Vec2 +(self, Vec2 other) {
        return Vec2.new(self.x + other.x, self.y + other.y)
    }
}

// usage
v      = Vec2.new(3.0, 4.0)
origin = Vec2.zero()
sum    = v + origin
len    = v.len()
```

### Composition

No inheritance — compose instances as fields. Contract-like behaviour is achieved
by declaring a method with no body. Any instance that embeds it and implements the
signature satisfies the contract implicitly.

```
instance Animal {
    str name

    // no body — composing instance must implement
    str speak(self)

    void introduce(self) {
        print("I am {self.name} and I say: {self.speak()}")
    }
}

instance Dog {
    Animal base

    Dog new(str name) {
        self.base = Animal { name: name }
    }

    str speak(self) {
        return "woof"
    }
}

d = Dog.new("Rex")
d.base.introduce()    // "I am Rex and I say: woof"
```

---

## Generics

Monomorphized at comptime — one C function/struct emitted per concrete type used. No runtime type info.

```
instance Stack<T> {
    priv T[]  _buf
    priv int  _top

    Stack<T> new() {
        self._buf = []
        self._top = 0
    }

    void push(self, T val) {
        self._buf[self._top] = val
        self._top++
    }

    T pop(self) {
        self._top--
        return self._buf[self._top]
    }

    bool empty(self) { return self._top == 0 }
    int  len(self)   { return self._top }
}

// inferred from first push
s = Stack.new()
s.push(42)
x = s.pop()       // x: int

// explicit
s = Stack<str>.new()
s.push("smelt")

// generic free function
T max<T>(T a, T b) {
    return a > b ? a : b
}
```

---

## Collections

```
// dynamic array — GC-backed, growable
int[] nums = [1, 2, 3, 4]
nums.push(5)
nums.pop()
len   = nums.len()
first = nums[0]
slice = nums[1..3]    // view — no copy, [1, 3)

// fixed array — stack allocated
int[4] fixed = [1, 2, 3, 4]

// map — GC-backed hash map
map<str, int> scores = {}
scores["alice"] = 99
scores["bob"]   = 87
val = scores["alice"]

if "alice" in scores { ... }   // existence check
scores.del("bob")               // delete

for key, val in scores { ... }

// array methods
nums.map((int x) -> x * 2)      // returns int[]
nums.filter((int x) -> x > 2)   // returns int[]
nums.each((int x) -> print(x))  // void, side effects
```

---

## Strings

```
str name = "world"

// interpolation — inline expressions in {}
print("hello {name}")
print("2 + 2 = {2 + 2}")
print("len = {name.len()}")

// multiline — common leading indent stripped
str msg = """
    hello
    world
"""

// raw — no escape processing
str path = r"C:\Users\no_escape\here"

// ops
len    = name.len()
upper  = name.upper()
lower  = name.lower()
sub    = name[0..3]
found  = name.contains("orl")
parts  = name.split(",")         // str[]
joined = str.join(parts, ",")    // static method
result = "hello" + " " + name   // concat

// format without printing
s = str.fmt("x={}, y={}", x, y)
```

---

## Memory & GC

Boehm GC under the hood. `gc_new` is the only allocation primitive for managed memory.
You never call `free` on GC'd objects.

```
instance Node {
    int   val
    Node* next

    Node new(int val) {
        self.val  = val
        self.next = null
    }
}

void build_list() {
    head      = gc_new(Node, 1)
    head.next = gc_new(Node, 2)
    // goes out of scope — collector handles it
}

// raw pointer — C interop only, you own it, you free it
*byte buf = malloc(1024)
memset(buf, 0, 1024)
free(buf)
```

GC is initialized by the runtime preamble emitted at the top of every compiled program.
No `gc_init()` call required in user code.

---

## Errors

C-style. No exceptions. Nullable sugar for simple failure. Return codes for everything else.

```
// nullable return — T? is T or null
int? parse_int(str s) {
    if !is_numeric(s) { return null }
    return atoi(s)
}

val = parse_int("42")
if val == null {
    print("bad input")
    return 1
}
print(val)    // null eliminated by the if-check — val is int here

// classic return code — 0 = ok, nonzero = error
int read_file(str path, str* out) {
    // ...
    return 0
}

// multiple return for richer errors
int, str divide(int a, int b) {
    if b == 0 { return 0, "division by zero" }
    return a / b, null
}

result, err = divide(10, 0)
if err != null {
    print("error: {err}")
    return 1
}
```

---

## Modules

File is a module. Name defaults to filename. Explicit `module` declaration is optional.

```
// math/vec2.smt
module math.vec2

instance Vec2 { ... }

priv void internal_helper() { ... }    // not exported
```

```
// main.smt
import math.vec2              // brings Vec2 into scope
import math.vec2 as v2        // aliased
import math.*                 // wildcard

v  = Vec2.new(1.0, 2.0)
v2 = v2.Vec2.new(1.0, 2.0)
```

Module resolution order:
1. Relative to the source file
2. Project `src/` root
3. Smelt standard library
4. `SMELT_PATH` environment variable

---

## C Interop

Declare the signature. The emitter passes through the `#include` and trusts you.
No binding generator. No magic. You write the sig, you own it.

```
extern "stdio.h" {
    int printf(str fmt, ...)
    int scanf(str fmt, ...)
}

extern "SDL2/SDL.h" {
    int  SDL_Init(uint flags)
    void SDL_Quit()
}

// call it like anything else
SDL_Init(0)
printf("hello from smelt\n")
```

---

## Threads

Simple managed thread system. pthreads under the hood, wrapped in `runtime/smelt_thread.c`.
Exposed as first-class types. No async/await, no event loop, no hidden scheduler.

```
// spawn a function
thread t = thread.spawn(my_worker)
t.join()

// spawn a lambda
thread t = thread.spawn((void) -> {
    process_chunk(data)
})

// thread group — fire and wait
threadgroup tg = threadgroup.new()
for i in 0..4 {
    tg.spawn((void) -> { worker(i) })
}
tg.join()    // blocks until all done

// mutex
mutex mu = mutex.new()
mu.lock()
    shared_counter++
mu.unlock()

// scoped lock — unlocks automatically at block end
mu.scoped({
    shared_counter++
})

// channel — bounded, thread-safe FIFO queue
channel<int> ch = channel.new(32)

thread.spawn((void) -> {
    ch.send(42)
})

val = ch.recv()       // blocks until message available
val = ch.try_recv()   // int? — null if empty, never blocks
ch.close()            // signal: no more sends
```

---

## Comptime

Evaluated entirely at transpile time. Emits constants or stamps out code.
Nothing in a `comptime` block survives to runtime.

```
// constant folding — emits as #define in C output
comptime {
    GRID_W     = 64
    GRID_H     = 64
    TILE_COUNT = GRID_W * GRID_H    // 4096 — folded at transpile time
    VERSION    = "0.1.0"
}

// comptime function — code generation, not runtime dispatch
comptime void make_minmax<T>() {
    T min(T a, T b) { return a < b ? a : b }
    T max(T a, T b) { return a > b ? a : b }
}

make_minmax<int>()    // emits int_min / int_max to C
make_minmax<f32>()    // emits f32_min / f32_max to C

// comptime conditional — conditional compilation
comptime {
    if PLATFORM == "linux" {
        // emit linux-specific code
    }
}
```

---

## Program Args

Two styles. Pick one per program. Cannot be mixed.

```
// raw — just like C, full control
int main(int argc, str[] argv) {
    print(argv[0])
    return 0
}

// declarative — emits a C arg parser, auto --help and usage text
args {
    str  host    = "localhost"   // --host <val>    optional, has default
    int  port    = 8080          // --port <val>    optional, has default
    bool verbose = false         // --verbose       flag, no value
    str  input                   // positional, required — no default = required
}

int main() {
    if args.verbose {
        print("connecting to {args.host}:{args.port}")
    }
    return 0
}
```

Auto-generated usage (declarative mode):
```
usage: myapp [--host <str>] [--port <int>] [--verbose] <input>

  --host <str>    (default: localhost)
  --port <int>    (default: 8080)
  --verbose
  input           required
```

---

## Compiler Architecture

### Pipeline

```
source.smt
  │
  ├─► [Lexer]          → token stream
  ├─► [Parser]         → AST  (recursive descent, C++98 virtual nodes)
  ├─► [Type Resolver]  → typed AST  (inference, symbol table, scope)
  ├─► [IR Pass]        → transforms  (monomorphize, comptime eval, GC insert)
  ├─► [C Emitter]      → readable, commented .c output
  └─► [CC]             → binary  (gcc / clang / tcc)
```

Each stage has a clear input/output contract. Stages do not reach into each other.
The IR pass is the only stage allowed to create new AST nodes.

### Repo Layout

Strict layered architecture. No circular dependencies. Lower layers know nothing about higher ones.

```
smelt/
├── src/
│   ├── main.cpp
│   │
│   ├── core/                         -- Layer 0: no deps
│   │   ├── common.hpp                -- shared typedefs (u8, i32, ...)
│   │   ├── token.hpp  / token.cpp    -- token types
│   │   └── ast.hpp    / ast.cpp      -- AST node hierarchy
│   │
│   ├── frontend/                     -- Layer 1: source → AST
│   │   ├── lexer.hpp  / lexer.cpp
│   │   └── parser.hpp / parser.cpp
│   │
│   ├── middle/                       -- Layer 2: AST → typed IR
│   │   ├── resolver.hpp / resolver.cpp   -- type inference, symbol table
│   │   └── irpass.hpp   / irpass.cpp     -- generics, comptime, GC insertion
│   │
│   ├── backend/                      -- Layer 3: IR → C text
│   │   └── emitter.hpp  / emitter.cpp
│   │
│   ├── error/                        -- Cross-cutting: any layer may use
│   │   └── error.hpp    / error.cpp
│   │
│   └── runtime/                      -- Pure C — linked into user programs
│       ├── smelt_gc.h      / smelt_gc.c
│       ├── smelt_thread.h  / smelt_thread.c
│       ├── smelt_channel.h / smelt_channel.c
│       └── smelt_str.h     / smelt_str.c
│
├── std/                              -- Smelt stdlib (written in .smt)
│   ├── io.smt
│   ├── string.smt
│   ├── array.smt
│   ├── math.smt
│   └── os.smt
│
├── tests/
├── examples/
├── docs/
└── Makefile
```

### Layer Rules

- **core** — no dependencies on any other layer
- **frontend** — may use core only
- **middle** — may use core and frontend
- **backend** — may use core and middle
- **error** — cross-cutting, any layer may use it
- **runtime** — pure C only, zero C++ — linked into user programs, not the compiler

Violating layer boundaries is a hard no. If you think you need to, the abstraction is wrong.

### AST Node Sketch (C++98)

```cpp
// core/ast.hpp
struct Node {
    int line;
    int col;
    virtual ~Node() {}
    virtual void accept(Visitor& v) = 0;
};

struct BinOpNode : Node {
    Node*       left;
    Node*       right;
    std::string op;
    BinOpNode(Node* l, const std::string& op, Node* r)
        : left(l), op(op), right(r) {}
    void accept(Visitor& v);
};

struct InstanceDeclNode : Node {
    std::string             name;
    std::vector<FieldDecl>  fields;
    std::vector<MethodDecl> methods;
    void accept(Visitor& v);
};
```

Emitter and resolver are Visitors — they walk the tree without the tree knowing about them.

### Makefile Targets

```sh
make                         # release build — -O2 -DNDEBUG
make debug                   # debug build   — -g -O0 -DDEBUG
make clean                   # remove build/
make install                 # install smelt to /usr/local/bin
make uninstall               # remove from /usr/local/bin
make test                    # build and run test suite
make run f=examples/micro/hello/main.smt  # build and run a specific example
```

### Compiler Flags

```
Release:  -O2 -DNDEBUG -std=c++98 -Wall -Wextra
Debug:    -g  -O0 -DDEBUG  -std=c++98 -Wall -Wextra
```

---

## Transpiler CLI

```
usage: smelt <command> [options] [target]

commands:
  new      scaffold a new project
  build    transpile + compile
  run      build then execute
  check    typecheck only, no output
  emit     dump generated C, no compile
  clean    remove build artifacts

options:
  -h, --help       this help
  -v, --version    smelt version
```

---

### `smelt new`

```
smelt new <name> [--type <type>]

  app    (default) — executable, has main
  lib    — library, no main, importable
  bare   — single main.smt, flat
```

`smelt new myproject` produces:

```
myproject/
├── src/
│   ├── main.smt
│   ├── core/
│   └── lib/
├── extern/           -- C interop declarations (.smt files with extern blocks)
├── tests/
├── examples/
├── build/            -- generated C + binary (git-ignored)
├── .smeltconf
└── README.md
```

`src/main.smt`:
```
module main

int main() {
    print("hello from myproject")
    return 0
}
```

`.smeltconf`:
```
name     = myproject
version  = 0.1.0
entry    = src/main.smt
build    = build/
cc       = gcc
cflags   = -O2 -Wall -Wextra
threads  = true     // link pthreads
gc       = boehm    // boehm | none
std      = true     // include smelt stdlib
```

---

### `smelt build`

```
smelt build [options] [entry]

  -o, --out <path>         output binary              (default: build/<name>)
  -b, --build-dir <dir>    generated C goes here      (default: build/)
  -c, --cc <compiler>      C compiler to invoke       (default: gcc)
  -O, --opt <level>        optimization 0–3           (default: 2)
      --cflags <flags>     extra flags passed to CC
      --emit-c             transpile only, skip CC
      --no-gc              disable GC — manual only, dangerous
      --debug              -g -O0 -DDEBUG
      --release            -O3 -DNDEBUG, strip
      --verbose            print each pipeline stage
      --dump-tokens        print token stream and exit
      --dump-ast           print AST and exit
      --dry-run            show what would run, do nothing
```

```sh
smelt build
smelt build --debug
smelt build --release -o bin/myapp
smelt build --build-dir /tmp/smelt_out --cc clang
smelt build --dump-tokens src/main.smt
smelt build --dump-ast    src/main.smt
smelt build --emit-c --verbose
```

---

### `smelt run`

Accepts all `build` options. Anything after `--` is forwarded to the program.

```sh
smelt run
smelt run --debug -- --port 9000 --verbose
smelt run --cc clang --opt 0 -- input.txt
```

---

### `smelt check`

No C emitted. No binary. Fast feedback loop.

```sh
smelt check
smelt check src/main.smt
```

Reports: type errors, undefined symbols, missing required args, unused imports (warn).

---

### `smelt emit`

```sh
smelt emit src/main.smt
smelt emit src/main.smt -o out.c
smelt emit --no-comments | clang -x c -O2 -o myapp -

  -o, --out <file>   write to file instead of stdout
      --pretty       format output C (default: on)
      --no-comments  strip source-location annotations
```

---

### `smelt clean`

```sh
smelt clean          # remove build/
smelt clean --all    # also remove compiler cache
```

---

### Exit Codes

| Code | Meaning              |
|------|----------------------|
| 0    | success              |
| 1    | general error        |
| 2    | lex / parse error    |
| 3    | type / resolve error |
| 4    | C compiler error     |
| 5    | runtime error        |

---

## Error Reporting

Always includes file, line, column, source excerpt, and caret.
Format matches GCC/Clang so editors and `grep` pick it up automatically.

```
error: src/main.smt:12:9: type mismatch — expected int, got str
   12 |     x = "hello"
      |         ^

error: src/core/net.smt:47:5: undefined symbol 'connekt'
   47 |     connekt(host, port)
      |     ^
      | did you mean 'connect'?

warn: src/main.smt:3:1: unused import 'math'
    3 | import math
      | ^
```

- `warn:` continues compilation. `error:` stops at first by default.
- `--warn-as-error` promotes all warnings to errors.
- `--no-color` disables ANSI escape codes (for scripts and CI).

---

## Code Style

Applies to the **compiler source** (C++98). Not enforced on `.smt` user files.

```
Indentation : 4 spaces. No tabs.
Line length : 100 chars max.

Naming
  functions   snake_case           parse_expression(), emit_binop()
  types       PascalCase           BinOpNode, Resolver, TokenType
  macros      UPPER_CASE           GROW_CAPACITY, SMELT_VERSION
  members     snake_case           node.left, lexer.current_line
  files       snake_case           lexer.cpp, ast.hpp

Comments
  //           single line
  /* */        multi-line or block doc

Headers
  #include "core/ast.hpp"          project headers — quotes, relative to src/
  #include <vector>                system headers — angle brackets
  No #pragma once — use classic include guards:
    #ifndef SMELT_AST_HPP
    #define SMELT_AST_HPP
    ...
    #endif
```

---

## Adding Features

Follow this order. Do not skip steps.

1. Update grammar in `docs/spec.md`
2. Add `TokenType` value in `src/core/token.hpp`
3. Implement lexing in `src/frontend/lexer.cpp`
4. Add AST node struct in `src/core/ast.hpp`
5. Implement parsing in `src/frontend/parser.cpp`
6. Add type resolution in `src/middle/resolver.cpp`
7. Add IR pass transforms if needed in `src/middle/irpass.cpp`
8. Implement C emission in `src/backend/emitter.cpp`
9. Add runtime support in `src/runtime/` if a new primitive is needed
10. Add tests in `tests/`
11. Add an example in `examples/`
12. Update Implementation Status below

---

## Implementation Status

| Feature              | Status     | Notes                               |
|----------------------|------------|-------------------------------------|
| Lexer                | 🔲 planned |                                     |
| Parser               | 🔲 planned |                                     |
| AST                  | 🔲 planned |                                     |
| Type resolver        | 🔲 planned |                                     |
| C emitter            | 🔲 planned |                                     |
| Variables            | 🔲 planned | inferred + explicit                 |
| Functions            | 🔲 planned | default args, named, multi-return   |
| Control flow         | 🔲 planned | if, while, for, loop, match         |
| Instances            | 🔲 planned | no inheritance, composition         |
| Generics             | 🔲 planned | monomorphization IR pass            |
| Collections          | 🔲 planned | dynamic array, map                  |
| Strings              | 🔲 planned | interpolation, methods              |
| GC                   | 🔲 planned | Boehm integration                   |
| Modules / import     | 🔲 planned |                                     |
| C interop / extern   | 🔲 planned |                                     |
| Comptime             | 🔲 planned |                                     |
| Threads              | 🔲 planned | pthreads runtime wrapper            |
| Channels             | 🔲 planned | bounded queue runtime               |
| Program args         | 🔲 planned | raw + declarative                   |
| CLI                  | 🔲 planned | new, build, run, check, emit, clean |
| Error reporting      | 🔲 planned | file:line:col + caret               |
| smelt new scaffold   | 🔲 planned |                                     |
| stdlib               | 🔲 planned | io, string, array, math, os         |

---

## Grammar

EBNF summary. Authoritative — the parser must match this exactly.

```ebnf
program       = statement* EOF

statement     = import_decl
              | module_decl
              | extern_block
              | instance_decl
              | func_decl
              | comptime_block
              | args_block
              | var_decl
              | expr_stmt
              | return_stmt
              | if_stmt
              | while_stmt
              | for_stmt
              | loop_stmt
              | match_stmt
              | break_stmt
              | continue_stmt
              | labeled_stmt

import_decl   = "import" module_path ("as" IDENT)?
module_decl   = "module" module_path
extern_block  = "extern" STRING "{" extern_sig* "}"
extern_sig    = type IDENT "(" param_list? ")"

instance_decl = "instance" IDENT generic_params? "{" member* "}"
member        = field_decl | method_decl
field_decl    = "priv"? type IDENT
method_decl   = type IDENT "(" param_list? ")" block?

func_decl     = type IDENT generic_params? "(" param_list? ")" block
param_list    = param ("," param)*
param         = type IDENT ("=" expr)?

var_decl      = type IDENT "=" expr                                      // explicit
              | IDENT "=" expr                                            // inferred
              | IDENT ("," IDENT)+ "=" expr ("," expr)+                  // multi

comptime_block= "comptime" "{" statement* "}"
              | "comptime" func_decl
args_block    = "args" "{" arg_field* "}"
arg_field     = type IDENT ("=" expr)?

if_stmt       = "if" expr block ("else" "if" expr block)* ("else" block)?
while_stmt    = "while" expr block
for_stmt      = "for" IDENT "=" expr ";" expr ";" expr block
              | "for" IDENT "in" expr block
              | "for" IDENT "," IDENT "in" expr block
loop_stmt     = "loop" block
match_stmt    = "match" expr "{" match_arm* "}"
match_arm     = (expr | expr ".." expr | "_") "=>" (expr | block)
labeled_stmt  = IDENT ":" (for_stmt | loop_stmt | while_stmt)

break_stmt    = "break" IDENT?
continue_stmt = "continue" IDENT?
return_stmt   = "return" (expr ("," expr)*)?

block         = "{" statement* "}"

expr          = assignment
assignment    = logic_or (("=" | "+=" | "-=" | "*=" | "/=") expr)?
logic_or      = logic_and ("or" logic_and)*
logic_and     = equality  ("and" equality)*
equality      = comparison (("==" | "!=") comparison)*
comparison    = term (("<" | "<=" | ">" | ">=") term)*
term          = factor (("+" | "-") factor)*
factor        = unary (("*" | "/" | "%") unary)*
unary         = ("-" | "!" | "*" | "&") unary | call
call          = primary (("(" args? ")") | ("." IDENT) | ("[" expr "]"))*
primary       = INT | FLOAT | STRING | BOOL | "null"
              | IDENT | "self"
              | "(" expr ")"
              | "[" expr_list? "]"
              | "{" kv_list? "}"
              | lambda

lambda        = "(" param_list? ")" "->" (expr | block)
generic_params= "<" IDENT ("," IDENT)* ">"
module_path   = IDENT ("." IDENT)*
type          = IDENT generic_params? "?"? "[]"? "[" INT "]"? "*"?
```

---

## Open Questions

- [ ] Enums — named value sets with optional payloads?
- [ ] Defer — run on scope exit (Zig-style)?
- [ ] Type aliases — `alias MyInt = i32`?
- [ ] Interfaces / protocols — named duck-typed contracts?
- [ ] Closures — lambdas that capture outer scope by value?
- [ ] Decorators / annotations — `@inline`, `@deprecated`, `@export`?
- [ ] `smelt fmt` — auto-formatter?
- [ ] `smelt doc` — doc comment extraction?
