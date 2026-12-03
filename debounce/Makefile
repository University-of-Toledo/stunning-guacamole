# Makefile - CSET 3150 debounce
#
# Builds Morse against whichever libgpiod is installed:
#   libgpiod 1.x (Raspberry Pi OS Bookworm) -> v1 API
#   libgpiod 2.x (Raspberry Pi OS Trixie)   -> v2 API (-DGPIOD_API_V2)

CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Werror -O2 -g
TARGET  := debounce
SRC     := debounce.c

GPIOD_VERSION := $(shell pkg-config --modversion libgpiod 2>/dev/null)
GPIOD_MAJOR   := $(firstword $(subst ., ,$(GPIOD_VERSION)))
GPIOD_CFLAGS  := $(shell pkg-config --cflags libgpiod 2>/dev/null)
GPIOD_LIBS    := $(shell pkg-config --libs libgpiod 2>/dev/null)

ifeq ($(GPIOD_VERSION),)
  $(warning libgpiod not found by pkg-config; install libgpiod-dev)
  GPIOD_LIBS := -lgpiod
endif

ifeq ($(GPIOD_MAJOR),2)
  CFLAGS += -DGPIOD_API_V2
endif

.PHONY: all clean run valgrind info

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(GPIOD_CFLAGS) -o $@ $< $(GPIOD_LIBS)

info:
	@echo "libgpiod version: $(if $(GPIOD_VERSION),$(GPIOD_VERSION),not found)"
	@echo "API used:         $(if $(filter 2,$(GPIOD_MAJOR)),v2,v1)"

run: $(TARGET)
	./$(TARGET)

# One full cycle, then a clean exit; log saved for grading.
valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
		--error-exitcode=1 --log-file=valgrind.log ./$(TARGET) -n 2 -d 200
	@tail -n 12 valgrind.log

clean:
	rm -f $(TARGET) valgrind.log
