#include "ipc.h"
#include <stdio.h>
#include <sys/shm.h>
#include <unistd.h>

/* Force a legal bad interleaving:
   A reads 0, B reads 0, A writes 1, B writes 1.
   Pipes schedule the demonstration; neither worker locks its read/write pair. */
void demo_race(void) {
    int sid = new_shm(sizeof(int)), sem = new_sem();
    int *counter = attach_shm(sid);
    char detail[128];
    snprintf(detail,sizeof detail,"shmid=%d; semid=%d; two workers increment once each",sid,sem);
    event("race","CREATE",detail,"info");
    *counter = 0;
    int ready[2], gate[2][2];
    make_pipe(ready); make_pipe(gate[0]); make_pipe(gate[1]);
    pid_t workers[2];
    event("race","UNLOCKED_START","Expected final counter=2; no lock around read-modify-write","info");
    for (int i=0;i<2;i++) {
        workers[i] = spawn();
        if (workers[i]==0) {
            close(ready[0]);
            for (int j=0;j<2;j++) { close(gate[j][1]); if (j!=i) close(gate[j][0]); }
            int snapshot = *counter;
            snprintf(detail,sizeof detail,"Worker %c read %d",'A'+i,snapshot);
            event("race","READ_SNAPSHOT",detail,"info");
            write_all(ready[1],"r",1); close(ready[1]);
            char token; read_all(gate[i][0],&token,1); close(gate[i][0]);
            *counter = snapshot+1;
            snprintf(detail,sizeof detail,"Worker %c wrote %d",'A'+i,*counter);
            event("race","UNLOCKED_WRITE",detail,"info");
            if (shmdt(counter)<0) fail("shmdt");
            _exit(0);
        }
    }
    close(ready[1]); close(gate[0][0]); close(gate[1][0]);
    char tokens[2]; read_all(ready[0],tokens,2); close(ready[0]);
    for (int i=0;i<2;i++) {
        write_all(gate[i][1],"g",1); close(gate[i][1]); wait_ok(workers[i]);
    }
    require(*counter==1,"forced lost update did not occur");
    event("race","UNLOCKED_RESULT","expected=2 actual=1; lost update reproduced","warn");

    *counter=0;
    event("race","LOCKED_START","Same two increments protected by semaphore","info");
    for (int i=0;i<2;i++) {
        workers[i]=spawn();
        if (workers[i]==0) {
            sem_change(sem,-1);
            int snapshot=*counter;
            sleep_ms(30);
            *counter=snapshot+1;
            snprintf(detail,sizeof detail,"Worker %c changed %d to %d",'A'+i,snapshot,*counter);
            event("race","LOCKED_WRITE",detail,"ok");
            sem_change(sem,1);
            if (shmdt(counter)<0) fail("shmdt");
            _exit(0);
        }
    }
    for (int i=0;i<2;i++) wait_ok(workers[i]);
    require(*counter==2,"locked counter incorrect");
    event("race","LOCKED_RESULT","expected=2 actual=2; no lost update","ok");
    if (shmdt(counter)<0) fail("shmdt");
    remove_shm(sid); remove_sem(sem);
    event("race","PASS","Lost update reproduced and prevented; IPC objects removed","ok");
}
