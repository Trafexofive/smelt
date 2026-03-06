# tcp_echo

A real runnable one-shot TCP echo server and ncurses-capable client demo.
The Smelt entrypoint uses `std/net`; native binaries also share the same runtime `smelt_net` implementation.

## Quick Commands

```sh
make check
make build
make run
make native            # build tcp server + tui client
make native-smoke      # run server + headless client and assert echo roundtrip
make smoke             # full smelt + native smoke
```

Smelt entrypoint modes:

```sh
smelt run src/main.smt -- --mode server --port 19090
smelt run src/main.smt -- --mode client --host 127.0.0.1 --port 19090 --msg "hello"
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
