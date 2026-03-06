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
PORT ?= 19090
MSG ?= ping from tcp_echo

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
		-o $(BUILD_DIR)/tcp_server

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
	MSG_VAL="$(MSG)"; \
	./build/tcp_server $$PORT_VAL >$(BUILD_DIR)/server.log 2>&1 & \
	SERVER_PID=$$!; \
	sleep 1; \
	./build/tui_client --headless --host 127.0.0.1 --port $$PORT_VAL --msg "$$MSG_VAL" >$(BUILD_DIR)/client.out; \
	wait $$SERVER_PID; \
	grep -q "$$MSG_VAL" $(BUILD_DIR)/client.out

smoke:
	SMELT_BIN=$(SMELT) ./tests/smoke.sh

clean:
	$(SMELT) clean
	rm -f $(BUILD_DIR)/tcp_server $(BUILD_DIR)/tui_client $(BUILD_DIR)/client.out $(BUILD_DIR)/server.log
