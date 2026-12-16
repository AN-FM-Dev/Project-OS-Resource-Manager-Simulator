#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "ipc_manager.h"

typedef struct {
    int worker_id;
    int task_id;
    int *completed_steps;
    pthread_mutex_t *progress_mutex;
    const char *shared_memory_name;
    const char *semaphore_name;
} ThreadTask;


static void *run_thread_task(void *argument) {
    ThreadTask *task = argument;
    int resource_acquired = 0;

    printf("[Worker %d] Thread %d started\n", task->worker_id, task->task_id);

    if (task->shared_memory_name != NULL) {
        resource_acquired = request_ipc_resource(task->shared_memory_name, task->semaphore_name, task->worker_id, IPC_CPU, 1) == 0;
        printf("[Worker %d] Thread %d resource request: %s\n", task->worker_id, task->task_id, resource_acquired ? "GRANTED" : "DENIED");
    }

    sleep(1);

    pthread_mutex_lock(task->progress_mutex);
    (*task->completed_steps)++;
    printf("[Worker %d] Thread %d updated shared progress: %d/2\n", task->worker_id, task->task_id, *task->completed_steps);
    pthread_mutex_unlock(task->progress_mutex);

    if (resource_acquired) {
        release_ipc_resource(task->shared_memory_name, task->semaphore_name, task->worker_id, IPC_CPU, 1);
        printf("[Worker %d] Thread %d released CPU resource\n", task->worker_id, task->task_id);
    }

    return NULL;
}

int main(int argc, char *argv[]) {

    if (argc != 2 && argc != 5)
        return 1;

    int id = atoi(argv[1]); // transform the ID from string to integer
    printf("[Worker %d] Started | PID: %d | Parent PID: %d\n", id, getpid(), getppid());
    pthread_t threads[2];
    ThreadTask tasks[2];
    pthread_mutex_t progress_mutex = PTHREAD_MUTEX_INITIALIZER;
    int completed_steps = 0;

    for (int i = 0; i < 2; i++) {
        tasks[i] = (ThreadTask){id, i + 1, &completed_steps, &progress_mutex, argc == 5 ? argv[2] : NULL, argc == 5 ? argv[3] : NULL};
        if (pthread_create(&threads[i], NULL, run_thread_task, &tasks[i]) != 0) {
            fprintf(stderr, "[Worker %d] pthread_create failed\n", id);
            return 2;
        }
    }

    for (int i = 0; i < 2; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&progress_mutex);
    printf("[Worker %d] Task completed\n", id);

    if (argc == 5) {
        int pipe_fd = atoi(argv[4]);
        const char *pipe_message = "worker completion sent through pipe";
        size_t message_length = strlen(pipe_message) + 1;

        if (write(pipe_fd, pipe_message, message_length) != (ssize_t)message_length) {
            fprintf(stderr, "[Worker %d] pipe write failed\n", id);
            close(pipe_fd);
            return 2;
        }
        close(pipe_fd);
    }

    if (argc == 5 && report_worker_completion(argv[2], argv[3], id) != 0) {
        fprintf(stderr, "[Worker %d] IPC completion report failed\n", id);
        return 2;
    }

    return 0;
}
