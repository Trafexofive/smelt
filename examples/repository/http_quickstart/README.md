# http_quickstart

A real runnable one-shot HTTP server and TUI client demo.

## What Is Real Here

- `native/http_server.c` serves one HTTP request and exits.
- `native/tui_client.c` performs a real TCP HTTP request and can render response in ncurses.
- `wrappers/ncurses.h` is used by the client build path.

## Quick Commands

```sh
make check
make build
make run
make native            # build server + TUI client
make native-smoke      # run server + headless client and assert response
make smoke             # full smelt + native smoke
```

## Manual Demo

Terminal 1:
```sh
make run-server PORT=18081
```

Terminal 2:
```sh
make run-client PORT=18081
```

For CI/headless mode:
```sh
./build/tui_client --headless --host 127.0.0.1 --port 18081 --path /health
```
