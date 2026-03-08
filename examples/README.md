# Examples

Examples are organized as folder-based mini projects.

- `micro/`: very small single-purpose examples.
- `repository/`: repository-style examples with project layout (`src/`, `tests/`, `examples/`, `.smelt.yml`).
- `escalation/`: progressive language-feature corpus for compiler validation.

## Micro

- `micro/hello/` simple hello world.
- `micro/fizzbuzz/` basic control-flow demo.
- `micro/test-tui.smt` quick command handler demo that prints `/echo`/`/exit` responses.
- `micro/cmd_handler.smt` lightweight command dispatcher that understands `/echo` and `/exit`.

## Repository

- `repository/tcp_echo/` TCP chat flow over `std/net` bindings with `.smt` business modules.
- `repository/http_quickstart/` HTTP starter with args and module split.
- `repository/cli_toolkit/` CLI starter with wildcard imports and shell integration.
- `repository/tui_ncurses_demo/` TUI starter with ncurses wrapper foundation.
- `repository/task_orchestrator/` production-style task orchestration layout (`app/domain/infra`).
- `repository/gateway_stack/` gateway + worker stack (`gateway/platform/contracts`).

Run all repository examples end-to-end:

```sh
make test-examples
make benchmark-examples
```

## Escalation

- `escalation/level_00_*` through `level_07_*` increase feature complexity.
- All escalation levels are currently validated as passing in the pipeline.
