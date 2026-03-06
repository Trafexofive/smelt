SMELT ?= smelt
ENTRY ?= src/main.smt
BUILD_DIR ?= build
OUT ?= $(BUILD_DIR)/tcp_echo
SMELT_FLAGS ?=
PORT ?= 19090
MSG ?= hello-from-client
NICK ?= cli

.PHONY: check emit build run clean smoke run-server run-client

check:
	$(SMELT) check $(SMELT_FLAGS) $(ENTRY)

emit:
	$(SMELT) emit $(SMELT_FLAGS) -o $(BUILD_DIR)/out.c $(ENTRY)

build:
	$(SMELT) build $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run-server:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY) -- --mode server --port $(PORT)

run-client:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY) -- --mode client --host 127.0.0.1 --port $(PORT) --nick $(NICK) --msg "$(MSG)"

smoke:
	SMELT_BIN=$(SMELT) ./tests/smoke.sh

clean:
	$(SMELT) clean
	rm -f $(BUILD_DIR)/out.c $(BUILD_DIR)/tcp_echo
