# -----------------------------
# Compiler & flags
# -----------------------------
CC := clang
AR := ar
ARFLAGS := rcs
CFLAGS := -Wall -Wextra -Werror -pedantic -std=c99 -g -fsanitize=address -MMD -MP -Iinclude -Isrc -D_XOPEN_SOURCE=700

# -----------------------------
# Directories
# -----------------------------
SRC_DIR := src
BUILD_DIR := build
LIB_DIR := lib
NAME := filesystem
TARGET := $(LIB_DIR)/lib$(NAME).a

.DEFAULT_GOAL := all

# -----------------------------
# Sources & objects
# -----------------------------
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

# -----------------------------
# Compile rule
# -----------------------------
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Objects need fetched headers, so wait on dependency resolution
$(OBJS): $(LIB_DIR)/.excal.stamp

# -----------------------------
# Dependency resolution (strtoolkit, via excalibur.txt)
# -----------------------------
$(LIB_DIR)/.excal.stamp: excalibur.txt
	@echo "Checking dependencies..."
	excalibur install
	@mkdir -p $(LIB_DIR)
	@touch $(LIB_DIR)/.excal.stamp

# -----------------------------
# Static library
# -----------------------------
$(TARGET): $(LIB_DIR)/.excal.stamp $(OBJS)
	@mkdir -p $(LIB_DIR)
	$(AR) $(ARFLAGS) $@ $(OBJS)

all: $(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(LIB_DIR)

-include $(DEPS)

.PHONY: all clean
