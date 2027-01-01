# Compiler and flags
CC         = gcc
CFLAGS     = -Wall -Wextra -Isrc/port -Isrc/protocol -Isrc/sim

# Sources shared by every example (driver backend + status helper)
COMMON_SRC = src/port/can_socketcan.c src/port/can_status.c
PROTOCOL_SRC = src/protocol/engine.c src/protocol/brake.c src/protocol/heartbeat.c src/protocol/parser.c src/protocol/rx_dispatcher.c src/protocol/engine_node.c src/protocol/brake_node.c src/protocol/dashboard_node.c src/sim/can_crc15.c

# Default target: build all examples
all: send recv test_engine test_brake test_heartbeat test_parser test_rx_dispatcher test_engine_node test_brake_node test_dashboard_node scenario_nominal scenario_node_killed scenario_restart scenario_overheat test_can_crc15 test_can_frame_bits test_can_bit_stuffing
 
send: examples/send.c $(COMMON_SRC)
	$(CC) $(CFLAGS) $^ -o $@

recv: examples/recv.c $(COMMON_SRC)
	$(CC) $(CFLAGS) $^ -o $@

test_engine: examples/test_engine.c src/protocol/engine.c
	$(CC) $(CFLAGS) $^ -o $@

test_brake: examples/test_brake.c src/protocol/brake.c
	$(CC) $(CFLAGS) $^ -o $@

test_heartbeat: examples/test_heartbeat.c src/protocol/heartbeat.c
	$(CC) $(CFLAGS) $^ -o $@

test_parser: examples/test_parser.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

test_rx_dispatcher: examples/test_rx_dispatcher.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

test_engine_node: examples/test_engine_node.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

test_brake_node: examples/test_brake_node.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

test_dashboard_node: examples/test_dashboard_node.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

scenario_nominal: examples/scenario_nominal.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

scenario_node_killed: examples/scenario_node_killed.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

scenario_restart: examples/scenario_restart.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

scenario_overheat: examples/scenario_overheat.c $(PROTOCOL_SRC)
	$(CC) $(CFLAGS) $^ -o $@

test_can_crc15: examples/test_can_crc15.c src/sim/can_crc15.c
	$(CC) $(CFLAGS) $^ -o $@

test_can_frame_bits: examples/test_can_frame_bits.c src/sim/can_frame_bits.c
	$(CC) $(CFLAGS) $^ -o $@

test_can_bit_stuffing: examples/test_can_bit_stuffing.c src/sim/can_bit_stuffing.c
	$(CC) $(CFLAGS) $^ -o $@


# Remove generated executables
clean:
	rm -f send recv test_engine test_brake test_heartbeat test_parser test_rx_dispatcher test_engine_node test_brake_node test_dashboard_node scenario_nominal scenario_node_killed scenario_restart scenario_overheat test_can_crc15 test_can_frame_bits test_can_bit_stuffing
# Targets that are not files
.PHONY: all clean