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

## Layout

- `src/` compiler source
- `src/runtime/` runtime C support files
- `std/` standard library `.smt` files
- `docs/spec.md` language specification draft
