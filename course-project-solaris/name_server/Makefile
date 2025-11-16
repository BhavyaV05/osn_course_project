CC = gcc
CFLAGS = -Wall -Wextra -pthread -std=c99 -g
SRCDIR = src
INCDIR = include
TARGET = bin/name_server

all: $(TARGET)

$(TARGET): $(SRCDIR)/name_server.c
	mkdir -p bin
	$(CC) $(CFLAGS) -I$(INCDIR) $(SRCDIR)/name_server.c -o $(TARGET)

clean:
	rm -rf bin

.PHONY: all clean
