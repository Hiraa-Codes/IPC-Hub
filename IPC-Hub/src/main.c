#include "ipc.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *defaults[] = {"Hello","How are you?","Task completed"};
static void usage(FILE *f) {
    fprintf(f,"IPC Hub | Linux C demonstrations\n"
    "Usage: ./bin/ipc_hub [--log FILE] COMMAND [ARGUMENTS]\n"
    "  all                    Run all six demonstrations\n"
    "  process                fork / waitpid\n"
    "  pipe [MESSAGE]         Send a message from parent to child\n"
    "  shared [FIRST SECOND]  Write, read, update, read integers\n"
    "  queue [MSG ...]        Enqueue/dequeue 1-10 messages in FIFO order\n"
    "  semaphore              Show actual process waiting and resource access\n"
    "  race                   Compare unlocked and semaphore-locked increments\n"
    "  --help                 Show this help\n"
    "Default log: dashboard/activity.jsonl (replaced each run)\n"
    "Message length: 1-200 bytes. Run from project root.\n");
}
static int parse_int(const char *s,int *out) {
    char *end; errno=0;
    long v=strtol(s,&end,10);
    if (errno || end==s || *end || v<INT_MIN || v>INT_MAX) return 0;
    *out=(int)v; return 1;
}
static int valid_text(const char *s) { return *s && strlen(s)<=TEXT_MAX; }
int main(int argc,char **argv) {
    const char *log="dashboard/activity.jsonl";
    int i=1,first=100,second=200;
    if (i<argc && strcmp(argv[i],"--log")==0) {
        if (i+1>=argc || !*argv[i+1]) { usage(stderr); return 2; }
        log=argv[i+1]; i+=2;
    }
    if (i<argc && strcmp(argv[i],"--help")==0) { usage(stdout); return 0; }
    const char *cmd=i<argc?argv[i++]:"all";
    int n=argc-i;
    const char *message=n?argv[i]:"Hello, Process B!";
    char **messages=n?argv+i:defaults;
    int count=n?n:3;
    if (!strcmp(cmd,"pipe")) {
        if (n>1 || !valid_text(message)) goto invalid;
    } else if (!strcmp(cmd,"shared")) {
        if (n!=0 && (n!=2 || !parse_int(argv[i],&first) || !parse_int(argv[i+1],&second))) goto invalid;
    } else if (!strcmp(cmd,"queue")) {
        if (count>10) goto invalid;
        for(int j=0;j<count;j++) if (!valid_text(messages[j])) goto invalid;
    } else if (!strcmp(cmd,"all") || !strcmp(cmd,"process") || !strcmp(cmd,"semaphore") || !strcmp(cmd,"race")) {
        if (n) goto invalid;
    } else goto invalid;
    log_open(log);
    event("system","RUN_START",cmd,"info");
    if (!strcmp(cmd,"all") || !strcmp(cmd,"process")) demo_process();
    if (!strcmp(cmd,"all") || !strcmp(cmd,"pipe")) demo_pipe(message);
    if (!strcmp(cmd,"all") || !strcmp(cmd,"shared")) demo_shared(first,second);
    if (!strcmp(cmd,"all") || !strcmp(cmd,"queue")) demo_queue(count,messages);
    if (!strcmp(cmd,"all") || !strcmp(cmd,"semaphore")) demo_semaphore();
    if (!strcmp(cmd,"all") || !strcmp(cmd,"race")) demo_race();
    event("system","RUN_COMPLETE","All requested checks passed","ok");
    return 0;
invalid:
    fprintf(stderr,"Invalid command or arguments.\n");
    usage(stderr);
    return 2;
}
