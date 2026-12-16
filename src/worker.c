#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ipc_manager.h"

typedef struct {
    int worker_id;
    int thread_id;
    int *completed_steps;
    pthread_mutex_t *progress_mutex;
} ThreadTask;

/* Execute one thread task */
static void *run_thread_task(void *argument) {
    ThreadTask *task = argument;

    printf("[Worker %d] Thread %d started\n", task->worker_id, task->thread_id);

    sleep(1);

    pthread_mutex_lock(task->progress_mutex);

    (*task->completed_steps)++;

    printf("[Worker %d] Thread %d progress: %d/2\n", task->worker_id, task->thread_id, *task->completed_steps);

    pthread_mutex_unlock(task->progress_mutex);

    return NULL;
}

/* Start worker and create its threads */
int main(int argc, char *argv[]) {
    if (argc != 5) return 1;

    int worker_id = atoi(argv[1]); 

    printf("[Worker %d] Started | PID: %d | Parent PID: %d\n", worker_id, getpid(), getppid());

    // 
    pthread_t threads[2];
    ThreadTask tasks[2];

    pthread_mutex_t progress_mutex = PTHREAD_MUTEX_INITIALIZER;
    int completed_steps = 0;

    for (int i = 0; i < 2; i++) {
        tasks[i].worker_id = worker_id;
        tasks[i].thread_id = i + 1;
        tasks[i].completed_steps = &completed_steps;
        tasks[i].progress_mutex = &progress_mutex;

        if (pthread_create(&threads[i], NULL, run_thread_task, &tasks[i]) != 0) {
            fprintf(stderr, "[Worker %d] pthread_create failed\n", worker_id);
            return 2;
        }
    }

    for (int i = 0; i < 2; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&progress_mutex);

    printf("[Worker %d] Task completed\n", worker_id);

    int pipe_fd = atoi(argv[4]);
    const char *message = "worker completion sent through pipe";
    size_t message_length = strlen(message) + 1;

    // Send completion message to the main controller via pipe
    if (write(pipe_fd, message, message_length) != (ssize_t)message_length) {
        fprintf(stderr, "[Worker %d] pipe write failed\n", worker_id);
        close(pipe_fd);
        return 2;
    }

    close(pipe_fd);

    // Report completion to the main controller via IPC
    if (report_worker_completion(argv[2], argv[3], worker_id) != 0) {
        fprintf(stderr, "[Worker %d] IPC report failed\n", worker_id);
        return 2;
    }

    return 0;
}