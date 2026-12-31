#include "ipc.h"
#include <string.h>
#include <unistd.h>
void demo_pipe(const char *message) {
    int fd[2];
    make_pipe(fd);
    event("pipe", "CREATE", "Unnamed pipe created with pipe()", "info");
    size_t length = strlen(message) + 1;
    pid_t child = spawn();
    if (child == 0) {
        close(fd[1]);
        char received[TEXT_MAX+1];
        read_all(fd[0], received, length);
        close(fd[0]);
        require(strcmp(message, received) == 0, "pipe payload mismatch");
        event("pipe", "RECEIVE", received, "ok");
        _exit(0);
    }
    close(fd[0]);
    event("pipe", "SEND", message, "info");
    write_all(fd[1], message, length);
    close(fd[1]);
    wait_ok(child);
    event("pipe", "PASS", "Exact message verified in child; pipe ends closed", "ok");
}
