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
	src/error/error.cpp

OBJ := $(SRC:src/%.cpp=$(BUILD_DIR)/%.o)

.PHONY: all debug clean test test-smoke test-pipeline test-escalation test-cli test-runtime test-cache-module test-examples benchmark-examples examples-list dogfood run install uninstall cache-clean clean-all example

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
		-o build/tests/runtime_util_test \
		-pthread
	./build/tests/runtime_util_test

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

install: $(TARGET)
	install -m 0755 $(TARGET) /usr/local/bin/smelt

uninstall:
	rm -f /usr/local/bin/smelt
