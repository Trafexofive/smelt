SMELT ?= smelt
ENTRY ?= src/main.smt
BUILD_DIR ?= build
OUT ?= $(BUILD_DIR)/task_orchestrator
SMELT_FLAGS ?=
MODE ?= serve
WORKERS ?= 4
QUEUE ?= critical

.PHONY: check emit build run clean smoke run-dry run-serve

check:
	$(SMELT) check $(SMELT_FLAGS) $(ENTRY)

emit:
	$(SMELT) emit $(SMELT_FLAGS) -o $(BUILD_DIR)/out.c $(ENTRY)

build:
	$(SMELT) build $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run-dry:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY) -- --mode dry-run --workers $(WORKERS) --queue $(QUEUE)

run-serve:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY) -- --mode $(MODE) --workers $(WORKERS) --queue $(QUEUE)

smoke:
	SMELT_BIN=$(SMELT) ./tests/smoke.sh

clean:
	$(SMELT) clean
