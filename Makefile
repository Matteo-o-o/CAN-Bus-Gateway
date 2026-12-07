# Compiler and flags
CC         = gcc
CFLAGS     = -Wall -Wextra -Isrc/port -Isrc/protocol

# Sources shared by every example (driver backend + status helper)
COMMON_SRC = src/port/can_socketcan.c src/port/can_status.c

# Default target: build all examples
all: send recv test_engine

send: examples/send.c $(COMMON_SRC)
	$(CC) $(CFLAGS) $^ -o $@

recv: examples/recv.c $(COMMON_SRC)
	$(CC) $(CFLAGS) $^ -o $@

test_engine: examples/test_engine.c src/protocol/engine.c
	$(CC) $(CFLAGS) $^ -o $@

# Remove generated executables
clean:
	rm -f send recv test_engine

# Targets that are not files
.PHONY: all clean