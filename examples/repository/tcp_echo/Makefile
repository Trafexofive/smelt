SMELT ?= smelt
ENTRY ?= src/main.smt
BUILD_DIR ?= build
OUT ?= $(BUILD_DIR)/tcp_echo
SMELT_FLAGS ?=
REPO_ROOT ?= ../../..
RUNTIME_DIR ?= $(REPO_ROOT)/src/runtime

NATIVE_CC ?= gcc
NATIVE_CFLAGS ?= -O2 -Wall -Wextra
NCURSES_LIB ?= -lncurses
PORT ?= 0
MSG ?= hello-from-bob

.PHONY: check emit build run clean smoke \
	native-server native-client native native-smoke run-server run-client

check:
	$(SMELT) check $(SMELT_FLAGS) $(ENTRY)

emit:
	$(SMELT) emit $(SMELT_FLAGS) -o $(BUILD_DIR)/out.c $(ENTRY)

build:
	$(SMELT) build $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

native-server:
	@mkdir -p $(BUILD_DIR)
	$(NATIVE_CC) $(NATIVE_CFLAGS) -I$(RUNTIME_DIR) \
		native/tcp_server.c $(RUNTIME_DIR)/smelt_net.c \
		-o $(BUILD_DIR)/tcp_server -pthread

native-client:
	@mkdir -p $(BUILD_DIR)
	$(NATIVE_CC) $(NATIVE_CFLAGS) -I$(RUNTIME_DIR) \
		native/tui_client.c $(RUNTIME_DIR)/smelt_net.c \
		-o $(BUILD_DIR)/tui_client $(NCURSES_LIB)

native: native-server native-client

run-server: native-server
	./scripts/run_server.sh $(PORT)

run-client: native-client
	./scripts/run_client.sh $(PORT) "$(MSG)"

native-smoke: native
	@PORT_VAL="$(PORT)"; \
	if [ "$$PORT_VAL" = "0" ]; then PORT_VAL=$$(expr $$(date +%s) % 10000 + 20000); fi; \
	MSG_VAL="$(MSG)"; \
	./build/tcp_server --port $$PORT_VAL --max-clients 2 >$(BUILD_DIR)/server.log 2>&1 & \
	SERVER_PID=$$!; \
	sleep 1; \
	./build/tui_client --headless --host 127.0.0.1 --port $$PORT_VAL --nick alice --timeout 5 >$(BUILD_DIR)/alice.out 2>&1 & \
	ALICE_PID=$$!; \
	sleep 1; \
	./build/tui_client --headless --host 127.0.0.1 --port $$PORT_VAL --nick bob --msg "$$MSG_VAL" --timeout 2 >$(BUILD_DIR)/bob.out 2>&1; \
	wait $$ALICE_PID; \
	wait $$SERVER_PID; \
	grep -q "\[bob\] $$MSG_VAL" $(BUILD_DIR)/alice.out

smoke:
	SMELT_BIN=$(SMELT) ./tests/smoke.sh

clean:
	$(SMELT) clean
	rm -f $(BUILD_DIR)/tcp_server $(BUILD_DIR)/tui_client $(BUILD_DIR)/alice.out $(BUILD_DIR)/bob.out $(BUILD_DIR)/server.log
