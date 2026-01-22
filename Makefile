EXE_NAME = main

CC = clang-20
CFLAGS = -Wall -Wextra -std=c23

BUILD_ROOT = build

SRCS = $(wildcard *.c)
INCS = $(wildcard *.h)

CONFIG ?= release

ifeq ($(CONFIG), debug)
    CFLAGS += -g -DDEBUG
    OUT_DIR = $(BUILD_ROOT)/debug
else
    CFLAGS += -O3 -march=native -flto -DNDEBUG
    OUT_DIR = $(BUILD_ROOT)/release
endif

TARGET = $(OUT_DIR)/$(EXE_NAME)

OBJS = $(addprefix $(OUT_DIR)/, $(SRCS:.c=.o))

.PHONY: all clean debug release

all: $(TARGET)

debug:
	$(MAKE) CONFIG=debug

release:
	$(MAKE) CONFIG=release

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)
	@echo "Build complete: $(TARGET)"

$(OUT_DIR)/%.o: %.c $(INCS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_ROOT)
