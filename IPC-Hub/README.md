# IPC Hub — Inter-Process Communication System

**Operating Systems Lab | Group OS-A-07 | Section A**

A Linux C project demonstrating real process communication and synchronization.
The instructor's evaluated scope (row OS-A-07 in the supplied evaluation workbook)
takes precedence over the original proposal: C/Linux core, no Node.js backend,
and a thin read-only web viewer.

## Quick start (Ubuntu 24.04)

1. Extract the ZIP, open the extracted IPC-Hub folder, and open Terminal there.
   If the ZIP is in Downloads, for example:

   ```bash
   cd ~/Downloads
   unzip IPC-Hub.zip
   cd IPC-Hub
   ```

2. Verify the tools. You already have GCC and Make; Python 3 is needed only for
   automated tests and the optional dashboard.

   ```bash
   gcc --version
   make --version
   python3 --version
   ```

   If a required package is missing on Ubuntu:

   ```bash
   sudo apt install build-essential python3 unzip
   ```

3. Compile and run:

   ```bash
   make
   make run
   make test
   ```

   Expect six module PASS events and RUN_COMPLETE from the demo. The test suite
   prints 16/16 checks passed when every check succeeds. Actual PIDs and IPC IDs vary.

4. In a second terminal, from the same project folder:

   ```bash
   make dashboard
   ```

   Open **http://127.0.0.1:8000** in Firefox or Chrome.
   Run the C demonstrations from the first terminal while the dashboard is open.
   The viewer refreshes every second. Stop the HTTP server with Ctrl+C.

   If port 8000 is occupied:

   ```bash
   python3 -m http.server 8080 --bind 127.0.0.1 --directory dashboard
   ```

   Then use http://127.0.0.1:8080. The viewer never invokes IPC operations.

## Run one mechanism at a time

| Command | Demonstration |
|---|---|
| `./bin/ipc_hub process` | Parent/child PIDs, child exit and reaping |
| `./bin/ipc_hub pipe "Hello from the sender"` | Exact message transfer |
| `./bin/ipc_hub shared 100 200` | Write and update a shared integer |
| `./bin/ipc_hub queue "First" "Second" "Third"` | Queue size and FIFO retrieval |
| `./bin/ipc_hub semaphore` | Kernel-confirmed blocking and resource release |
| `./bin/ipc_hub race` | Lost update 1 vs synchronized result 2 |
| `./bin/ipc_hub all` | All mechanisms |
| `./bin/ipc_hub --help` | CLI instructions |

Commands are typed from the project root. Messages may contain 1–200 bytes,
and the queue accepts up to 10 messages per run. Shared memory accepts two signed
32-bit integer values on the target platform. The default log is replaced at each
run; `all` collects all modules in one log. To retain an independent run:

```bash
./bin/ipc_hub --log /tmp/ipc-demo.jsonl pipe "A preserved example"
```

Only the default dashboard activity log is shown in the viewer. Run one
demonstration at a time when using the default log.

## Architecture

```text
Terminal / Makefile
       |
       v
C IPC engine (parent + forked children)
       |
       +---- Linux kernel: pipes / System V shared memory /
       |                   message queues / semaphores
       |
       +---- dashboard/activity.jsonl (observed events)
                     |
             localhost static HTTP server
                     |
                 Browser (read-only)
```

No Node.js, database, internet access, external packages, or root permission
is needed to run the project. The HTTP server is optional and binds to localhost.

## Code map

| File | Responsibility |
|---|---|
| src/main.c | CLI validation and routing |
| src/common.c | Logs, checked I/O, child management and IPC object creation/cleanup |
| src/process.c | fork and waitpid |
| src/pipes.c | pipe, write, read, close |
| src/shared_memory.c | shmget, shmat, shmdt, shmctl |
| src/message_queue.c | msgget, msgsnd, msgrcv, msgctl |
| src/semaphore.c | semget, semop, semctl; GETNCNT verifies a real waiter |
| src/race_condition.c | Deterministic lost update vs locked critical section |
| include/ipc.h | Shared declarations |
| dashboard/ | HTML/CSS/JS read-only viewer |
| tests/test_ipc.py | Real-process integration tests, no mocks |
| docs/ | Report, demonstration guide, viva and recorded verification |

## What is actually measured?

Two workers each increment the same counter once, starting at zero.
Expected final count: 0 + 1 + 1 = 2.

* Without a mutex, both workers read 0 before either writes. Their saved
  snapshots each become 1, so the final result is 1.
* With a semaphore initialized to 1, each worker holds the lock across the
  complete read-modify-write step. The final count is 2.

The unlocked interleaving is deliberately coordinated using pipes, so the
lost update is repeatable. It is an illustration of a possible race, not a
random stress benchmark. The demo does not rely on timing alone to prove blocking:
`semctl(GETNCNT)` observes one process actually waiting in the kernel.

## Safety and limitations

* Shared segments, queues and semaphores are created with IPC_PRIVATE and 0600
  permissions; successful executions remove them using IPC_RMID.
* Normal exit and handled parent errors attempt cleanup; SIGKILL, forced shutdown
  or interruption may leave System V objects. Inspect `ipcs -m`, `ipcs -q`,
  `ipcs -s` and remove only an object you know belongs to this run:
  `ipcrm -m SHMID`, `ipcrm -q MSQID`, `ipcrm -s SEMID`.
* The displayed PIDs are observed in the log, not a count of currently live
  processes. The viewer shows only the latest run; it is not an OS task manager.
* C core tested on Debian 13 x86-64 with GCC 14.2.0; final Ubuntu 24.04
  verification is performed by running the commands above on the university PC.
  The dashboard was designed for modern browsers; see verification notes.

## Requirements evidence

- Supplied `IPC_Hub_Project_Proposal.docx`, sections 1–12.
- Supplied `OS_Lab_Project_Proposals_Evaluation_and_Group_Allocation.xlsx`,
  Section A, group OS-A-07 (approved with modifications).
- Source code, test suite and captured verification output in this project.
- Linux manual pages (installed or online): `man 2 fork`, `man 2 waitpid`,
  `man 2 pipe`, `man 2 shmget`, `man 2 shmat`, `man 2 shmctl`,
  `man 2 msgget`, `man 2 msgsnd`, `man 2 msgrcv`, `man 2 msgctl`,
  `man 2 semget`, `man 2 semop`, `man 2 semctl`, `man 1 ipcs`.
