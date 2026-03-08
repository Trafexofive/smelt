# Smelt Language Specification

> Draft v0.1 - in flux
> Statically typed, GC-managed, transpiles to clean readable C
> Compiler: C++98 - Binary: `smelt` - Extension: `.smt`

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
10. [Memory and GC](#memory-and-gc)
11. [Errors](#errors)
12. [Modules](#modules)
13. [C Interop](#c-interop)
14. [Threads and Channels](#threads-and-channels)
15. [Comptime](#comptime)
16. [Program Args](#program-args)
17. [Project Config (`.smelt.yml`)](#project-config-smeltyml)
18. [Compiler Architecture](#compiler-architecture)
19. [CLI](#cli)
20. [Error Reporting](#error-reporting)
21. [Code Style](#code-style)
22. [Adding Features](#adding-features)
23. [Implementation Status](#implementation-status)
24. [Grammar](#grammar)
25. [Open Questions](#open-questions)

---

## Identity

**Smelt.** You put ore in. Steel comes out.

- Feels like scripting. Outputs C you could have written yourself on a good day.
- Readable, debuggable transpiled C is the moat.
- GC by default (Boehm). Raw pointers available for interop.
- Minimum keywords. If a keyword can be cut without ambiguity, cut it.
- No inheritance. Compose, do not extend.
- C-flavored syntax familiar to C/C++ programmers.
- Compiler written in C++98. Must build with `-std=c++98`.

---

## Types

### Primitives

| Type   | Alias   | Notes                           |
|--------|---------|---------------------------------|
| `i8`   |         | 8-bit signed                    |
| `i16`  |         | 16-bit signed                   |
| `i32`  | `int`   | 32-bit signed                   |
| `i64`  |         | 64-bit signed                   |
| `u8`   | `byte`  | 8-bit unsigned                  |
| `u16`  |         | 16-bit unsigned                 |
| `u32`  | `uint`  | 32-bit unsigned                 |
| `u64`  |         | 64-bit unsigned                 |
| `f32`  | `float` | 32-bit float                    |
| `f64`  |         | 64-bit float                    |
| `bool` |         | `true` / `false`                |
| `char` |         | single UTF-8 codepoint          |
| `str`  |         | managed UTF-8 string            |
| `void` |         | no return                       |
| `any`  |         | typed `void*` escape hatch      |

### Compound Types

| Syntax     | Meaning                           |
|------------|-----------------------------------|
| `T[]`      | dynamic array                     |
| `T[N]`     | fixed-size array                  |
| `map<K,V>` | hash map                          |
| `T?`       | nullable                          |
| `*T`       | raw C pointer                     |
| `R(A,B)`   | function type                     |

---

## Variables

- Type-leading explicit declarations.
- Bare assignment for inference.
- No `let` / `var` keywords.

```smt
x = 10
name = "hello"
ratio = 3.14

int x = 10
str name = "hello"
byte[] buf = [0x00, 0xFF]

const MAX = 1024
const PI = 3.14159265
```

---

## Functions

- Return type leads.
- Default args supported.
- Named args are part of the language target surface.
- Multi-return compiles to output pointers in C.
- Lambdas are optional in MVP scope.

```smt
int add(int a, int b) {
    return a + b
}

void connect(str host, int port = 8080, bool verbose = false) {
    // ...
}

int, str divide(int a, int b) {
    if b == 0 { return 0, "division by zero" }
    return a / b, null
}
```

---

## Control Flow

Supported surface:

- `if / else if / else`
- `while`
- classic `for`
- `for .. in`
- `loop`
- `break` / `continue`
- labeled loops
- `match`

```smt
if x > 0 {
    // ...
} else {
    // ...
}

for i = 0; i < 10; i++ {
    print(i)
}

match x {
    0 => print("zero")
    _ => print("other")
}
```

---

## Instances

No inheritance. Instances compile to C structs + prefixed functions.

```smt
instance Vec2 {
    f32 x
    f32 y

    Vec2 new(f32 x, f32 y) {
        self.x = x
        self.y = y
    }

    f32 len(self) {
        return self.x * self.x + self.y * self.y
    }
}
```

Composition is the contract mechanism. No RTTI/vtables.

---

## Generics

Monomorphized at compile-time. No runtime generic reflection.

```smt
instance Stack<T> {
    // ...
}

T max<T>(T a, T b) {
    return a > b ? a : b
}
```

---

## Collections

```smt
int[] nums = [1, 2, 3]
nums.push(4)

map<str,int> scores = {}
scores["alice"] = 99

for key, val in scores {
    print(key)
}
```

---

## Strings

```smt
str name = "world"
print("hello {name}")

str msg = """
    hello
    world
"""

str path = r"C:\Users\demo"
```

---

## Memory and GC

Boehm GC is default runtime model.

- `gc_new` is managed allocation primitive.
- No `free` for GC-managed objects.
- Raw pointer ownership remains manual.

---

## Errors

No exceptions. C-style explicit error handling.

- nullable result (`T?`)
- return codes
- multi-return values for rich errors

```smt
int? parse_int(str s) {
    if !is_numeric(s) { return null }
    return atoi(s)
}
```

---

## Modules

- File is a module.
- `module` declaration optional but preferred in repository code.
- Imports support direct path, alias, wildcard.

```smt
import math.vec2
import math.vec2 as v2
import math.*
```

Resolution order target:
1. Relative to importing source file
2. Project `src/`
3. Standard library `std/`
4. `SMELT_PATH`

---

## C Interop

Interop is explicit through `extern` blocks.

```smt
extern "stdio.h" {
    int printf(str fmt, ...)
}
```

### Header Binding Command

`smelt bind` generates extern stubs from C headers:

```sh
smelt bind wrappers/ncurses.h -o src/bindings/ncurses.smt --module bindings.ncurses
```

This is the foundation for building Smelt-side wrappers/instances over C primitives.

---

## Threads and Channels

pthread-backed runtime wrappers exposed via stdlib modules.

```smt
thread t = thread.spawn(worker)
t.join()

ch = channel.new(32)
channel.send(ch, 42)
val = channel.recv(ch)
channel.close(ch)
```

---

## Comptime

Compile-time only evaluation/codegen surface.

```smt
comptime {
    GRID_W = 64
    GRID_H = 64
}
```

---

## Program Args

Two styles are part of language design:

1. Raw `main(argc, argv)`
2. Declarative `args { ... }`

```smt
args {
    str host = "localhost"
    int port = 8080
    bool verbose = false
}
```

---

## Project Config (`.smelt.yml`)

Project configuration format is YAML.

```yaml
name: myproject
version: 0.1.0
entry: src/main.smt
build: build/
cc: gcc
cflags: -O2 -Wall -Wextra
threads: true
gc: boehm
std: true
cache: true
profile: dev
runtime_http: true
runtime_thread: true
```

The older `.smeltconf` text format is deprecated in this repo direction.

---

## Compiler Architecture

Pipeline:

1. Lexer -> token stream
2. Parser -> AST
3. Resolver -> typed tree/symbol checks
4. IR pass -> monomorphization/comptime lowering
5. Emitter -> readable C output
6. C compiler -> binary

Repository layout target:

- `src/core`
- `src/frontend`
- `src/middle`
- `src/backend`
- `src/error`
- `src/runtime` (pure C)
- `std`
- `tests`
- `examples`
- `docs`

Layer constraints remain strict.

---

## CLI

```txt
usage: smelt <command> [options] [target]

commands:
  new
  build
  run
  check
  emit
  bind
  clean
```

### `smelt new`

```sh
smelt new <name> [--type <app|lib|bare>] [--template <default|http-app|cli-tool>]
```

### `smelt build`

```sh
smelt build [entry] [--emit-c] [--debug] [--release] [--no-cache] [--verbose]
```

### `smelt run`

```sh
smelt run [entry] -- [program args]
```

### `smelt check`

Typecheck-only pipeline execution (no C compile).

### `smelt emit`

Emit generated C to file.

### `smelt bind`

Generate extern stub module from C header.

### `smelt clean`

Remove build artifacts (`build/`, optional cache cleanup).

---

## Error Reporting

Diagnostic format must stay editor/CI friendly:

```txt
error: src/main.smt:12:9: type mismatch - expected int, got str
   12 | x = "hello"
      |     ^
```

Warnings do not stop compilation unless configured otherwise.

---

## Code Style

Compiler source style:

- 4 spaces, no tabs
- max line length 100
- snake_case functions/members/files
- PascalCase types
- UPPER_CASE macros
- include guards, no `#pragma once`

---

## Adding Features

Order for language feature work:

1. Update `docs/spec.md`
2. Add token(s)
3. Lexer support
4. AST node(s)
5. Parser support
6. Resolver support
7. IR pass support
8. C emission support
9. Runtime support if needed
10. Tests
11. Examples
12. Implementation status update

---

## Implementation Status

Legend:

- `[x]` implemented baseline
- `[~]` partial/in-progress
- `[ ]` planned

| Feature | Status | Notes |
|---|---|---|
| Lexer | `[x]` | baseline implemented |
| Parser | `[x]` | baseline implemented |
| AST | `[x]` | baseline implemented |
| Resolver | `[~]` | shallow today, deeper type system pending |
| C emitter | `[~]` | placeholder C emission currently |
| Variables | `[x]` | syntax accepted |
| Functions | `[~]` | core syntax accepted; full semantics pending |
| Control flow | `[~]` | syntax surface accepted |
| Instances | `[~]` | syntax accepted; codegen depth pending |
| Generics | `[~]` | syntax accepted; monomorphization depth pending |
| Collections | `[~]` | syntax/std wrappers present |
| Strings | `[~]` | syntax + runtime helpers present |
| GC integration | `[x]` | runtime files in place |
| Modules/import | `[~]` | working with known resolver constraints |
| C interop/extern | `[x]` | extern blocks and header bind command |
| Comptime | `[~]` | syntax accepted |
| Threads/channels | `[x]` | runtime tests passing |
| Program args | `[~]` | args block syntax accepted |
| CLI | `[x]` | `new/build/run/check/emit/bind/clean` |
| Error reporting | `[x]` | file:line:col diagnostics |
| Stdlib baseline | `[~]` | expanding modules |
| Repository examples | `[x]` | tested in pipeline |

---

## Grammar

EBNF snapshot (authoritative target, parser should converge):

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

var_decl      = type IDENT "=" expr
              | IDENT "=" expr
              | IDENT ("," IDENT)+ "=" expr ("," expr)+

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
logic_and     = equality ("and" equality)*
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

- Enums with payloads
- `defer` for scope-exit cleanup
- type aliases
- explicit interfaces/protocols
- closure capture semantics
- annotations (`@inline`, `@export`, ...)
- formatter command (`smelt fmt`)
- doc generation command (`smelt doc`)

