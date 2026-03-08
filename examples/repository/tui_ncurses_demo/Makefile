SMELT ?= smelt
ENTRY ?= src/main.smt
BUILD_DIR ?= build
OUT ?= $(BUILD_DIR)/tui_ncurses_demo
SMELT_FLAGS ?=
NCURSES_HDR ?= wrappers/ncurses.h
NCURSES_BIND_OUT ?= src/ui/bindings/ncurses.smt

.PHONY: check emit build run clean smoke bind

check:
	$(SMELT) check $(SMELT_FLAGS) $(ENTRY)

emit:
	$(SMELT) emit $(SMELT_FLAGS) -o $(BUILD_DIR)/out.c $(ENTRY)

build:
	$(SMELT) build $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

run:
	$(SMELT) run $(SMELT_FLAGS) -b $(BUILD_DIR) -o $(OUT) $(ENTRY)

clean:
	$(SMELT) clean

smoke:
	SMELT_BIN=$(SMELT) ./tests/smoke.sh

bind:
	$(SMELT) bind $(NCURSES_HDR) -o $(NCURSES_BIND_OUT) --module bindings.ncurses
