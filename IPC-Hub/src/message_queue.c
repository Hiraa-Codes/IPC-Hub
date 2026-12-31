#include "ipc.h"
#include <stdio.h>
#include <string.h>
#include <sys/msg.h>
#include <unistd.h>
struct message { long type; char text[TEXT_MAX+1]; };
void demo_queue(int count, char **messages) {
    int id = new_queue();
    char detail[128];
    snprintf(detail, sizeof detail, "msqid=%d; mode 0600; message type 1", id);
    event("queue", "CREATE_QUEUE", detail, "info");
    for (int i=0;i<count;i++) {
        struct message m = {.type=1};
        strcpy(m.text, messages[i]);
        if (msgsnd(id, &m, strlen(m.text)+1, IPC_NOWAIT) < 0) fail("msgsnd");
        event("queue", "ENQUEUE", m.text, "info");
    }
    struct msqid_ds info;
    if (msgctl(id, IPC_STAT, &info) < 0) fail("msgctl IPC_STAT");
    require(info.msg_qnum == (unsigned long)count, "queue count mismatch");
    snprintf(detail, sizeof detail, "pending=%lu", (unsigned long)info.msg_qnum);
    event("queue", "PENDING", detail, "info");
    pid_t child = spawn();
    if (child == 0) {
        for (int i=0;i<count;i++) {
            struct message m = {0};
            ssize_t n = msgrcv(id, &m, sizeof m.text, 1, IPC_NOWAIT);
            if (n < 0) fail("msgrcv");
            require((size_t)n == strlen(messages[i])+1 && strcmp(m.text,messages[i])==0,
                    "queue FIFO payload mismatch");
            event("queue", "DEQUEUE", m.text, "ok");
        }
        _exit(0);
    }
    wait_ok(child);
    if (msgctl(id, IPC_STAT, &info) < 0) fail("msgctl IPC_STAT");
    require(info.msg_qnum == 0, "queue not empty");
    event("queue", "PENDING", "pending=0", "ok");
    remove_queue(id);
    event("queue", "PASS", "FIFO order verified; queue removed", "ok");
}
