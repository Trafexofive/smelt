SMELT ?= smelt
ENTRY ?= src/main.smt
BUILD_DIR ?= build
OUT ?= $(BUILD_DIR)/gateway_stack
SMELT_FLAGS ?=
HOST ?= 127.0.0.1
PORT ?= 18081
MODE ?= edge

.PHONY: check emit build run clean smoke run-edge run-worker

check:
	$(SMELT) check $(SMELT_FLAGS) $(ENTRY)

emit:
	$(SMELT) emit $(SMELT_FLAGS) -o $(BUILD_DIR)/out.c $(ENTRY)

build:
	$(SMELT) build $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run-edge:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY) -- --mode edge --host $(HOST) --port $(PORT)

run-worker:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY) -- --mode worker --host $(HOST) --port $(PORT)

smoke:
	SMELT_BIN=$(SMELT) ./tests/smoke.sh

clean:
	$(SMELT) clean
