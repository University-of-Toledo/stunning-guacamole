CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -std=c11 -g
LDFLAGS = -lgpiod
TARGET  = morse
SRC     = morse.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET) "SOS 1" 150

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=valgrind.log ./$(TARGET) "SOS 1" 150

clean:
	rm -f $(TARGET)
