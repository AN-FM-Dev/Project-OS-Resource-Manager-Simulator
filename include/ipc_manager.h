#ifndef IPC_MANAGER_H
#define IPC_MANAGER_H

#include <semaphore.h>

#define IPC_NAME_LENGTH 64
#define IPC_MESSAGE_LENGTH 128

typedef struct {
    int completed_tasks;
    int last_worker_id;
    char last_message[IPC_MESSAGE_LENGTH];
} IpcSharedState;

typedef struct {
    int shared_memory_fd;
    IpcSharedState *shared_state;
    sem_t *mutex;
    char shared_memory_name[IPC_NAME_LENGTH];
    char semaphore_name[IPC_NAME_LENGTH];
} IpcManager;

int initialize_ipc_manager(IpcManager *manager);
int report_worker_completion(const char *shared_memory_name,
                             const char *semaphore_name, int worker_id);
void display_ipc_state(const IpcManager *manager);

// for GUI
// EXTRA: GUI data bridge; outside the Phase 1 and Phase 2 core.
int get_ipc_snapshot(const IpcManager *manager, IpcSharedState *snapshot);

void cleanup_ipc_manager(IpcManager *manager);

#endif
