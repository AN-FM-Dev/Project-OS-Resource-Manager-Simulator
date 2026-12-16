#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include "process_manager.h"

static ProcessInfo processes[MAX_PROCESSES];
static int process_count = 0;
static int process_pipes[MAX_PROCESSES][2];

void initialize_process_manager(void) {
    process_count = 0;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        process_pipes[i][0] = -1; // Read
        process_pipes[i][1] = -1; // Write
        processes[i].pipe_message[0] = '\0';
    }
}

static int create_worker_internal(int id, const IpcManager *ipc_manager) {
    // Check if we have reached the maximum number of processes
    if (process_count >= MAX_PROCESSES)
        return -1;

    int pipe_fds[2] = {-1, -1};
    // check if ipc_manager is not NULL before creating a pipe
    if (ipc_manager != NULL && pipe(pipe_fds) == -1) {
        perror("pipe failed");
        return -1;
    }

    //Create Child Process
    pid_t pid = fork();

    // Check if fork failed
    if (pid < 0) {
        perror("fork failed");
        if (pipe_fds[0] != -1) {
            close(pipe_fds[0]); // Read
            close(pipe_fds[1]); // Write
        }
        return -1;
    }

    // child process
    if (pid == 0) {
        char id_text[20];
        char pipe_fd_text[20];
        snprintf(id_text, sizeof(id_text), "%d", id);

        // Execute the worker program
        if (ipc_manager == NULL) {
            execl("./bin/worker", "worker", id_text, NULL);
        } else {
            close(pipe_fds[0]); // Read
            snprintf(pipe_fd_text, sizeof(pipe_fd_text), "%d", pipe_fds[1]);
            execl("./bin/worker", "worker", id_text, ipc_manager->shared_memory_name, ipc_manager->semaphore_name, pipe_fd_text, NULL);
        }
        perror("exec failed");
        _exit(127);
    }

    // parent process,
    // close the write of the pipe if IPC is used
    if (ipc_manager != NULL) {
        close(pipe_fds[1]); // Write
    }

    processes[process_count].id = id;
    processes[process_count].pid = pid;
    processes[process_count].state = RUNNING;
    processes[process_count].program_counter = 0;
    processes[process_count].priority = 0;
    processes[process_count].burst_time = 0;
    processes[process_count].remaining_time = 0;
    processes[process_count].waiting_time = 0;
    processes[process_count].memory_size = 0;
    processes[process_count].exit_code = -1;
    processes[process_count].pipe_message[0] = '\0';
    process_pipes[process_count][0] = pipe_fds[0];
    process_pipes[process_count][1] = -1;

    process_count++;

    return pid;
}

int create_worker(int id) {
    return create_worker_internal(id, NULL);
}

int create_worker_with_ipc(int id, const IpcManager *ipc_manager) {
    if (ipc_manager == NULL) {
        return -1;
    }
    return create_worker_internal(id, ipc_manager);
}

// Wait for all child processes to finish and update their states
void wait_for_all_processes(void) {
    int completed = 0;

    // Wait for all child processes to finish
    while (completed < process_count) {
        int status;
        pid_t pid = waitpid(-1, &status, 0);

        // Check if waitpid failed
        if (pid < 0) {
            if (errno == EINTR)
                continue;
            perror("waitpid failed");
            break;
        }

        // Update the state of the corresponding process
        for (int i = 0; i < process_count; i++) {
            if (processes[i].pid == pid) {
                if (WIFEXITED(status)) {
                    processes[i].exit_code = WEXITSTATUS(status);
                    processes[i].state = TERMINATED;
                }
                else {
                    processes[i].state = TERMINATED;
                    processes[i].exit_code = -1;
                }

                if (process_pipes[i][0] != -1) {
                    ssize_t bytes_read = read(process_pipes[i][0], processes[i].pipe_message, sizeof(processes[i].pipe_message) - 1);
                    if (bytes_read > 0) {
                        processes[i].pipe_message[bytes_read] = '\0';
                    }
                    close(process_pipes[i][0]); // Read
                    process_pipes[i][0] = -1;
                }

                completed++;
                break;
            }
        }
    }
}

void display_processes(void) {
    printf("\n========== PROCESS TABLE ==========\n");
    printf("%-5s %-10s %-12s %-10s %-10s %-10s %-28s\n",
       "ID", "PID", "STATE", "PRIORITY", "BURST", "EXIT CODE", "PIPE MESSAGE");

    for (int i = 0; i < process_count; i++) {
        char *state;

        switch (processes[i].state) {
	    case NEW:
       		 state = "NEW";
       		 break;
    	    case RUNNING:
	        state = "RUNNING";
	        break;
	    case WAITING:
	        state = "WAITING";
	        break;
	    case READY:
	        state = "READY";
	        break;
	    case TERMINATED:
	        state = "TERMINATED";
	        break;
	    default:
	        state = "UNKNOWN";
	}
        printf("%-5d %-10d %-12s %-10d %-10d %-10d %-28s\n",
	        processes[i].id,
	        processes[i].pid,
	        state,
	        processes[i].priority,
	        processes[i].burst_time,
	        processes[i].exit_code,
            processes[i].pipe_message[0] == '\0' ? "-" : processes[i].pipe_message);
    }
    printf("===================================\n");
}
