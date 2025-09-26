CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic
TARGET = er_converter
SOURCE = main.c

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE)

clean:
	rm -f $(TARGET) output.txt

run: $(TARGET)
	./$(TARGET) input.er output.txt

.PHONY: clean run