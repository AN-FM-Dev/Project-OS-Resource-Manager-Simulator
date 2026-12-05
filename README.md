# OS Resource Manager & Simulator

A C-based Operating Systems project that demonstrates process management and selected OS concepts through Linux/POSIX system calls and educational simulation components.

## Project Overview

The project is organized into four main parts:

1. **Process Management** --- creating, tracking, and managing processes.
2. **IPC & Synchronization** --- inter-process communication and synchronization mechanisms.
3. **Resource Management** --- managing and simulating system resources.
4. **Integration & Testing** --- bringing the components together and testing the application.

The current implementation covers **Phase 1: Process Management** and
**Phase 2: IPC, Threads & Synchronization**. The simulated resource layer and
the local GUI are clearly marked as additions outside those core phases.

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

## Simulated Resource Management Foundation

The resource manager is an educational simulation. It tracks logical resource
units for logical process IDs and does not control the Linux kernel, the real
CPU scheduler, physical memory, device drivers, or hardware interrupts.

The current simulated resource types are:

- `CPU`: 4 units.
- `MEMORY`: 1024 units.
- `IO`: 2 units.

`request_simulated_resource()` succeeds only when enough simulated units are
available. `release_simulated_resource()` succeeds only when the logical
process owns enough units.
The allocation table and available units are displayed by the controller so
the behavior can later be connected to another interface without changing the
core rules.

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

  `src/simulation_manager.c`          Implements the simulated resource
                                      inventory, allocation, release, and
                                      display operations. It is separate from
                                      the real Linux process system calls.

  `include/simulation_manager.h`       Defines simulated resource types,
                                      simulation state, and simulation-manager
                                      function declarations.

  `src/ipc_manager.c`                  Creates, shares, synchronizes, displays,
                                      and cleans up the POSIX IPC state.

  `include/ipc_manager.h`              Defines the shared IPC state and
                                      IPC-manager function declarations.

  GUI integration accessors             Functions marked `// for GUI` expose
                                      snapshots of process, simulation, and
                                      IPC state. They provide data to a future
                                      GUI without putting GUI code in the core.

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

### 2. Run the combined GUI and core

```bash
./run
```

This is the combined launcher: it builds the C core, starts the local GUI,
and lets the GUI start processes through the same C process manager and IPC
core.

### Local GUI

The project also includes a dependency-free local web GUI. It uses the
existing C executable through a small standard-library bridge; no package
installation is required.

```bash
./run_gui
```

The command builds the project, starts the local GUI, and opens it in the
default browser. The GUI lets you choose 1 to 100 logical processes, load them
into the ready queue, run the next process, or run the whole queue. Its board
shows the process lifecycle, execution flow, pipe/shared-memory IPC flow,
simulated resource values, and event timeline together.

To run the original terminal-only flow, use:

```bash
./run_core
```

The controller initializes the simulated resource manager and the POSIX IPC
manager, demonstrates logical resource allocation and release, then creates
three real worker processes. Each worker reports completion through IPC. The
controller waits for them, prints the process table, and prints the shared IPC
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

- Run `./run` from the repository root for the combined GUI and core flow.
- The `bin/` directory contains generated executables and is excluded from version control. Build the executables locally with `make`.
- The current implementation creates three workers in `src/main.c`.
- Logical resource IDs in the simulation are separate from real Linux PIDs.
- Worker completion reports use POSIX shared memory and a named semaphore.
- Process states and process information are maintained through the `ProcessInfo` structure.
- The project demonstrates real Linux process creation and execution using POSIX system calls.
