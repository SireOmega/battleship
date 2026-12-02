CC      := clang
CFLAGS  := -std=c17 -Wall -Wextra -Werror -O2 -Iinclude
BUILD   := build

TARGET      := battleship
TEST_TARGET := test_core

CORE_SRCS := src/ship.c src/board.c src/game.c
UI_SRCS   := src/input.c src/ui.c src/main.c
ALL_SRCS  := $(CORE_SRCS) $(UI_SRCS)

ALL_OBJS  := $(patsubst src/%.c,$(BUILD)/%.o,$(ALL_SRCS))
TEST_OBJS := $(patsubst src/%.c,$(BUILD)/%.o,$(CORE_SRCS) src/input.c) $(BUILD)/test_core.o

.PHONY: all test run clean

all: $(TARGET)

$(TARGET): $(ALL_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/test_core.o: tests/test_core.c | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD) $(TARGET) $(TEST_TARGET)
