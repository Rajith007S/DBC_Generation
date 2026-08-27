CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11

TARGET = can_transmitter
SOURCE = src/can_transmitter.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
