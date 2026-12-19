CC       = gcc
CXX      = g++
CFLAGS   = -std=c11 -Wall -Wextra -Wpedantic -Iinclude
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
BUILD    = build
TARGET   = kitcheck
TEST_BIN = $(BUILD)/run_tests

SRCS      = $(wildcard src/*.c)
OBJS      = $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS))
LIB_OBJS  = $(filter-out $(BUILD)/main.o,$(OBJS))
TEST_SRCS = $(wildcard tests/*.cpp)
GTEST     = -lgtest -lgtest_main -pthread

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ -lm

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

run: all
	./$(TARGET)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRCS) $(LIB_OBJS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) $(LIB_OBJS) -o $@ $(GTEST) -lm

clean:
	rm -rf $(BUILD) $(TARGET)
