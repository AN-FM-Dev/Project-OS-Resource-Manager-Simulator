#ifndef IPC_MANAGER_H
#define IPC_MANAGER_H

#include <semaphore.h>

// Define constants for IPC names, message lengths, and resource counts
#define IPC_NAME_LENGTH 64
#define IPC_MESSAGE_LENGTH 128
#define IPC_MAX_PROCESSES 100
#define IPC_RESOURCE_COUNT 3

typedef enum {
    IPC_CPU = 0,
    IPC_MEMORY,
    IPC_IO
} IpcResourceType;

typedef struct {
    int total_units;
    int available_units;
} IpcResourceInfo;

// Structure to hold shared state in shared memory
typedef struct {
    int completed_tasks;
    int last_worker_id;
    char last_message[IPC_MESSAGE_LENGTH];
    IpcResourceInfo resources[IPC_RESOURCE_COUNT];
    int allocation[IPC_MAX_PROCESSES][IPC_RESOURCE_COUNT];
    int resource_requests;
    int successful_requests;
} IpcSharedState;

// Structure to manage IPC resources
typedef struct {
    int shared_memory_fd;
    IpcSharedState *shared_state;
    sem_t *mutex;
    char shared_memory_name[IPC_NAME_LENGTH];
    char semaphore_name[IPC_NAME_LENGTH];
} IpcManager;

// Initialize the IPC manager
int initialize_ipc_manager(IpcManager *manager);

// Report worker completion
int report_worker_completion(const char *shared_memory_name, const char *semaphore_name, int worker_id);

// Request IPC resource
int request_ipc_resource(const char *shared_memory_name, const char *semaphore_name, int worker_id, IpcResourceType resource, int units);

int release_ipc_resource(const char *shared_memory_name, const char *semaphore_name, int worker_id, IpcResourceType resource, int units);

// Display the current IPC state
void display_ipc_state(const IpcManager *manager);

// Cleanup the IPC manager
void cleanup_ipc_manager(IpcManager *manager);

#endif
