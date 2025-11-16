CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
SRCDIR = src
INCDIR = include
OBJDIR = obj
BINDIR = bin

# Source files
SOURCES = $(wildcard $(SRCDIR)/*.c) main.c
OBJECTS = $(SOURCES:%.c=$(OBJDIR)/%.o)
TARGET = $(BINDIR)/client

# Create directories
$(shell mkdir -p $(OBJDIR) $(OBJDIR)/$(SRCDIR) $(BINDIR))

# Default target
all: $(TARGET)

# Link the executable
$(TARGET): $(OBJECTS)
    $(CC) $(OBJECTS) -o $(TARGET)

# Compile source files
$(OBJDIR)/%.o: %.c
    $(CC) $(CFLAGS) -I$(INCDIR) -c $< -o $@

# Clean build files
clean:
    rm -rf $(OBJDIR) $(BINDIR)

# Install (copy to system path)
install: $(TARGET)
    cp $(TARGET) /usr/local/bin/dfs-client

# Uninstall
uninstall:
    rm -f /usr/local/bin/dfs-client

# Run the client
run: $(TARGET)
    ./$(TARGET)

.PHONY: all clean install uninstall run