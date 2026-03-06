# Examples

Examples are organized as folder-based mini projects.

- `micro/`: very small single-purpose examples.
- `repository/`: repository-style examples with project layout (`src/`, `tests/`, `examples/`, `.smelt.yml`).
- `escalation/`: progressive language-feature corpus for compiler validation.

## Micro

- `micro/hello/` simple hello world.
- `micro/fizzbuzz/` basic control-flow demo.

## Repository

- `repository/tcp_echo/` real one-shot TCP echo server + ncurses-capable client (native path).
- `repository/http_quickstart/` HTTP starter with args and module split.
- `repository/http_quickstart/` real one-shot HTTP server + ncurses-capable client (native path).
- `repository/cli_toolkit/` CLI starter with wildcard imports and shell integration.
- `repository/tui_ncurses_demo/` TUI starter with ncurses wrapper foundation.

Run all repository examples end-to-end:

```sh
make test-examples
```

## Escalation

- `escalation/level_00_*` through `level_07_*` increase feature complexity.
- All escalation levels are currently validated as passing in the pipeline.
