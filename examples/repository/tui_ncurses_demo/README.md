# tui_ncurses_demo

Repository-grade terminal wrapper flow.

## Run

```sh
make bind
make check
make build
make run
make smoke
```

This example exercises:
- local wrapper header (`wrappers/ncurses.h`)
- generated binding (`smelt bind wrappers/ncurses.h -o src/ui/bindings/ncurses.smt --module bindings.ncurses`)
- Smelt-side wrapper instance (`src/ui/terminal.smt`) that uses extern primitives
- module split (`ui.screen` + `ui.terminal` + `bindings.ncurses`)
