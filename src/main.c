#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ipc_manager.h"
#include "process_manager.h"
#include "simulation_manager.h"

// for GUI
static int run_gui_process(int process_id);

int main(int argc, char *argv[]) {
    // for GUI
    if (argc == 3 && strcmp(argv[1], "--gui-process") == 0) {
        return run_gui_process(atoi(argv[2]));
    }
    SimulationManager simulation_manager;
    IpcManager ipc_manager;


    printf("OS Resource Manager\n");
    printf("Phase 1 + Phase 2: Process Management, IPC & Synchronization\n\n");

    initialize_process_manager();
    initialize_simulation_manager(&simulation_manager);

    if (initialize_ipc_manager(&ipc_manager) != 0) {
        fprintf(stderr, "Failed to initialize IPC manager\n");
        return 1;
    }

    printf("Simulated resource manager initialized.\n");
    display_simulation_state(&simulation_manager);

    printf("\nSimulated allocation example:\n");
    request_simulated_resource(&simulation_manager, 1, SIMULATED_CPU, 1);
    request_simulated_resource(&simulation_manager, 1, SIMULATED_MEMORY, 256);
    request_simulated_resource(&simulation_manager, 2, SIMULATED_IO, 1);
    display_simulation_state(&simulation_manager);

    release_simulated_resource(&simulation_manager, 1, SIMULATED_CPU, 1);
    release_simulated_resource(&simulation_manager, 1, SIMULATED_MEMORY, 256);
    release_simulated_resource(&simulation_manager, 2, SIMULATED_IO, 1);

    printf("Creating Worker Processes...\n");

    for (int i = 1; i <= 3; i++) {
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

// for GUI
static int run_gui_process(int process_id) {
    SimulationManager simulation_manager;
    IpcManager ipc_manager;
    ProcessInfo process_snapshot[MAX_PROCESSES];
    IpcSharedState ipc_snapshot;

    if (process_id < 1 || process_id > MAX_PROCESSES) {
        return 1;
    }

    initialize_process_manager();
    initialize_simulation_manager(&simulation_manager);
    if (initialize_ipc_manager(&ipc_manager) != 0) {
        return 1;
    }

    request_simulated_resource(&simulation_manager, process_id,
                               SIMULATED_CPU, 1);
    request_simulated_resource(&simulation_manager, process_id,
                               SIMULATED_MEMORY, 128);
    request_simulated_resource(&simulation_manager, process_id,
                               SIMULATED_IO, 1);

    if (create_worker_with_ipc(process_id, &ipc_manager) == -1) {
        cleanup_ipc_manager(&ipc_manager);
        return 1;
    }

    wait_for_all_processes();

    int process_count = get_process_snapshot(process_snapshot, MAX_PROCESSES);
    int ipc_result = get_ipc_snapshot(&ipc_manager, &ipc_snapshot);
    if (process_count != 1 || ipc_result != 0) {
        cleanup_ipc_manager(&ipc_manager);
        return 1;
    }

    printf("GUI_RESULT {\"id\":%d,\"pid\":%d,\"state\":%d,"
           "\"exit_code\":%d,\"completed_tasks\":%d,"
           "\"last_worker_id\":%d,\"message\":\"%s\","
           "\"pipe_message\":\"%s\"}\n",
           process_snapshot[0].id,
           (int)process_snapshot[0].pid,
           process_snapshot[0].state,
           process_snapshot[0].exit_code,
           ipc_snapshot.completed_tasks,
           ipc_snapshot.last_worker_id,
           ipc_snapshot.last_message,
           process_snapshot[0].pipe_message);

    release_simulated_resource(&simulation_manager, process_id,
                               SIMULATED_CPU, 1);
    release_simulated_resource(&simulation_manager, process_id,
                               SIMULATED_MEMORY, 128);
    release_simulated_resource(&simulation_manager, process_id,
                               SIMULATED_IO, 1);
    cleanup_ipc_manager(&ipc_manager);
    return 0;
}
