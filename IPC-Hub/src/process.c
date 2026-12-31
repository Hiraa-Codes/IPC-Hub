#include "ipc.h"
#include <stdio.h>
#include <unistd.h>
void demo_process(void) {
    char detail[160];
    snprintf(detail, sizeof detail, "Parent PID=%ld; starting child", (long)getpid());
    event("process", "START", detail, "info");
    pid_t child = spawn();
    if (child == 0) {
        snprintf(detail, sizeof detail, "Child PID=%ld; parent PID=%ld", (long)getpid(), (long)getppid());
        event("process", "CHILD_RUNNING", detail, "info");
        event("process", "CHILD_EXIT", "Child exits with status 0", "ok");
        _exit(0);
    }
    wait_ok(child);
    snprintf(detail, sizeof detail, "Child PID=%ld reaped with waitpid; exit status 0", (long)child);
    event("process", "PASS", detail, "ok");
}
