#include "ipc.h"
#include <stdio.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <unistd.h>
void demo_semaphore(void) {
    int id = new_sem(), sid = new_shm(sizeof(int));
    int *resource = attach_shm(sid);
    *resource = 0;
    char detail[128];
    snprintf(detail,sizeof detail,"semid=%d; shmid=%d; initial semaphore value=1",id,sid);
    event("semaphore","CREATE_SEM",detail,"info");
    pid_t child;
    /* Fork before locking so the child does not inherit the parent's held state.
       The gate guarantees parent acquisition before child attempts semop. */
    int gate[2]; make_pipe(gate);
    child = spawn();
    if (child == 0) {
        close(gate[1]); char token;
        read_all(gate[0], &token, 1); close(gate[0]);
        event("semaphore","REQUEST","Child requests resource; semop(-1)","wait");
        sem_change(id,-1);
        event("semaphore","ACQUIRE","Child entered critical section","ok");
        require(*resource == 1,"parent update missing");
        *resource = 2;
        event("semaphore","UPDATE","Shared resource=2","ok");
        event("semaphore","RELEASE","Child leaving critical section","ok");
        sem_change(id,1);
        if (shmdt(resource)<0) fail("shmdt");
        _exit(0);
    }
    close(gate[0]);
    sem_change(id,-1);
    event("semaphore","ACQUIRE","Parent entered critical section; semaphore=0","info");
    *resource = 1;
    event("semaphore","UPDATE","Shared resource=1","info");
    write_all(gate[1],"x",1); close(gate[1]);
    /* GETNCNT verifies actual kernel blocking, not a simulated delay. */
    int blocked = 0;
    for (int i=0;i<200;i++) {
        int n = semctl(id,0,GETNCNT);
        if (n<0) fail("semctl GETNCNT");
        if (n>0) { blocked=n; break; }
        sleep_ms(10);
    }
    require(blocked==1,"child did not block on semaphore");
    event("semaphore","BLOCKED","Kernel GETNCNT=1: child is waiting","wait");
    sleep_ms(600); /* make the real waiting state visible during demonstration */
    event("semaphore","RELEASE","Parent leaving critical section; semop(+1) follows","info");
    sem_change(id,1);
    wait_ok(child);
    require(*resource==2,"protected resource incorrect");
    require(semctl(id,0,GETVAL)==1,"semaphore not restored");
    if (shmdt(resource)<0) fail("shmdt");
    remove_shm(sid); remove_sem(id);
    event("semaphore","PASS","Blocking verified; final resource=2; objects removed","ok");
}
