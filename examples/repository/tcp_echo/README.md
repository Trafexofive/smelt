# tcp_echo

Single-channel TCP IRC-style chat example.

- Server is long-running by default.
- Multiple clients can connect and broadcast messages in one shared room.
- Smelt side defines mode/business routing under `src/chat/*`.
- Native smoke validates real runtime behavior with two clients exchanging through server.

## Quick Commands

```sh
make check
make build
make run
make native            # build chat server + tui/headless client
make native-smoke      # verifies bob -> alice broadcast through server
make smoke             # full smelt + native smoke
```

## Manual Demo

Terminal 1:
```sh
make run-server PORT=19090
```

Terminal 2:
```sh
make run-client PORT=19090 MSG="hello room"
```

Terminal 3 (another client):
```sh
./build/tui_client --host 127.0.0.1 --port 19090 --nick second
```
