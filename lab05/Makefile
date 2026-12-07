CC     = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -g
TARGET = string_toolkit
SRC    = string_toolkit.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
