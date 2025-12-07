#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>

#define BUF_SIZE 128
#define __NR_trace_log   74
#define __NR_trace_clear 78 

struct trace_entry {
    unsigned int type;
    unsigned int pid;
    unsigned int eip;
    unsigned int esp;
    unsigned int eax;
    unsigned long jiffies;
};

void trace_clear() {
    asm volatile (
        "int $0x80"
        : 
        : "a"(__NR_trace_clear)
    );
}

int main()
{
    struct trace_entry buf[BUF_SIZE];
    int count;
    int i;
    int ret;

    printf("==== Trace System Test Start (ASM) ====\n");

    trace_clear(); 

    printf("[+] Clearing trace buffer complete.\n");

    printf("[+] Executing command: ls\n");
    system("ls");
    
    printf("[+] Validating command exit status: %d\n", system("test -f /etc/passwd && echo 0 || echo 1"));

    printf("[+] Done. Fetching trace buffer ...\n");
    asm volatile (
        "int $0x80"
        : "=a"(ret)
        : "a"(__NR_trace_log),
          "b"((long)buf),
          "c"(BUF_SIZE)
    );
    count = ret;

    if (count < 0) {
        printf("trace_log failed with error code: %d\n", count);
        return 1;
    }

    printf("==== Dump Trace Log (%d entries) ====\n", count);
    printf("jiffies     PID   Type  EIP         ESP         EAX\n");
    printf("-------------------------------------------------------\n");

    for (i = 0; i < count; i++) {
        if (buf[i].type >= 0x90) { 
            printf("%-12lu  %-4u  0x%02x  0x%08x  0x%08x  0x%08x\n",
                buf[i].jiffies, buf[i].pid, buf[i].type,
                buf[i].eip, buf[i].esp, buf[i].eax);
        }
    }

    return 0;
}