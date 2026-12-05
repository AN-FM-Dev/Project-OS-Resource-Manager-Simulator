#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include <sys/types.h>
#include "ipc_manager.h"

// EXTRA: Capacity extended for GUI-selected logical process counts.
#define MAX_PROCESSES 100

//5 States
typedef enum {
    NEW,
    RUNNING,
    WAITING,
    READY,
    TERMINATED
} ProcessState;

//Create New DataType (ProcessInfo)
typedef struct {
    int id;
    pid_t pid;
    ProcessState state;
    unsigned long program_counter;
    int priority;
    int burst_time;
    int remaining_time;
    int waiting_time;
    int memory_size;
    int exit_code;
    char pipe_message[IPC_MESSAGE_LENGTH];
} ProcessInfo;

//Setting up the Process Manager before we start using it
void initialize_process_manager(void);

//Creating a new Worker Process
int create_worker(int id);

//Creating a Worker Process with real POSIX IPC endpoints
int create_worker_with_ipc(int id, const IpcManager *ipc_manager);

//Waiting for Child Processes to Finish
void wait_for_all_processes(void);

//Display process information
void display_processes(void);

// for GUI
// EXTRA: GUI data bridge; outside the Phase 1 and Phase 2 core.
int get_process_snapshot(ProcessInfo *snapshot, int capacity);

#endif
