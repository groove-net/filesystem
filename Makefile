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

# -----------------------------
# Static library
# -----------------------------
$(TARGET): $(OBJS)
	@mkdir -p $(LIB_DIR)
	$(AR) $(ARFLAGS) $@ $^

all: $(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(LIB_DIR)

-include $(DEPS)

.PHONY: all clean
