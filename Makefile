# Virtual Network Router - router_demo
CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
TARGET  := router_demo
SRC_DIR := src
OBJ_DIR := build

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean demo debug test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Build with sanitizers for debugging memory problems
debug: CFLAGS += -g -O0 -fsanitize=address,undefined
debug: clean $(TARGET)

# Run the four mandatory commands against ./sample
demo: $(TARGET)
	./$(TARGET) show-interfaces --input-dir ./sample
	@echo
	./$(TARGET) show-routes --input-dir ./sample
	@echo
	./$(TARGET) lookup 172.16.10.5 --input-dir ./sample
	@echo
	./$(TARGET) explain-lookup 172.16.10.150 --input-dir ./sample

# Run TC01-TC24 (see tests/run_tests.sh); 'make debug test' runs them under ASan/UBSan
test: $(TARGET)
	tests/run_tests.sh ./$(TARGET)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

-include $(DEPS)
