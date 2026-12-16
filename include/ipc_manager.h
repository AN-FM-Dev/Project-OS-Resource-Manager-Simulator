#ifndef IPC_MANAGER_H
#define IPC_MANAGER_H

#include <semaphore.h>

#define IPC_NAME_LENGTH 64
#define IPC_MESSAGE_LENGTH 128

// Enum to represent the types of resources managed by IPC
typedef struct {
    int completed_tasks;
    int last_worker_id;
    char last_message[IPC_MESSAGE_LENGTH];
} IpcSharedState;

// Enum to represent the types of resources managed by IPC
typedef struct {
    int shared_memory_fd;
    IpcSharedState *shared_state;
    sem_t *mutex;
    char shared_memory_name[IPC_NAME_LENGTH];
    char semaphore_name[IPC_NAME_LENGTH];
} IpcManager;

// Enum to represent the types of resources managed by IPC
int initialize_ipc_manager(IpcManager *manager);


// Request a resource for a worker process
int report_worker_completion(
    const char *shared_memory_name,
    const char *semaphore_name,
    int worker_id
);


// Request a resource for a worker process
void display_ipc_state(const IpcManager *manager);

// Release a resource for a worker process
void cleanup_ipc_manager(IpcManager *manager);

#endif