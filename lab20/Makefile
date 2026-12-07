CC     = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -g
TARGET = serial_loopback
SRC    = serial_loopback.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET)

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=valgrind.log ./$(TARGET)

clean:
	rm -f $(TARGET)
