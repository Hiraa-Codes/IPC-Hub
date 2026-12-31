#ifndef IPC_H
#define IPC_H
#define _POSIX_C_SOURCE 200809L
#include <stddef.h>
#include <sys/types.h>
#define TEXT_MAX 200
void fail(const char *what);
void require(int condition, const char *what);
void log_open(const char *path);
void event(const char *module, const char *action, const char *detail, const char *status);
void write_all(int fd, const void *data, size_t size);
void read_all(int fd, void *data, size_t size);
void make_pipe(int fd[2]);
pid_t spawn(void);
void wait_ok(pid_t pid);
void sleep_ms(long ms);
int new_shm(size_t size);
void *attach_shm(int id);
void remove_shm(int id);
int new_queue(void);
void remove_queue(int id);
int new_sem(void);
void sem_change(int id, short delta);
void remove_sem(int id);
void demo_process(void);
void demo_pipe(const char *message);
void demo_shared(int first, int second);
void demo_queue(int count, char **messages);
void demo_semaphore(void);
void demo_race(void);
#endif
