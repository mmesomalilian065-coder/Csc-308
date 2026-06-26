CC = gcc
CFLAGS = -Wall -Wextra -g -std=c99
LDFLAGS = -lpthread
TARGET = mutex_demo
SOURCES = mutex_lock_demo.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Compilation successful!"
	@echo "Run with: ./$(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
	@echo "✓ Clean successful!"

help:
	@echo "Available targets:"
	@echo "  make        - Compile the program"
	@echo "  make clean  - Remove compiled files"
	@echo "  make help   - Show this help message"
