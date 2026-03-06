CXX := g++
CXXFLAGS := -std=c++98 -Wall -Wextra -I./src
LDFLAGS :=

BUILD_DIR := build
TARGET := $(BUILD_DIR)/smelt

SRC := \
	src/main.cpp \
	src/core/token.cpp \
	src/core/ast.cpp \
	src/frontend/lexer.cpp \
	src/frontend/parser.cpp \
	src/middle/resolver.cpp \
	src/middle/irpass.cpp \
	src/backend/emitter.cpp \
	src/error/error.cpp

OBJ := $(SRC:src/%.cpp=$(BUILD_DIR)/%.o)

.PHONY: all debug clean test test-smoke test-pipeline test-escalation test-cli dogfood run install uninstall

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

test: test-smoke test-pipeline test-cli dogfood

test-smoke: $(TARGET)
	./tests/smoke_test.sh

test-pipeline: $(TARGET)
	./tests/pipeline/run_suite.sh tests/pipeline/suites/current.tsv

test-escalation: $(TARGET)
	./tests/pipeline/run_suite.sh tests/pipeline/suites/escalation.tsv

test-cli: $(TARGET)
	./tests/cli_test.sh

dogfood: $(TARGET)
	./tests/dogfood_test.sh

run: $(TARGET)
	./$(TARGET) $(f)

install: $(TARGET)
	install -m 0755 $(TARGET) /usr/local/bin/smelt

uninstall:
	rm -f /usr/local/bin/smelt
