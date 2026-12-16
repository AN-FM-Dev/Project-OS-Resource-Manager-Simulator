#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ipc_manager.h"

// Reset the IpcManager structure to a known state
static void reset_manager(IpcManager *manager) {
    manager->shared_memory_fd = -1;
    manager->shared_state = NULL;
    manager->mutex = SEM_FAILED;
}

static int valid_resource_request(int worker_id, IpcResourceType resource, int units) {
    return worker_id >= 1 && worker_id <= IPC_MAX_PROCESSES &&
           resource >= IPC_CPU && resource < IPC_RESOURCE_COUNT && units > 0;
}

static int open_ipc_state(const char *shared_memory_name, const char *semaphore_name, int *shared_memory_fd, IpcSharedState **shared_state, sem_t **mutex) {
    *shared_memory_fd = shm_open(shared_memory_name, O_RDWR, 0);
    if (*shared_memory_fd == -1) return -1;

    *shared_state = mmap(NULL, sizeof(IpcSharedState), PROT_READ | PROT_WRITE, MAP_SHARED, *shared_memory_fd, 0);
    if (*shared_state == MAP_FAILED) {
        close(*shared_memory_fd);
        return -1;
    }

    *mutex = sem_open(semaphore_name, 0);
    if (*mutex == SEM_FAILED) {
        munmap(*shared_state, sizeof(IpcSharedState));
        close(*shared_memory_fd);
        return -1;
    }

    return 0;
}

static void close_ipc_state(int shared_memory_fd, IpcSharedState *shared_state, sem_t *mutex) {
    sem_close(mutex);
    munmap(shared_state, sizeof(IpcSharedState));
    close(shared_memory_fd);
}

static int lock_ipc_state(sem_t *mutex) {
    while (sem_wait(mutex) == -1) {
        if (errno != EINTR) return -1;
    }
    return 0;
}

// Initialize the IPC manager by creating shared memory and semaphore
int initialize_ipc_manager(IpcManager *manager) {
    if (manager == NULL) {
        return -1;
    }

    reset_manager(manager);
    // Generate unique names for shared memory and semaphore based on the process ID
    snprintf(manager->shared_memory_name, IPC_NAME_LENGTH, "/osrm_shm_%ld", (long)getpid());
    snprintf(manager->semaphore_name, IPC_NAME_LENGTH, "/osrm_sem_%ld", (long)getpid());

    shm_unlink(manager->shared_memory_name);
    sem_unlink(manager->semaphore_name);

    manager->shared_memory_fd = shm_open(manager->shared_memory_name, O_CREAT | O_EXCL | O_RDWR, 0600);
    // Check if shm_open failed
    if (manager->shared_memory_fd == -1) {
        perror("shm_open failed");
        return -1;
    }

    // Set the size of the shared memory object
    if (ftruncate(manager->shared_memory_fd, sizeof(IpcSharedState)) == -1) {
        perror("ftruncate failed");
        cleanup_ipc_manager(manager);
        return -1;
    }

    manager->shared_state = mmap(NULL, sizeof(IpcSharedState), PROT_READ | PROT_WRITE, MAP_SHARED, manager->shared_memory_fd, 0);
    // Check if mmap failed
    if (manager->shared_state == MAP_FAILED) {
        perror("mmap failed");
        manager->shared_state = NULL;
        cleanup_ipc_manager(manager);
        return -1;
    }

    manager->mutex = sem_open(manager->semaphore_name, O_CREAT | O_EXCL, 0600, 1);
    // Check if sem_open failed
    if (manager->mutex == SEM_FAILED) {
        perror("sem_open failed");
        cleanup_ipc_manager(manager);
        return -1;
    }

    memset(manager->shared_state, 0, sizeof(IpcSharedState));
    manager->shared_state->resources[IPC_CPU] = (IpcResourceInfo){4, 4};
    manager->shared_state->resources[IPC_MEMORY] = (IpcResourceInfo){1024, 1024};
    manager->shared_state->resources[IPC_IO] = (IpcResourceInfo){2, 2};
    return 0;
}

// Report worker completion by updating shared memory and semaphore
int report_worker_completion(const char *shared_memory_name, const char *semaphore_name, int worker_id) {
    if (shared_memory_name == NULL || semaphore_name == NULL || worker_id < 1) { return -1; }

    int shared_memory_fd = shm_open(shared_memory_name, O_RDWR, 0);
    // Check if shm_open failed
    if (shared_memory_fd == -1) { return -1; }

    IpcSharedState *shared_state = mmap(NULL, sizeof(IpcSharedState), PROT_READ | PROT_WRITE, MAP_SHARED, shared_memory_fd, 0);
    // Check if mmap failed
    if (shared_state == MAP_FAILED) {
        close(shared_memory_fd);
        return -1;
    }

    sem_t *mutex = sem_open(semaphore_name, 0);
    // Check if sem_open failed
    if (mutex == SEM_FAILED) {
        munmap(shared_state, sizeof(IpcSharedState));
        close(shared_memory_fd);
        return -1;
    }

    // Lock the semaphore to ensure exclusive access to shared memory
    if (lock_ipc_state(mutex) != 0) {
        close_ipc_state(shared_memory_fd, shared_state, mutex);
        return -1;
    }

    shared_state->completed_tasks++;
    shared_state->last_worker_id = worker_id;
    snprintf(shared_state->last_message, IPC_MESSAGE_LENGTH, "Worker %d reported completion", worker_id);

    int result = sem_post(mutex);
    sem_close(mutex);
    munmap(shared_state, sizeof(IpcSharedState));
    close(shared_memory_fd);

    return result == 0 ? 0 : -1;
}

int request_ipc_resource(const char *shared_memory_name, const char *semaphore_name, int worker_id, IpcResourceType resource, int units) {
    if (shared_memory_name == NULL || semaphore_name == NULL || !valid_resource_request(worker_id, resource, units)) return -1;

    int shared_memory_fd;
    IpcSharedState *shared_state;
    sem_t *mutex;

    if (open_ipc_state(shared_memory_name, semaphore_name, &shared_memory_fd, &shared_state, &mutex) != 0) return -1;
    if (lock_ipc_state(mutex) != 0) {
        close_ipc_state(shared_memory_fd, shared_state, mutex);
        return -1;
    }

    shared_state->resource_requests++;
    int granted = shared_state->resources[resource].available_units >= units;

    if (granted) {
        shared_state->resources[resource].available_units -= units;
        shared_state->allocation[worker_id - 1][resource] += units;
        shared_state->successful_requests++;
    }

    sem_post(mutex);
    close_ipc_state(shared_memory_fd, shared_state, mutex);
    return granted ? 0 : -1;
}

int release_ipc_resource(const char *shared_memory_name, const char *semaphore_name, int worker_id, IpcResourceType resource, int units) {
    if (shared_memory_name == NULL || semaphore_name == NULL || !valid_resource_request(worker_id, resource, units)) return -1;

    int shared_memory_fd;
    IpcSharedState *shared_state;
    sem_t *mutex;

    if (open_ipc_state(shared_memory_name, semaphore_name, &shared_memory_fd, &shared_state, &mutex) != 0) return -1;
    if (lock_ipc_state(mutex) != 0) {
        close_ipc_state(shared_memory_fd, shared_state, mutex);
        return -1;
    }

    int owned_units = shared_state->allocation[worker_id - 1][resource];

    if (owned_units < units) {
        sem_post(mutex);
        close_ipc_state(shared_memory_fd, shared_state, mutex);
        return -1;
    }

    shared_state->allocation[worker_id - 1][resource] -= units;
    shared_state->resources[resource].available_units += units;

    sem_post(mutex);
    close_ipc_state(shared_memory_fd, shared_state, mutex);
    return 0;
}

void display_ipc_state(const IpcManager *manager) {
    if (manager == NULL || manager->shared_state == NULL || manager->mutex == SEM_FAILED) { return; }

    // Wait for the semaphore to ensure exclusive access to shared memory
    if (lock_ipc_state(manager->mutex) != 0) return;

    printf("\n========== IPC STATE ==========\n");
    printf("Completed tasks: %d\n", manager->shared_state->completed_tasks);
    printf("Last worker:     %d\n", manager->shared_state->last_worker_id);
    printf("Last message:    %s\n", manager->shared_state->last_message);
    printf("Resource requests: %d\n", manager->shared_state->resource_requests);
    printf("Successful requests: %d\n", manager->shared_state->successful_requests);
    printf("\nRESOURCE   TOTAL   AVAILABLE\n");
    printf("CPU        %d       %d\n", manager->shared_state->resources[IPC_CPU].total_units, manager->shared_state->resources[IPC_CPU].available_units);
    printf("MEMORY     %d    %d\n", manager->shared_state->resources[IPC_MEMORY].total_units, manager->shared_state->resources[IPC_MEMORY].available_units);
    printf("IO         %d       %d\n", manager->shared_state->resources[IPC_IO].total_units, manager->shared_state->resources[IPC_IO].available_units);
    printf("\nWORKER ALLOCATION\n");
    printf("WORKER     CPU     MEMORY  IO\n");
    for (int worker = 0; worker < IPC_MAX_PROCESSES; worker++) {
        int has_allocation = manager->shared_state->allocation[worker][IPC_CPU] > 0 || manager->shared_state->allocation[worker][IPC_MEMORY] > 0 || manager->shared_state->allocation[worker][IPC_IO] > 0;
        if (has_allocation) printf("%-10d %-7d %-7d %d\n", worker + 1, manager->shared_state->allocation[worker][IPC_CPU], manager->shared_state->allocation[worker][IPC_MEMORY], manager->shared_state->allocation[worker][IPC_IO]);
    }
    printf("================================\n");
    sem_post(manager->mutex);
}

// Cleanup the resources from shared memory and semaphore
void cleanup_ipc_manager(IpcManager *manager) {
    if (manager == NULL) {
        return;
    }

    if (manager->mutex != SEM_FAILED) {
        sem_close(manager->mutex);
        manager->mutex = SEM_FAILED;
    }

    if (manager->shared_state != NULL) {
        munmap(manager->shared_state, sizeof(IpcSharedState));
        manager->shared_state = NULL;
    }

    if (manager->shared_memory_fd != -1) {
        close(manager->shared_memory_fd);
        manager->shared_memory_fd = -1;
    }

    if (manager->shared_memory_name[0] != '\0') {
        shm_unlink(manager->shared_memory_name);
    }
    if (manager->semaphore_name[0] != '\0') {
        sem_unlink(manager->semaphore_name);
    }
}
