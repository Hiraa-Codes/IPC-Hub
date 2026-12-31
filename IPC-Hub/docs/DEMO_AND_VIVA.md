# Demonstration and viva preparation
## Suggested live demonstration (roughly 5–8 minutes)
1. Open the project in VS Code (optional), and open two Ubuntu terminals.
2. In terminal 1 type `make`, then `make test`. Explain that tests create genuine child processes and check outcomes.
3. In terminal 2 run `make dashboard`. Open http://127.0.0.1:8000.
4. In terminal 1 run `make run`. Show the dashboard's six passed demos, four sent and four received messages in the default run, and the activity log.
5. Run `./bin/ipc_hub pipe "Hello from BNU"`: show different sender/receiver PIDs and exact data.
6. Run `./bin/ipc_hub shared 50 150`: show the child reading both values.
7. Run `./bin/ipc_hub queue "First" "Second" "Third"`: show pending=3 then pending=0, retrieval order unchanged.
8. Run `./bin/ipc_hub semaphore`: show GETNCNT=1, parent release, then child acquisition. The log retains the waiting event even after completion.
9. Run `./bin/ipc_hub race`: explain expected 2, without lock 1, with lock 2. Then run `make run` again to leave all mechanisms visible.

## Viva questions with short answers

| Question | Answer |
|---|---|
| What is IPC? | Inter-process communication: mechanisms for processes to exchange data and coordinate actions. |
| What is a process? | An executing program with its own execution context and usually its own virtual address space. |
| What problem does IPC Hub solve? | Students can see actual kernel IPC interactions, not only theoretical diagrams. |
| What does fork() do? | It creates a child process. It returns zero in the child and the child PID in the parent, or -1 on failure. |
| Why waitpid()? | It collects a child's exit status and reaps it to avoid leaving a zombie. |
| What is a pipe? | A kernel-buffered byte stream with read and write ends. This project uses an unnamed one-way pipe. |
| Why close unused pipe ends? | To avoid descriptor leaks and ensure the reader sees EOF when all writers close. |
| Is a pipe a message queue? | No. Pipes are byte streams; System V queues store discrete typed messages. |
| How is the pipe result verified? | The child reads the exact expected number of bytes and compares the received string with the expected payload. |
| Why shared memory? | It gives processes access to the same kernel-managed segment without copying each value through a separate channel. |
| What do shmget and shmat do? | shmget creates or obtains a segment ID; shmat maps it into a process's address space. |
| What do shmdt and shmctl do? | shmdt detaches a mapping; shmctl with IPC_RMID marks the segment for deletion. |
| Does shared memory synchronize access automatically? | No. In the shared-value demo, control pipes order access. In the race demo, the semaphore protects the read-modify-write. |
| What does msgget return? | A System V message queue identifier. |
| Why is the message type a long? | System V message structures begin with a positive long message type. |
| Why use type 1 for every message? | msgrcv selects type 1, so our messages of the same type are received in FIFO order. |
| How do you know messages really waited in a queue? | msgctl IPC_STAT reports msg_qnum before the child starts receiving; the default result is 3, later 0. |
| What is a semaphore? | A synchronization primitive that can control how many processes access a resource at a time. |
| Why initialize it to 1? | That makes it act as a binary lock for one critical section at a time. |
| What do semop(-1) and semop(+1) mean? | The first acquires/decrements; if its operation cannot proceed, it waits. The second releases/increments. |
| How do you prove a process actually blocked? | semctl GETNCNT returns the number waiting for an increase; the parent checks that it equals 1 before releasing. |
| What is a critical section? | Code that accesses shared state and must not overlap with another conflicting access. |
| What is a race condition? | Correctness depends on the relative order of operations by concurrent processes. |
| Why is actual unlocked result 1, not 2? | Both children read 0 before either writes; each later writes 1, overwriting the other's increment. |
| Why does locked result equal 2? | The lock covers the entire read-modify-write, so the second worker reads the first worker's update. |
| Is the race random? | No. Control pipes deliberately force one possible bad interleaving so it is repeatable. |
| Is the dashboard performing IPC? | No. The Linux C engine performs the operations. The static viewer reads JSONL logs over localhost. |
| Why not Node.js? | The teacher's evaluation required trimming the web stack and retaining C/Linux as the core. |
| Why use IPC_PRIVATE and 0600? | To create fresh IPC objects and restrict permission to the owner. |
| What is SEM_UNDO? | The kernel tracks adjustments for a process so certain semaphore changes can be undone when it exits. |
| How are IPC objects cleaned up? | shmctl/msgctl/semctl with IPC_RMID; tests also check object IDs against ipcs after the demo. |
| Are there any limitations? | Same machine, one demo at a time for the default log, and no live process administration or distributed messaging. |
| Where are test results? | Run make test; tests/test_ipc.py contains checks, and docs/verification.txt captures execution in the build environment. |

## Four-member walkthrough (suggested, not actual contribution claims)
- Hira: introduction, process creation and pipes.
- Mahum: shared memory and queue demonstration.
- Abdullah: semaphore and race condition.
- Sohaib: dashboard, automated test evidence, scope and limitations.

Everyone should understand all four mechanisms; the actual work division should
be confirmed by the team before submitting.
