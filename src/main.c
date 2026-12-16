#include <stdio.h>
#include "ipc_manager.h"
#include "process_manager.h"

/* Function: Start the main terminal program */
int main(void) {
    // Initialize the IPC manager
    IpcManager ipc_manager;

    printf("OS Resource Manager\n");
    printf("Phase 1 + Phase 2: Process Management, IPC & Synchronization\n\n");

    initialize_process_manager();

    // check if IPC manager initializes successfully
    if (initialize_ipc_manager(&ipc_manager) != 0) {
        fprintf(stderr, "Failed to initialize IPC manager\n");
        return 1;
    }

    printf("Creating Worker Processes...\n");

    int num_processes = 5;

    for (int i = 1; i <= num_processes; i++) {
        // check if worker process is created successfully
        if (create_worker_with_ipc(i, &ipc_manager) == -1) {
            printf("Failed to create Worker %d\n", i);
        }
    }

    wait_for_all_processes();
    display_processes();
    display_ipc_state(&ipc_manager);
    cleanup_ipc_manager(&ipc_manager);

    return 0;
}
