CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
LDFLAGS = -pthread

all: bin/worker bin/os_manager

bin:
	mkdir -p bin

bin/worker: src/worker.c src/ipc_manager.c include/ipc_manager.h | bin
	$(CC) $(CFLAGS) src/worker.c src/ipc_manager.c $(LDFLAGS) -o bin/worker

bin/os_manager: src/main.c src/process_manager.c src/simulation_manager.c src/ipc_manager.c \
	include/process_manager.h include/simulation_manager.h include/ipc_manager.h | bin
	$(CC) $(CFLAGS) src/main.c src/process_manager.c src/simulation_manager.c src/ipc_manager.c $(LDFLAGS) -o bin/os_manager

clean:
	rm -f bin/worker bin/os_manager
