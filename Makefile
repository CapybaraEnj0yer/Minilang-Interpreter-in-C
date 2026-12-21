CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude
LDFLAGS := -lm

SRC_DIR := src
OBJ_DIR := build
BIN_DIR := bin
TARGET  := $(BIN_DIR)/minilang

SRCS    := $(wildcard $(SRC_DIR)/*.c)
OBJS    := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
DEPS    := $(OBJS:.o=.d)

.PHONY: all clean asan test dirs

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
	$(CC) $(CFLAGS) tests/execution/test_runtime_suite.c $(filter-out $(OBJ_DIR)/main.o,$(OBJS)) -o $(BIN_DIR)/test_runtime_suite $(LDFLAGS)
	./$(BIN_DIR)/test_runtime_suite
	@if command -v python3 >/dev/null 2>&1; then \
		python3 tests/run_runtime_tests.py --bin $(TARGET); \
	else \
		python tests/run_runtime_tests.py --bin $(TARGET); \
	fi

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

-include $(DEPS)
