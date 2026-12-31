# IPC Hub — Software Engineering Model and Process

Operating Systems Lab, Section A, Group OS-A-07

## 1. Selected software development model

**Incremental Development Model.** IPC Hub is a modular system that can be developed in functional increments: process creation and pipes, shared memory and message queues, synchronization, and monitoring. This is an appropriate way to describe its implementation because each increment provides an observable feature with an acceptance check before the features are integrated. There was no documented formal sprint schedule or dated milestone history; the model below organizes the actual implementation and verification into logical increments rather than claiming that a formal process log was maintained.

The approved scope is the C/Linux IPC engine and an optional thin, read-only viewer. The original proposal used C++ and Node.js; following the instructor's evaluation for OS-A-07, the implementation uses C and a static viewer instead. This keeps the focus on operating-system behavior.

## 2. Incremental development plan and outputs

| Increment | Implemented feature | Evidence / acceptance criterion |
|---|---|---|
| 1 — Foundation | C command interface, process creation and pipe communication | Distinct parent and child PIDs; exact message transferred; child reaped. |
| 2 — Data exchange | System V shared memory and message queue | Child reads both shared values; three queued messages are received in FIFO order. |
| 3 — Synchronization | Binary semaphore and race-condition comparison | Kernel reports one blocked process; counter is 1 without locking and 2 with locking. |
| 4 — Monitoring and integration | JSONL activity log, static dashboard and all-module command | Six demos pass; actual IPC events are visible in browser; automated checks pass. |

Each increment follows the same logical cycle: **requirements → design → implementation → testing → integration**. When an acceptance check fails, the relevant module is corrected and the test rerun before integration.

## 3. System architecture

The terminal or Makefile invokes the C IPC engine. The engine uses real Linux system calls and forks child processes. Results are recorded as structured events in `dashboard/activity.jsonl`. An optional localhost HTTP server serves the dashboard, which reads those events without creating processes or invoking commands.

| Layer | Responsibility |
|---|---|
| User interface | Terminal commands; read-only HTML/CSS/JavaScript monitoring. |
| Application / IPC engine | CLI validation, process management, module execution, logging. |
| Operating system | Pipes, System V shared segments, queues and semaphores. |
| Verification | Automated Python integration tests and captured results. |

## 4. Software engineering process

| Phase | IPC Hub activity and output |
|---|---|
| Requirements analysis | Review proposal and evaluated modifications; identify real IPC requirements and constraints. |
| System design | Define modular architecture, shared header, IPC resource lifecycle and log format. |
| Implementation | Implement separate C modules with checked system calls, input validation and resource cleanup. |
| Integration | Connect the six demonstrations through the CLI and expose log results through a read-only dashboard. |
| Verification | Compile with strict GCC warning flags; run demonstrations and integration tests, including invalid-input and cleanup checks. |
| Deployment | Run on Ubuntu 24.04; serve the optional dashboard on localhost:8000. |
| Documentation | Provide the README, final report, demonstration and viva guide, and captured verification output. |
| Maintenance / change control | Use Git branches and reviewed commits for actual subsequent improvements; rerun relevant tests. |

## 5. Requirements traceability and verified results

| Requirement | Implementation | Observed result |
|---|---|---|
| Process creation | `src/process.c` | Different parent/child PIDs and successful child reaping. |
| Pipe communication | `src/pipes.c` | Exact default message received by the child. |
| Shared memory | `src/shared_memory.c` | Child reads 100, then 200. |
| Message queue | `src/message_queue.c` | Three messages queued, three received in FIFO order, zero pending. |
| Semaphore | `src/semaphore.c` | Kernel GETNCNT = 1; child gains access after parent releases lock. |
| Race condition | `src/race_condition.c` | Expected 2; unlocked 1; locked 2. |
| Monitoring | `dashboard/` and activity log | Ubuntu browser screenshot shows all four IPC mechanisms passed and 6/6 demonstrations passed. |
| Test and cleanup | `tests/test_ipc.py` | 16/16 checks passed on the university Ubuntu PC; created IPC objects removed after successful runs. |

Verification evidence: the actual Ubuntu `make run` and `make test` output and browser screenshot supplied by the project team. The 16/16 result is 16 successful checks out of 16 executed, not a measure of complete code coverage or a predicted grade.

## 6. Configuration management and quality controls

The Windows working copy has an initial project commit (`2d853d8`, "Complete IPC Hub OS Lab Project") covering 20 files; GitHub authentication was unsuccessful in the last supplied terminal output. Successful remote upload and subsequent review history still need to be confirmed.

Recommended workflow for each genuine update: create a descriptive feature branch, implement or document the change, inspect the diff, commit with a meaningful message, push, then review and merge a pull request. Group members should record only their actual contributions. Retain source code and documentation in Git; generated executables and the current activity log are ignored by the existing .gitignore. Re-run `make test` after changes to the C engine and verify dashboard behavior after viewer changes.

Quality controls include input-size validation, child exit-status checks, actual kernel waiting-state verification and IPC object cleanup. Forced termination may leave System V resources, so the README describes inspecting and removing only the owned resources. The dashboard shows the latest logged run, not a system-wide list of live processes.

## 7. Conclusion and evidence references

The incremental model fits the modular architecture and permits each IPC mechanism to be demonstrated and verified independently. Final integration achieved six successful demonstrations, and the Ubuntu integration suite passed 16 of 16 checks. The remaining configuration-management evidence must come from genuine GitHub activity, not reconstructed history.

Evidence sources:

- IPC_Hub_Project_Proposal.docx, sections 3–12.
- OS_Lab_Project_Proposals_Evaluation_and_Group_Allocation.xlsx, Section A, OS-A-07, approved modifications.
- IPC Hub repository source: `src/`, `include/ipc.h`, `tests/test_ipc.py`, `README.md`, and `docs/verification.txt`.
- Team-supplied Ubuntu terminal outputs, browser screenshot, Windows Git commit and push output.
- Course project evaluation screenshot: Software Engineering model and process, 4 marks; GitHub implementation and version control, 5 marks.
