// EXTRA: Simulated resource layer; outside the current Phase 1 and Phase 2 core.
#include <stdio.h>

#include "simulation_manager.h"

static int valid_process_id(int process_id) {
    return process_id >= 1 && process_id <= MAX_PROCESSES;
}

static int valid_resource(SimulatedResourceType resource) {
    return resource >= SIMULATED_CPU && resource < SIMULATED_RESOURCE_COUNT;
}

void initialize_simulation_manager(SimulationManager *manager) {
    if (manager == NULL) {
        return;
    }

    manager->resources[SIMULATED_CPU] = (SimulatedResourceInfo){"CPU", 4, 4};
    manager->resources[SIMULATED_MEMORY] =
        (SimulatedResourceInfo){"MEMORY", 1024, 1024};
    manager->resources[SIMULATED_IO] = (SimulatedResourceInfo){"IO", 2, 2};

    for (int process = 0; process < MAX_PROCESSES; process++) {
        for (int resource = 0; resource < SIMULATED_RESOURCE_COUNT; resource++) {
            manager->allocation[process][resource] = 0;
        }
    }
}

int request_simulated_resource(SimulationManager *manager, int process_id, SimulatedResourceType resource, int units) {
    if (manager == NULL || !valid_process_id(process_id) ||
        !valid_resource(resource) || units <= 0) {
        return -1;
    }

    if (manager->resources[resource].available_units < units) {
        return -1;
    }

    manager->resources[resource].available_units -= units;
    manager->allocation[process_id - 1][resource] += units;
    return 0;
}

int release_simulated_resource(SimulationManager *manager, int process_id, SimulatedResourceType resource, int units) {
    if (manager == NULL || !valid_process_id(process_id) ||
        !valid_resource(resource) || units <= 0) {
        return -1;
    }

    if (manager->allocation[process_id - 1][resource] < units) {
        return -1;
    }

    manager->allocation[process_id - 1][resource] -= units;
    manager->resources[resource].available_units += units;
    return 0;
}

void display_simulation_state(const SimulationManager *manager) {
    if (manager == NULL) {
        return;
    }

    printf("\n======= SIMULATED RESOURCE STATE =======\n");
    printf("%-10s %-10s %-10s\n", "RESOURCE", "TOTAL", "AVAILABLE");

    for (int resource = 0; resource < SIMULATED_RESOURCE_COUNT; resource++) {
        printf("%-10s %-10d %-10d\n",
               manager->resources[resource].name,
               manager->resources[resource].total_units,
               manager->resources[resource].available_units);
    }

    printf("\n%-10s %-10s %-10s %-10s\n",
           "PROCESS", "CPU", "MEMORY", "IO");
    for (int process = 0; process < MAX_PROCESSES; process++) {
        int has_allocation = 0;
        for (int resource = 0; resource < SIMULATED_RESOURCE_COUNT; resource++) {
            if (manager->allocation[process][resource] > 0) {
                has_allocation = 1;
                break;
            }
        }

        if (has_allocation) {
            printf("P%-9d %-10d %-10d %-10d\n",
                   process + 1,
                   manager->allocation[process][SIMULATED_CPU],
                   manager->allocation[process][SIMULATED_MEMORY],
                   manager->allocation[process][SIMULATED_IO]);
        }
    }
    printf("========================================\n");
}

// for GUI
// EXTRA: GUI data bridge; outside the Phase 1 and Phase 2 core.
int get_simulation_snapshot(const SimulationManager *manager,
                            SimulationManager *snapshot) {
    if (manager == NULL || snapshot == NULL) {
        return -1;
    }

    *snapshot = *manager;
    return 0;
}
