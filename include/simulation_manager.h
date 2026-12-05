// EXTRA: Simulated resource layer; outside the current Phase 1 and Phase 2 core.
#ifndef SIMULATION_MANAGER_H
#define SIMULATION_MANAGER_H

#include "process_manager.h"

#define SIMULATED_RESOURCE_COUNT 3

typedef enum {
    SIMULATED_CPU = 0,
    SIMULATED_MEMORY,
    SIMULATED_IO
} SimulatedResourceType;

typedef struct {
    const char *name;
    int total_units;
    int available_units;
} SimulatedResourceInfo;

typedef struct {
    SimulatedResourceInfo resources[SIMULATED_RESOURCE_COUNT];
    int allocation[MAX_PROCESSES][SIMULATED_RESOURCE_COUNT];
} SimulationManager;

void initialize_simulation_manager(SimulationManager *manager);
int request_simulated_resource(SimulationManager *manager, int process_id, SimulatedResourceType resource, int units);
int release_simulated_resource(SimulationManager *manager, int process_id, SimulatedResourceType resource, int units);
void display_simulation_state(const SimulationManager *manager);

// for GUI
// EXTRA: GUI data bridge; outside the Phase 1 and Phase 2 core.
int get_simulation_snapshot(const SimulationManager *manager, SimulationManager *snapshot);

#endif
