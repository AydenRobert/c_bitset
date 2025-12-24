# Compiler and Flags
CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -D_GNU_SOURCE

# Directories for Header Files
INCLUDES = -I./bitset/src -I./tests/src -I./third_party/cbitset/include

# Directories
BIN_DIR = bin
OBJ_DIR = obj

# Source Directories
SRC_DIRS = bitset/src tests/src

# Automatically find all .c files in the specified directories
SRCS = $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))

# Generate object paths
OBJS = $(SRCS:%.c=$(OBJ_DIR)/%.o)

# The final executable
TARGET = $(BIN_DIR)/main

# Default target
all: $(TARGET)

# Link the executable
$(TARGET): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $^
	@echo "Build successful: $(TARGET)"

# Compile source files into object files
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Clean up build artifacts
clean:
	rm -rf $(OBJ_DIR)
	rm -rf $(BIN_DIR)

.PHONY: all clean
