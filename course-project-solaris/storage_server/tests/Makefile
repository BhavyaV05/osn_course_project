CC = gcc
CFLAGS = -Wall -Wextra -pthread -I../include
SRCDIR = ../src
TEST_SRCDIR = .
OBJDIR = obj
BINDIR = bin

SOURCES = $(wildcard $(SRCDIR)/*.c)
TEST_SOURCES = $(wildcard $(TEST_SRCDIR)/test_*.c)
OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
TEST_OBJECTS = $(TEST_SOURCES:$(TEST_SRCDIR)/%.c=$(OBJDIR)/%.o)
TEST_TARGET = $(BINDIR)/test_runner

.PHONY: all clean test

all: directories $(TEST_TARGET)

$(TEST_TARGET): $(OBJECTS) $(TEST_OBJECTS)
	$(CC) $(OBJECTS) $(TEST_OBJECTS) -o $@ $(CFLAGS)

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/%.o: $(TEST_SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

directories:
	mkdir -p $(OBJDIR) $(BINDIR)

test: all
	./$(TEST_TARGET)

clean:
	rm -rf $(OBJDIR) $(BINDIR) test_storage

.PHONY: all clean test directories