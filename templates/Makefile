SMELT ?= smelt
ENTRY ?= main.smt
BUILD_DIR ?= build
OUT ?= $(BUILD_DIR)/app

.PHONY: all clean run

all: $(OUT)

$(OUT): $(ENTRY)
	@mkdir -p $(BUILD_DIR)
	$(SMELT) build $(ENTRY) -o $(OUT)

clean:
	rm -rf $(BUILD_DIR)

run: $(OUT)
	./$(OUT)
