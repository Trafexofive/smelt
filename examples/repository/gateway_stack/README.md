# gateway_stack

Gateway + worker service skeleton with routing, middleware, transport contracts, and configurable runtime profile.

## Modules

- `src/gateway/` router, middleware, and service entry
- `src/platform/` transport/runtime adapters (`http`, `client`, `thread`, `channel`)
- `src/contracts/` shared request/response structs

## Commands

```sh
make check
make build
make run
make run-edge HOST=0.0.0.0 PORT=18081
make run-worker
make smoke
```
