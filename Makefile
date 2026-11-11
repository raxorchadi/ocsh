CC = gcc
CFLAGS = -Wall -Wextra -g
TARGET = ocsh

.PHONY: all clean

all: $(TARGET)

$(TARGET): ocsh.c
	$(CC) $(CFLAGS) -o $(TARGET) ocsh.c -lreadline

clean:
	$(RM) $(TARGET)
