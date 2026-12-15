# OS Resource Manager & Simulator

A C-based Operating Systems project that demonstrates process management, inter-process communication, threads, and synchronization using Linux/POSIX system calls.

## Project Overview

The current implementation focuses on the first two project phases:

1. **Process Management** --- creating, executing, tracking, and managing worker processes.
2. **IPC & Synchronization** --- inter-process communication, concurrent threads, mutexes, semaphores, and shared memory.

The current version is a terminal-based implementation. CPU scheduling, memory management, file storage, and graphical interface features are outside the current Phase 1 and Phase 2 scope.

## Current Implementation: Phase 1

Phase 1 implements a process manager that creates worker processes, executes a separate worker program, monitors their execution, and records their information and termination status.

The implementation uses:

- `fork()` to create child processes.
- `execl()` from the `exec` family to run the worker program in each child process.
- `waitpid()` to wait for child processes and collect their termination status.
- `getpid()` and `getppid()` to display process and parent process IDs.

### Process States

The process manager defines the following states:

- `NEW`: The process has been created.
- `RUNNING`: The process is currently executing.
- `WAITING`: The process is waiting for an event to occur.
- `READY`: The process is waiting to be assigned to the CPU.
- `TERMINATED`: The process has completed its execution.

### Process Information (PCB)

Each process is represented by a `ProcessInfo` structure that maintains its essential information.

The structure includes:

- Process ID (`id`).
- Operating system process ID (`pid`).
- Current process state (`state`).
- Program counter (`program_counter`).
- Process priority (`priority`).
- CPU burst time (`burst_time`).
- Remaining execution time (`remaining_time`).
- Waiting time (`waiting_time`).
- Required memory size (`memory_size`).
- Process exit code (`exit_code`).
- Completion message received through the pipe (`pipe_message`).

The `ProcessInfo` structure represents the Process Control Block (PCB) concept used by operating systems to maintain process information.

The controller records each worker's information and updates its state after collecting its termination status.

## Phase 2: IPC, Threads & Synchronization

Phase 2 implements the required inter-process communication and synchronization mechanisms:

- `pipe()` sends a completion message from each worker to the controller.
- `pthread_create()` starts two concurrent threads inside each worker.
- `pthread_mutex_t` protects the shared progress counter updated by the worker threads.
- POSIX shared memory carries the shared completion state between processes.
- A named POSIX semaphore protects updates to the shared completion state.
- `pthread_join()` waits for the worker threads before the worker reports completion.
- `shm_unlink()` and `sem_unlink()` remove the IPC objects during cleanup.

The worker execution flow is:

```text
Worker Process
    |
    |-- Create Thread 1
    |-- Create Thread 2
    |
    |-- Protect shared progress using pthread_mutex_t
    |-- Wait for both threads using pthread_join()
    |
    |-- Send completion message through pipe
    |-- Report completion through shared memory and semaphore
```

This is real process-to-process communication using POSIX APIs. The project does not control the Linux kernel scheduler, physical memory, device drivers, or hardware interrupts.

## Requirements

To build and run the project, you need:

- A Linux environment.
- GCC or a compatible C compiler.
- GNU Make.
- POSIX threads and semaphore support.

The project uses standard C and POSIX/Linux process APIs. No additional third-party libraries are required.

## Project Structure

```text
OS-Resource-Manager/
├── include/
│   ├── ipc_manager.h
│   └── process_manager.h
├── src/
│   ├── ipc_manager.c
│   ├── main.c
│   ├── process_manager.c
│   └── worker.c
├── bin/                  # Generated executables; not committed
├── Makefile
├── run
└── README.md
```

### File Responsibilities

  -----------------------------------------------------------------------
  File                                Responsibility
  ----------------------------------- -----------------------------------
  `src/main.c`                        Entry point and controller flow.
                                      Initializes the process manager and
                                      IPC manager, creates workers, waits
                                      for completion, and displays the
                                      final process and IPC information.

  `src/process_manager.c`             Implements worker creation, process
                                      tracking, pipe creation, waiting,
                                      process state management, and process
                                      information display.

  `include/process_manager.h`         Defines process states, the
                                      `ProcessInfo` structure, process
                                      limits, and process manager
                                      function declarations.

  `src/worker.c`                      Worker executable launched by child
                                      processes. Creates two concurrent
                                      threads, protects shared progress
                                      using a mutex, and reports completion
                                      through IPC.

  `src/ipc_manager.c`                 Creates, maps, synchronizes, displays,
                                      and cleans up POSIX shared memory and
                                      named semaphore resources.

  `include/ipc_manager.h`             Defines the shared IPC state,
                                      IPC manager structure, and IPC manager
                                      function declarations.

  `Makefile`                          Builds the worker and controller
                                      executables using POSIX thread support.

  `run`                               Terminal launcher that builds and runs
                                      the main controller.

  `README.md`                         Documents the current project scope,
                                      structure, implementation, and
                                      execution instructions.
  -----------------------------------------------------------------------

## Build and Run

Run the following commands from the project root directory.

### 1. Build

```bash
make
```

This creates:

- `bin/worker` --- the worker executable.
- `bin/os_manager` --- the main OS Resource Manager executable.

### 2. Run the Terminal Program

```bash
./run
```

The `run` script builds the project and starts the terminal-based controller.

The controller:

1. Initializes the process manager.
2. Initializes the IPC manager.
3. Creates three worker processes.
4. Starts two threads inside every worker.
5. Uses a mutex to protect shared thread progress.
6. Receives worker completion messages through pipes.
7. Receives the shared completion summary through shared memory and a named semaphore.
8. Waits for all workers using `waitpid()`.
9. Displays the process table and IPC state.
10. Cleans up all IPC objects.

The order in which workers and threads print their messages may vary because they execute concurrently.

### 3. Clean Build Files

To remove the generated executables:

```bash
make clean
```

To rebuild after cleaning:

```bash
make
```

## Example Output

The process IDs and the order of worker and thread messages will differ between runs. A typical run looks like this:

```text
OS Resource Manager
Phase 1 + Phase 2: Process Management, IPC & Synchronization

Creating Worker Processes...

[Worker 1] Started | PID: 3014 | Parent PID: 3013
[Worker 2] Started | PID: 3015 | Parent PID: 3013
[Worker 3] Started | PID: 3016 | Parent PID: 3013

[Worker 1] Thread 1 started
[Worker 1] Thread 2 started
[Worker 2] Thread 1 started
[Worker 2] Thread 2 started
[Worker 3] Thread 1 started
[Worker 3] Thread 2 started

[Worker 1] Thread 1 updated shared progress: 1/2
[Worker 1] Thread 2 updated shared progress: 2/2
[Worker 1] Task completed

========== PROCESS TABLE ==========
ID    PID        STATE        PRIORITY   BURST      EXIT CODE  PIPE MESSAGE
1     3014       TERMINATED   0          0          0          worker completion sent through pipe
2     3015       TERMINATED   0          0          0          worker completion sent through pipe
3     3016       TERMINATED   0          0          0          worker completion sent through pipe
===================================

========== IPC STATE ==========
Completed tasks: 3
Last worker:     3
Last message:    Worker 3 reported completion
================================
```

## Current Project Scope

The current implementation includes:

- Process creation using `fork()`.
- Worker execution using `execl()`.
- Process monitoring using `waitpid()`.
- Inter-process communication using pipes.
- Concurrent worker threads using Pthreads.
- Thread synchronization using `pthread_mutex_t`.
- Shared process state using POSIX shared memory.
- Process synchronization using a named POSIX semaphore.
- Terminal-based execution and output.

The following features are planned for later phases and are not included in the current implementation:

- CPU scheduling algorithms such as FCFS, SJF, and Round Robin.
- Dynamic memory allocation and page replacement.
- File handling and persistent storage.
- Graphical user interface.
- Advanced resource and I/O simulation.

## Notes

- Run `./run` from the repository root for the terminal-only flow.
- The `bin/` directory contains generated executables and is excluded from version control.
- The current implementation creates three worker processes in `src/main.c`.
- Each worker creates two concurrent threads.
- Logical worker IDs are separate from real Linux PIDs.
- Worker completion is reported using both pipes and shared memory.
- A named semaphore protects updates to the shared completion state.
- Process states and process information are maintained through the `ProcessInfo` structure.
- The project demonstrates real Linux process creation and execution using POSIX system calls.
