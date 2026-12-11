CC       := gcc
CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude
ASAN_FLAGS := -std=c11 -Wall -Wextra -Wpedantic -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

BUILD_DIR := build
BIN_DIR   := bin

S1_SRCS   := src/source.c src/token.c src/lexer.c
S1_OBJS   := $(BUILD_DIR)/source.o $(BUILD_DIR)/token.o $(BUILD_DIR)/lexer.o

ALL_SRCS  := $(wildcard src/*.c)
ALL_OBJS  := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(ALL_SRCS))

.PHONY: all clean asan test-s1 test-s1-asan exp-a

# Full interpreter build (once Students 2 & 3 commit their .c files)
all: $(BIN_DIR)/minilang

$(BIN_DIR)/minilang: $(ALL_OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(ALL_OBJS) -o $@ -lm

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# AddressSanitizer + UBSan build for full interpreter
asan: | $(BIN_DIR)
	$(CC) $(ASAN_FLAGS) $(ALL_SRCS) -o $(BIN_DIR)/minilang_asan -lm

# Standalone Student 1 build & test runner (works immediately without Student 2/3 files)
test-s1: $(S1_OBJS) tests/lexical/test_lexer_suite.c | $(BIN_DIR)
	$(CC) $(CFLAGS) $(S1_OBJS) tests/lexical/test_lexer_suite.c -o $(BIN_DIR)/test_s1 -lm
	./$(BIN_DIR)/test_s1

test-s1-asan: $(S1_SRCS) tests/lexical/test_lexer_suite.c | $(BIN_DIR)
	$(CC) $(ASAN_FLAGS) $(S1_SRCS) tests/lexical/test_lexer_suite.c -o $(BIN_DIR)/test_s1_asan -lm
	./$(BIN_DIR)/test_s1_asan

# Generate Experiment A benchmark files (100, 1000, 10000 assignments)
exp-a:
	python3 experiments/scripts/gen_exp_a.py

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)