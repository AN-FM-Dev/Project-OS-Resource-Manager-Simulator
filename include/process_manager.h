#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include <sys/types.h>
#include "ipc_manager.h"

#define MAX_PROCESSES 10

// Enum to represent the state of a process
typedef enum {
    NEW,
    RUNNING,
    WAITING,
    READY,
    TERMINATED
} ProcessState;

// Structure to hold information about each process
typedef struct {
    int id;
    pid_t pid;
    ProcessState state;
    int exit_code;
    char pipe_message[IPC_MESSAGE_LENGTH];
} ProcessInfo;

// Global variables to manage processes and their pipes
void initialize_process_manager(void);

// Create a worker process without IPC support
int create_worker(int id);

// Create a worker process with IPC support
int create_worker_with_ipc(int id, const IpcManager *ipc_manager);

// Wait for all child processes to finish and update their states
void wait_for_all_processes(void);

// Display the current state of all processes
void display_processes(void);

#endif