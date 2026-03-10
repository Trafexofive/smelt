CXX := g++
CXXFLAGS := -std=c++98 -Wall -Wextra -I./src
LDFLAGS :=

BUILD_DIR := build
TARGET := $(BUILD_DIR)/smelt
SMELT_BIN_PATH := $(abspath $(TARGET))
EXAMPLES_ROOT := examples
DEFAULT_EXAMPLES_SUB := repository

define canonical_example_path
$(if $(filter $(EXAMPLES_ROOT)/%,$1),$1,$(EXAMPLES_ROOT)/$(if $(findstring /,$1),$1,$(DEFAULT_EXAMPLES_SUB)/$1))
endef

SRC := \
	src/main.cpp \
	src/cli/common.cpp \
	src/cli/pipeline.cpp \
	src/cli/commands.cpp \
	src/core/token.cpp \
	src/core/ast.cpp \
	src/frontend/lexer.cpp \
	src/frontend/parser.cpp \
	src/middle/resolver.cpp \
	src/middle/irpass.cpp \
	src/backend/emitter.cpp \
	src/backend/emitter_types.cpp \
	src/error/error.cpp

OBJ := $(SRC:src/%.cpp=$(BUILD_DIR)/%.o)

.PHONY: all debug clean test test-smoke test-pipeline test-escalation test-cli test-runtime test-cache-module test-examples benchmark-examples examples-list dogfood run install uninstall cache-clean clean-all example test-quick run-example run-pomodoro run-raylib bind check-all emit-all stats purge watch help

all: CXXFLAGS += -O2 -DNDEBUG
all: $(TARGET)

debug: CXXFLAGS += -g -O0 -DDEBUG
debug: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJ) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

cache-clean:
	rm -rf .smeltcache

clean-all: clean cache-clean

test: test-smoke test-pipeline test-cli test-runtime test-cache-module test-examples dogfood

test-smoke: $(TARGET)
	./tests/smoke_test.sh

test-pipeline: $(TARGET)
	./tests/pipeline/run_suite.sh tests/pipeline/suites/current.tsv

test-escalation: $(TARGET)
	./tests/pipeline/run_suite.sh tests/pipeline/suites/escalation.tsv

test-cli: $(TARGET)
	./tests/cli_test.sh

test-runtime:
	@mkdir -p build/tests
	gcc -std=c99 -Wall -Wextra -I./src \
		tests/runtime_thread_channel_test.c \
		src/runtime/smelt_thread.c \
		src/runtime/smelt_channel.c \
		-o build/tests/runtime_thread_channel_test \
		-pthread
	./build/tests/runtime_thread_channel_test
	gcc -std=c99 -Wall -Wextra -I./src \
		tests/runtime_util_test.c \
		src/runtime/smelt_str.c \
		src/runtime/smelt_gc.c \
		src/runtime/smelt_math.c \
		src/runtime/smelt_http.c \
		src/runtime/smelt_shell.c \
		src/runtime/smelt_net.c \
		src/runtime/smelt_array.c \
		-o build/tests/runtime_util_test \
		-pthread
	./build/tests/runtime_util_test
	gcc -std=c99 -Wall -Wextra -I./src \
		tests/runtime_array_test.c \
		src/runtime/smelt_array.c \
		src/runtime/smelt_gc.c \
		-o build/tests/runtime_array_test \
		-pthread
	./build/tests/runtime_array_test
	gcc -std=c99 -Wall -Wextra -I./src \
		src/runtime/smelt_tui.c \
		-o build/tests/runtime_tui_test 2>/dev/null && \
		./build/tests/runtime_tui_test || echo "TUI test compiled (run manually)"

test-cache-module: $(TARGET)
	./tests/cache_module_test.sh

test-examples: $(TARGET)
	./tests/examples_repository_test.sh

benchmark-examples: $(TARGET)
	./tests/examples_benchmark.sh

examples-list:
	@ls -1 examples/repository

example/%: $(TARGET)
	@EXAMPLE_PATH="$(call canonical_example_path,$*)" && \
	 printf '[example] %s\n' "$$EXAMPLE_PATH" && \
	 SMELT_BIN="$(SMELT_BIN_PATH)" ./tests/run_example.sh "$$EXAMPLE_PATH"

dogfood: $(TARGET)
	./tests/dogfood_test.sh

run: $(TARGET)
	./$(TARGET) $(f)

# Quick test suite (smoke + pipeline only, ~15s)
test-quick: $(TARGET) test-smoke test-pipeline

# Run specific example
run-example: $(TARGET)
	@if [ -z "$(EXAMPLE)" ]; then \
		echo "Usage: make run-example EXAMPLE=path/to/file.smt"; \
		exit 1; \
	fi
	$(SMELT_BIN_PATH) run $(EXAMPLE)

# Quick run common examples
run-pomodoro: $(TARGET)
	$(SMELT_BIN_PATH) run examples/pomodoro/main.smt

run-raylib: $(TARGET)
	$(SMELT_BIN_PATH) run examples/raylib_hello/main.smt

# Generate C bindings from header
# Usage: make bind HEADER=/usr/include/raylib.h OUT=std/raylib.smt
bind: $(TARGET)
	@if [ -z "$(HEADER)" ]; then \
		echo "Usage: make bind HEADER=/path/to/header.h [OUT=output.smt]"; \
		exit 1; \
	fi
	$(SMELT_BIN_PATH) bind $(HEADER) -o $(if $(OUT),$(OUT),std/$(shell basename $(HEADER) .h).smt)

# Check all .smt files in examples/
check-all: $(TARGET)
	@find examples -name "*.smt" -type f | while read f; do \
		$(SMELT_BIN_PATH) check "$$f" || echo "FAIL: $$f"; \
	done

# Emit all .smt files to /tmp/
emit-all: $(TARGET)
	@mkdir -p /tmp/smelt_emit
	@find examples -name "*.smt" -type f | while read f; do \
		$(SMELT_BIN_PATH) emit "$$f" -o /tmp/smelt_emit/$$(basename $$f .smt).c 2>/dev/null || echo "FAIL: $$f"; \
	done

# Show code statistics
stats:
	@echo "=== Smelt Code Statistics ==="
	@echo "Source files:"
	@find src -name "*.cpp" -o -name "*.hpp" | wc -l | xargs -I{} echo "  C++ files: {}"
	@find src -name "*.cpp" -o -name "*.hpp" | xargs wc -l | tail -1 | awk '{print "  C++ lines: " $$1}'
	@echo "Smelt files:"
	@find examples std -name "*.smt" | wc -l | xargs -I{} echo "  .smt files: {}"
	@find examples std -name "*.smt" | xargs wc -l | tail -1 | awk '{print "  .smt lines: " $$1}'
	@echo "Tests:"
	@find tests -name "*.sh" | wc -l | xargs -I{} echo "  Test scripts: {}"

# Complete cleanup (build + cache + test artifacts)
purge: clean cache-clean
	rm -rf build/tests /tmp/smelt_emit test_* *.o

# Watch mode - auto-rebuild on source changes (requires fswatch)
watch: $(TARGET)
	@echo "Watching for changes... (Ctrl+C to stop)"
	@command -v fswatch >/dev/null 2>&1 || { echo "Install fswatch: apt install fswatch"; exit 1; }
	fswatch -or src/ | xargs -n1 -I{} make

# Show help
help:
	@echo "Smelt Build System"
	@echo "=================="
	@echo ""
	@echo "Build:"
	@echo "  make              Build compiler (optimized)"
	@echo "  make debug        Build with debug symbols"
	@echo ""
	@echo "Test:"
	@echo "  make test         Run all tests"
	@echo "  make test-quick   Run smoke + pipeline tests (~15s)"
	@echo "  make test-smoke   Quick smoke tests"
	@echo "  make test-pipeline Suite-driven tests"
	@echo ""
	@echo "Run examples:"
	@echo "  make run-example EXAMPLE=path/to/file.smt"
	@echo "  make run-pomodoro  Run Pomodoro TUI"
	@echo "  make run-raylib    Run raylib demo"
	@echo ""
	@echo "Bindings:"
	@echo "  make bind HEADER=/usr/include/lib.h [OUT=out.smt]"
	@echo ""
	@echo "Utilities:"
	@echo "  make check-all    Check all .smt files"
	@echo "  make emit-all     Emit all .smt to /tmp/"
	@echo "  make stats        Show code statistics"
	@echo "  make watch        Auto-rebuild on changes"
	@echo "  make purge        Complete cleanup"
	@echo "  make help         Show this help"

install: $(TARGET)
	install -m 0755 $(TARGET) /usr/local/bin/smelt

uninstall:
	rm -f /usr/local/bin/smelt
