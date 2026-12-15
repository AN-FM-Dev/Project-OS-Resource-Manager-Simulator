# OS Resource Manager & Simulator

A C-based Operating Systems project that demonstrates process management and selected OS concepts through Linux/POSIX system calls and educational simulation components.

## Project Overview

The project is organized into four main parts:

1. **Process Management** --- creating, tracking, and managing processes.
2. **IPC & Synchronization** --- inter-process communication and synchronization mechanisms.
3. **Resource Management** --- managing and simulating system resources.
4. **Integration & Testing** --- bringing the components together and testing the application.

The current implementation covers **Phase 1: Process Management** and
**Phase 2: IPC, Threads & Synchronization**. The GUI and simulated resource
files are kept separately as reference material for possible future phases and
are not part of the current terminal-based build.

## Current Implementation: Phase 1

Phase 1 implements a process manager that creates worker processes, executes a separate worker program, monitors their execution, and records their information and termination status.

The implementation uses:

- `fork()` to create child processes.
- `execl()` (from the `exec` family) to run the worker program in each child process.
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

The `ProcessInfo` structure represents the Process Control Block (PCB) concept used by operating systems to maintain process information.

The controller records each worker's information and updates its state after collecting its termination status.

A worker that exits with code `0` is recorded as `TERMINATED`. A worker that exits with a non-zero code, or does not exit normally, is recorded as `FAILED`.

## Reference Components

The `gui/` directory is retained as reference material for future work. It is
not compiled or launched by the current Phase 1 and Phase 2 terminal flow.

The files under `gui/c&h/` include the earlier simulated resource manager
implementation. These files are also retained for possible future discussion
and are not included in the current `Makefile` or controller execution.

## Phase 2: IPC, Threads & Synchronization

Phase 2 now implements the required IPC and synchronization mechanisms:

- `pipe()` sends a completion message from each worker to the controller.
- `pthread_create()` starts two concurrent threads inside each worker.
- `pthread_mutex_t` protects the shared progress counter updated by those
  threads.
- POSIX shared memory carries the shared completion state.
- A named POSIX semaphore protects updates to that shared state.
- `pthread_join()` waits for the worker threads before the worker reports
  completion.

This is real process-to-process communication using POSIX APIs. It is still
separate from the simulated resource manager and does not represent control of
the Linux kernel, a physical CPU scheduler, device drivers, or hardware
interrupts. IPC objects are unlinked during cleanup after the workers finish.

## Requirements

To build and run the project, you need:

- A Linux environment.
- GCC (or a compatible C compiler).
- GNU Make.

The project uses standard C and POSIX/Linux process APIs. No additional third-party libraries are required.

## Project Structure

```text
OS-Resource-Manager/
├── include/
│   └── process_manager.h
├── src/
│   ├── main.c
│   ├── process_manager.c
│   └── worker.c
├── bin/                  # Generated executables; not committed
├── Makefile
└── .gitignore
```

### File Responsibilities

  -----------------------------------------------------------------------
  File                                Responsibility
  ----------------------------------- -----------------------------------
  `src/main.c`                        Entry point and controller flow.
                                      Initializes the process manager,
                                      creates workers, waits for
                                      completion, and displays the
                                      process table.

  `src/process_manager.c`             Implements worker creation, process
                                      tracking, waiting, state management,
                                      and process information display.

  `include/process_manager.h`         Defines the process states,
                                      ProcessInfo structure, process
                                      limits, and process manager
                                      function declarations.

  `src/worker.c`                      Worker executable launched by child
                                      processes. Displays process
                                      information and runs the
                                      demonstration task.

  `src/ipc_manager.c`                  Creates, shares, synchronizes, displays,
                                      and cleans up the POSIX IPC state.

  `include/ipc_manager.h`              Defines the shared IPC state and
                                      IPC-manager function declarations.

  `Makefile`                          Builds the worker and controller
                                      executables.

  `.gitignore`                        Excludes generated files in `bin/`
                                      from Git.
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

The `run` script builds the C core and starts the terminal-only controller.
The controller initializes the POSIX IPC manager, creates three real worker
processes, waits for them, prints the process table, and prints the shared IPC
summary.

The order in which workers print their completion messages may vary. This is expected because the child processes execute concurrently.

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

The process IDs and the order of worker messages will differ between runs. A typical run looks like this:

```text
OS Resource Manager
Phase 1: Process Management

Creating Worker Processes...

[Worker 1] Started | PID: 3014 | Parent PID: 3013
[Worker 2] Started | PID: 3015 | Parent PID: 3013
[Worker 3] Started | PID: 3016 | Parent PID: 3013

[Worker 2] Task completed
[Worker 1] Task completed
[Worker 3] Task completed

========== PROCESS TABLE ==========
ID         PID        STATE           EXIT CODE
1          3014       TERMINATED      0
2          3015       TERMINATED      0
3          3016       TERMINATED      0
===================================
```

## Notes

- Run `./run` from the repository root for the terminal-only core flow.
- The `bin/` directory contains generated executables and is excluded from version control. Build the executables locally with `make`.
- The current implementation creates three workers in `src/main.c`.
- Worker completion reports use POSIX shared memory and a named semaphore.
- The `gui/` directory and its simulation files are retained as reference
  material and are not part of the current build.
- Process states and process information are maintained through the `ProcessInfo` structure.
- The project demonstrates real Linux process creation and execution using POSIX system calls.
