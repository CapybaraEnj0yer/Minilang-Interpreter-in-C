CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude
LDFLAGS := -lm

SRC_DIR := src
OBJ_DIR := build
BIN_DIR := bin
TARGET  := $(BIN_DIR)/minilang

SRCS     := $(wildcard $(SRC_DIR)/*.c)
OBJS     := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
LIB_OBJS := $(filter-out $(OBJ_DIR)/main.o,$(OBJS))
DEPS     := $(OBJS:.o=.d)

.PHONY: all clean asan test test-asan dirs

all: $(TARGET)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_DIR) $(BIN_DIR):
	mkdir -p $@

asan: CFLAGS += -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer
asan: LDFLAGS += -fsanitize=address,undefined
asan: clean all

test: all
	$(CC) $(CFLAGS) tests/lexical/test_lexer_suite.c $(LIB_OBJS) -o $(BIN_DIR)/test_lexer_suite $(LDFLAGS)
	$(CC) $(CFLAGS) tests/syntax/test_parser_suite.c $(LIB_OBJS) -o $(BIN_DIR)/test_parser_suite $(LDFLAGS)
	$(CC) $(CFLAGS) tests/execution/test_runtime_suite.c $(LIB_OBJS) -o $(BIN_DIR)/test_runtime_suite $(LDFLAGS)
	./$(BIN_DIR)/test_lexer_suite
	./$(BIN_DIR)/test_parser_suite
	./$(BIN_DIR)/test_runtime_suite
	@if command -v python3 >/dev/null 2>&1; then \
		python3 tests/run_runtime_tests.py --bin $(TARGET); \
	else \
		python tests/run_runtime_tests.py --bin $(TARGET); \
	fi

test-asan: CFLAGS += -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer
test-asan: LDFLAGS += -fsanitize=address,undefined
test-asan: clean test

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

-include $(DEPS)
