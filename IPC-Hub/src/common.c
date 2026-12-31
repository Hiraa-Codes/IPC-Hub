#include "ipc.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Each demo runs serially in the original process. Track only objects we own. */
static int log_fd = -1, shm_id = -1, queue_id = -1, sem_id = -1;
static pid_t owner;
union semun { int val; struct semid_ds *buf; unsigned short *array; };

static void cleanup(void) {
    if (getpid() != owner) return;
    if (sem_id != -1) semctl(sem_id, 0, IPC_RMID);
    if (queue_id != -1) msgctl(queue_id, IPC_RMID, NULL);
    if (shm_id != -1) shmctl(shm_id, IPC_RMID, NULL);
    if (log_fd != -1) close(log_fd);
}
void fail(const char *what) {
    int saved = errno;
    fprintf(stderr, "%s: %s\n", what, strerror(saved));
    exit(EXIT_FAILURE);
}
void require(int condition, const char *what) {
    if (!condition) { errno = EINVAL; fail(what); }
}
void log_open(const char *path) {
    owner = getpid();
    require(atexit(cleanup) == 0, "register cleanup");
    log_fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0644);
    if (log_fd < 0) fail("open activity log");
    /* A broken pipe is reported as EPIPE instead of abruptly ending the parent. */
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) fail("signal");
}
/* Encode user text as JSON string data, never as markup or JSON syntax. */
static void escape(const char *s, char *out, size_t cap) {
    size_t k = 0;
    for (; *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if (k + 7 >= cap) { errno = EOVERFLOW; fail("log detail too long"); }
        if (c == '"' || c == '\\') { out[k++] = '\\'; out[k++] = (char)c; }
        else if (c < 32) { snprintf(out + k, cap-k, "\\u%04x", (unsigned)c); k += 6; }
        else out[k++] = (char)c;
    }
    out[k] = '\0';
}
void event(const char *module, const char *action, const char *detail, const char *status) {
    char escaped[1600], line[2048], clock[32], console[800];
    struct timespec ts;
    struct tm tm;
    if (clock_gettime(CLOCK_REALTIME, &ts) == -1) fail("clock_gettime");
    if (!gmtime_r(&ts.tv_sec, &tm)) fail("gmtime_r");
    strftime(clock, sizeof clock, "%Y-%m-%dT%H:%M:%S", &tm);
    escape(detail, escaped, sizeof escaped);
    int n = snprintf(line, sizeof line,
        "{\"time\":\"%s.%03ldZ\",\"pid\":%ld,\"module\":\"%s\",\"action\":\"%s\",\"status\":\"%s\",\"detail\":\"%s\"}\n",
        clock, ts.tv_nsec / 1000000, (long)getpid(), module, action, status, escaped);
    require(n > 0 && (size_t)n < sizeof line, "format log");
    /* One append write per record prevents interleaving between processes. */
    ssize_t written;
    do { written = write(log_fd, line, (size_t)n); } while (written < 0 && errno == EINTR);
    if (written != n) { if (written >= 0) errno = EIO; fail("write log"); }
    n = snprintf(console, sizeof console, "[%-9s] PID %-7ld %-18s %s\n",
                 module, (long)getpid(), action, detail);
    if (n > 0 && (size_t)n < sizeof console) write_all(STDOUT_FILENO, console, (size_t)n);
}
void write_all(int fd, const void *data, size_t size) {
    const char *p = data;
    while (size) {
        ssize_t n = write(fd, p, size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { if (!n) errno = EIO; fail("write"); }
        p += n; size -= (size_t)n;
    }
}
void read_all(int fd, void *data, size_t size) {
    char *p = data;
    while (size) {
        ssize_t n = read(fd, p, size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { if (!n) errno = EPIPE; fail("read (unexpected EOF)"); }
        p += n; size -= (size_t)n;
    }
}
void make_pipe(int fd[2]) { if (pipe(fd) < 0) fail("pipe"); }
pid_t spawn(void) {
    pid_t p = fork();
    if (p < 0) fail("fork");
    return p;
}
void wait_ok(pid_t pid) {
    int status;
    pid_t result;
    do { result = waitpid(pid, &status, 0); } while (result < 0 && errno == EINTR);
    if (result < 0) fail("waitpid");
    require(WIFEXITED(status) && WEXITSTATUS(status) == 0, "child failed");
}
void sleep_ms(long ms) {
    struct timespec delay = {ms / 1000, (ms % 1000)*1000000};
    while (nanosleep(&delay, &delay) == -1) if (errno != EINTR) fail("nanosleep");
}
int new_shm(size_t size) {
    require(shm_id == -1, "only one shared segment per demo");
    shm_id = shmget(IPC_PRIVATE, size, IPC_CREAT | 0600);
    if (shm_id < 0) fail("shmget");
    return shm_id;
}
void *attach_shm(int id) {
    void *ptr = shmat(id, NULL, 0);
    if (ptr == (void *)-1) fail("shmat");
    return ptr;
}
void remove_shm(int id) {
    if (shmctl(id, IPC_RMID, NULL) < 0) fail("shmctl IPC_RMID");
    shm_id = -1;
}
int new_queue(void) {
    require(queue_id == -1, "only one queue per demo");
    queue_id = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    if (queue_id < 0) fail("msgget");
    return queue_id;
}
void remove_queue(int id) {
    if (msgctl(id, IPC_RMID, NULL) < 0) fail("msgctl IPC_RMID");
    queue_id = -1;
}
int new_sem(void) {
    require(sem_id == -1, "only one semaphore set per demo");
    sem_id = semget(IPC_PRIVATE, 1, IPC_CREAT | 0600);
    if (sem_id < 0) fail("semget");
    union semun arg = {.val = 1};
    if (semctl(sem_id, 0, SETVAL, arg) < 0) fail("semctl SETVAL");
    return sem_id;
}
void sem_change(int id, short delta) {
    struct sembuf op = {0, delta, SEM_UNDO};
    while (semop(id, &op, 1) < 0) if (errno != EINTR) fail("semop");
}
void remove_sem(int id) {
    if (semctl(id, 0, IPC_RMID) < 0) fail("semctl IPC_RMID");
    sem_id = -1;
}
