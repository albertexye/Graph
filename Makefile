EXE_NAME = main

CC = clang
CFLAGS = -Wall -Wextra -std=c23 -lm

BUILD_ROOT = build

SRCS = $(wildcard ./src/*.c)
INCS = $(wildcard ./include/*.h)
INCLUDE_PATH = ./include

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
	$(CC) $(CFLAGS) -I$(INCLUDE_PATH) -o $(TARGET) $(OBJS)
	@echo "Build complete: $(TARGET)"

$(OUT_DIR)/%.o: %.c $(INCS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(INCLUDE_PATH) -c $< -o $@

clean:
	rm -rf $(BUILD_ROOT)
