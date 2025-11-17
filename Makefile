CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

SOURCE = indexer_hash.c

TARGET = indexer

FILE ?= vanban.txt

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE)

run: all
	./$(TARGET) $(FILE)

clean:
	rm -f $(TARGET)

.PHONY: all run clean