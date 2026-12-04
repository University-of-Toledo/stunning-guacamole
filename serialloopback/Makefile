# Makefile - CSET 3150 serial loopback lab
#
# Runs the GPIO against whichever libgpiod is installed:
#   libgpiod 1.x (Raspberry Pi OS Bookworm) -> v1 API
#   libgpiod 2.x (Raspberry Pi OS Trixie)   -> v2 API (-DGPIOD_API_V2)

CC      := gcc
CFLAGS  := -Wall -Wextra -Werror
TARGET  := serialloopback
SRC     := serialloopback.c

.PHONY: all run valgrind clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes --error-exitcode=1 ./$(TARGET)

clean:
	rm -f $(TARGET)
