# Host tests for driver_pid/App/core (pure C). Usage: make  (or: make clean)
CC      ?= gcc
APP     := ../driver_pid/App
INC     := -I$(APP)/config -I$(APP)/core -I.
CFLAGS  := -std=c11 -O2 -Wall -Wextra -Werror $(INC)
# Core is held to the firmware rules: no hidden double math, no silent narrowing.
CORE_CFLAGS := $(CFLAGS) -Wdouble-promotion -Wconversion -Wshadow
BUILD   := build

CORE_SRC := $(wildcard $(APP)/core/*.c)
CORE_OBJ := $(patsubst $(APP)/core/%.c,$(BUILD)/core_%.o,$(CORE_SRC))
TESTS    := test_pid test_command_parser test_conversions test_tacho_loss

.PHONY: all run clean
all: run

run: $(addprefix $(BUILD)/,$(TESTS))
	@fail=0; for t in $^; do $$t || fail=1; done; exit $$fail

$(BUILD)/core_%.o: $(APP)/core/%.c $(wildcard $(APP)/core/*.h) $(APP)/config/app_config.h | $(BUILD)
	$(CC) $(CORE_CFLAGS) -c $< -o $@

$(BUILD)/test_pid: test_pid.c reference_pid.c $(CORE_OBJ) | $(BUILD)
	$(CC) $(CFLAGS) $^ -lm -o $@

$(BUILD)/test_%: test_%.c $(CORE_OBJ) | $(BUILD)
	$(CC) $(CFLAGS) $^ -lm -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
