# Compiler
CC := gcc

# Directories
SRC_DIR := src
BIN_DIR := bin
OBJ_DIR := build

# Executable
TARGET := $(BIN_DIR)\mschess.exe

# Compiler flags
CFLAGS := -Wall -Wextra -Wpedantic -std=c11 -O2

LDFLAGS := -lws2_32

# Include directories
INCLUDES := \
	-I$(SRC_DIR)/board \
	-I$(SRC_DIR)/eval \
	-I$(SRC_DIR)/uci \
	-I$(SRC_DIR)/movegen \
	-I$(SRC_DIR)/search \
	-I$(SRC_DIR)/util

# Source files
SRCS := $(wildcard $(SRC_DIR)/board/*.c) \
        $(wildcard $(SRC_DIR)/eval/*.c) \
        $(wildcard $(SRC_DIR)/uci/*.c) \
        $(wildcard $(SRC_DIR)/movegen/*.c) \
        $(wildcard $(SRC_DIR)/search/*.c) \
        $(wildcard $(SRC_DIR)/util/*.c) \
		$(wildcard $(SRC_DIR)/*.c)

# Object files
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

# Default target
all: $(TARGET)

# Link executable
$(TARGET): $(OBJS)
	if not exist "$(BIN_DIR)" mkdir "$(BIN_DIR)"
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Compile source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Clean
clean:
	if exist "$(OBJ_DIR)" rmdir /s /q "$(OBJ_DIR)"
	if exist "$(TARGET)" del "$(TARGET)"

# Rebuild
rebuild: clean all

.PHONY: all clean rebuild