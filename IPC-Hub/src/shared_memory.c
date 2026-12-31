#include "ipc.h"
#include <stdio.h>
#include <sys/shm.h>
#include <unistd.h>
void demo_shared(int first, int second) {
    int id = new_shm(sizeof(int)), ready[2], ack[2];
    int *value = attach_shm(id);
    make_pipe(ready); make_pipe(ack);
    char detail[100], token = 'x';
    snprintf(detail, sizeof detail, "shmid=%d; %zu bytes", id, sizeof(int));
    event("shared", "CREATE_SHM", detail, "info");
    pid_t child = spawn();
    if (child == 0) {
        close(ready[1]); close(ack[0]);
        /* Detach inherited mapping, then explicitly attach to the same segment. */
        if (shmdt(value) < 0) fail("shmdt");
        value = attach_shm(id);
        for (int i=0; i<2; i++) {
            read_all(ready[0], &token, 1);
            int expected = i ? second : first;
            require(*value == expected, "shared memory value mismatch");
            snprintf(detail, sizeof detail, "value=%d", *value);
            event("shared", "READ", detail, "ok");
            write_all(ack[1], &token, 1);
        }
        close(ready[0]); close(ack[1]);
        if (shmdt(value) < 0) fail("shmdt");
        _exit(0);
    }
    close(ready[0]); close(ack[1]);
    for (int i=0; i<2; i++) {
        *value = i ? second : first;
        snprintf(detail, sizeof detail, "value=%d", *value);
        event("shared", i ? "UPDATE" : "WRITE", detail, "info");
        write_all(ready[1], &token, 1);
        read_all(ack[0], &token, 1);
    }
    close(ready[1]); close(ack[0]);
    wait_ok(child);
    if (shmdt(value) < 0) fail("shmdt");
    remove_shm(id);
    event("shared", "PASS", "Both values verified; shared segment removed", "ok");
}
