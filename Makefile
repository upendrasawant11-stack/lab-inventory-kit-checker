# KitCheck Makefile
# Targets: make all | make run | make test | make clean

CC       = gcc
CXX      = g++
CFLAGS   = -std=c11 -Wall -Wextra -Wpedantic -Iinclude -MMD -MP
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
BUILD    = build
TARGET   = kitcheck
TEST_BIN = $(BUILD)/run_tests

SRCS      = $(wildcard src/*.c)
OBJS      = $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS))
DEPS      = $(OBJS:.o=.d)
LIB_OBJS  = $(filter-out $(BUILD)/main.o,$(OBJS))
TEST_SRCS = $(wildcard tests/*.cpp)
HEADERS   = $(wildcard include/*.h)
GTEST     = -lgtest -lgtest_main -pthread

.PHONY: all run test clean

all: $(TARGET)

# Link the application
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ -lm

# Compile each source file separately. The .d files list the headers each
# object depends on, so a changed header triggers a rebuild.
$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

run: all
	./$(TARGET)

# Build the unit tests (all modules except main.c) and run them
test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRCS) $(LIB_OBJS) $(HEADERS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) $(LIB_OBJS) -o $@ $(GTEST) -lm

clean:
	rm -rf $(BUILD) $(TARGET)

-include $(DEPS)
