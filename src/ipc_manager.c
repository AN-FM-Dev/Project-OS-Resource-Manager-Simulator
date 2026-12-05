#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ipc_manager.h"

static void reset_manager(IpcManager *manager) {
    manager->shared_memory_fd = -1;
    manager->shared_state = NULL;
    manager->mutex = SEM_FAILED;
}

int initialize_ipc_manager(IpcManager *manager) {
    if (manager == NULL) {
        return -1;
    }

    reset_manager(manager);
    snprintf(manager->shared_memory_name, IPC_NAME_LENGTH, "/osrm_shm_%ld", (long)getpid());
    snprintf(manager->semaphore_name, IPC_NAME_LENGTH, "/osrm_sem_%ld", (long)getpid());

    shm_unlink(manager->shared_memory_name);
    sem_unlink(manager->semaphore_name);

    manager->shared_memory_fd = shm_open(manager->shared_memory_name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (manager->shared_memory_fd == -1) {
        perror("shm_open failed");
        return -1;
    }

    if (ftruncate(manager->shared_memory_fd, sizeof(IpcSharedState)) == -1) {
        perror("ftruncate failed");
        cleanup_ipc_manager(manager);
        return -1;
    }

    manager->shared_state = mmap(NULL, sizeof(IpcSharedState), PROT_READ | PROT_WRITE, MAP_SHARED, manager->shared_memory_fd, 0);
    if (manager->shared_state == MAP_FAILED) {
        perror("mmap failed");
        manager->shared_state = NULL;
        cleanup_ipc_manager(manager);
        return -1;
    }

    manager->mutex = sem_open(manager->semaphore_name, O_CREAT | O_EXCL, 0600, 1);
    if (manager->mutex == SEM_FAILED) {
        perror("sem_open failed");
        cleanup_ipc_manager(manager);
        return -1;
    }

    memset(manager->shared_state, 0, sizeof(IpcSharedState));
    return 0;
}

int report_worker_completion(const char *shared_memory_name, const char *semaphore_name, int worker_id) {
    if (shared_memory_name == NULL || semaphore_name == NULL || worker_id < 1) {
        return -1;
    }

    int shared_memory_fd = shm_open(shared_memory_name, O_RDWR, 0);
    if (shared_memory_fd == -1) {
        return -1;
    }

    IpcSharedState *shared_state = mmap(NULL, sizeof(IpcSharedState), PROT_READ | PROT_WRITE, MAP_SHARED, shared_memory_fd, 0);
    if (shared_state == MAP_FAILED) {
        close(shared_memory_fd);
        return -1;
    }

    sem_t *mutex = sem_open(semaphore_name, 0);
    if (mutex == SEM_FAILED) {
        munmap(shared_state, sizeof(IpcSharedState));
        close(shared_memory_fd);
        return -1;
    }

    while (sem_wait(mutex) == -1 && errno == EINTR) {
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

void display_ipc_state(const IpcManager *manager) {
    if (manager == NULL || manager->shared_state == NULL ||
        manager->mutex == SEM_FAILED) {
        return;
    }

    while (sem_wait(manager->mutex) == -1 && errno == EINTR) {
    }

    printf("\n========== IPC STATE ==========\n");
    printf("Completed tasks: %d\n", manager->shared_state->completed_tasks);
    printf("Last worker:     %d\n", manager->shared_state->last_worker_id);
    printf("Last message:    %s\n", manager->shared_state->last_message);
    printf("================================\n");

    sem_post(manager->mutex);
}

// for GUI
// EXTRA: GUI data bridge; outside the Phase 1 and Phase 2 core.
int get_ipc_snapshot(const IpcManager *manager, IpcSharedState *snapshot) {
    if (manager == NULL || manager->shared_state == NULL ||
        manager->mutex == SEM_FAILED || snapshot == NULL) {
        return -1;
    }

    while (sem_wait(manager->mutex) == -1 && errno == EINTR) {
    }
    *snapshot = *manager->shared_state;
    sem_post(manager->mutex);

    return 0;
}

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
