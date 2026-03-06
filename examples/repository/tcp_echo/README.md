# tcp_echo

A real runnable one-shot TCP echo server and ncurses-capable client demo.

## Quick Commands

```sh
make check
make build
make run
make native            # build tcp server + tui client
make native-smoke      # run server + headless client and assert echo roundtrip
make smoke             # full smelt + native smoke
```

Smelt entrypoint also exposes:

```sh
smelt run src/main.smt -- --run_native --port 19090
```

## Manual Demo

Terminal 1:
```sh
make run-server PORT=19090
```

Terminal 2:
```sh
make run-client PORT=19090 MSG="hello from client"
```
