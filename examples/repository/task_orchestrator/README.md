# task_orchestrator

Production-shaped queue orchestration skeleton with explicit module boundaries.

## Structure

- `src/app/` service orchestration + task/queue/scheduler modules
- `src/main.smt` args surface and composition root

## Commands

```sh
make check
make build
make run
make run-dry
make run-serve WORKERS=8 QUEUE=bulk
make smoke
```
