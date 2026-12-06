# Compiler and flags
CC         = gcc
CFLAGS     = -Wall -Wextra -Isrc/port

# Sources shared by every example (driver backend + status helper)
COMMON_SRC = src/port/can_socketcan.c src/port/can_status.c

# Default target: build all examples
all: send recv

send: examples/send.c $(COMMON_SRC)
	$(CC) $(CFLAGS) $^ -o $@

recv: examples/recv.c $(COMMON_SRC)
	$(CC) $(CFLAGS) $^ -o $@

# Remove generated executables
clean:
	rm -f send recv

# Targets that are not files
.PHONY: all clean