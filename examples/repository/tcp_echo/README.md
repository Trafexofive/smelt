# tcp_echo

Single-channel TCP chat example wired through Smelt bindings.

- `.smt` business flow lives in `src/chat/*`.
- Network runtime is accessed through `std/net` chat bindings.
- No example-level C/C++ entrypoints are required to run this project.

## Quick Commands

```sh
make check
make build
make run
make run-server PORT=19090
make run-client PORT=19090 MSG="hello room"
make smoke
```
