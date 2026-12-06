CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -std=c11 -g
LDFLAGS = -lgpiod
TARGET  = button_debounce
SRC     = button_debounce.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=valgrind.log ./$(TARGET)

clean:
	rm -f $(TARGET)
