#include <stdio.h>
#define TRACE_LOG_SYSCALL 74

struct trace_event {
    unsigned int type;
    unsigned int pid;
    unsigned int eip;
    unsigned int eax;
    unsigned long jiffies;
};

int sys_trace_log(struct trace_event *buf, int count) {
    int res;
    asm volatile(
        "int $0x80"
        : "=a" (res)
        : "0" (TRACE_LOG_SYSCALL), "b" ((long)(buf)), "c" (count)
    );
    return res;
}

char* type_name(int type) {
    if (type == 0) return "IRQ";
    if (type == 1) return "EXCEPT";
    if (type == 2) return "SYSCALL";
    return "UNKNOWN";
}

char* syscall_name(int nr) {
    if (nr == 1) return "exit";
    if (nr == 2) return "fork";
    if (nr == 3) return "read";
    if (nr == 4) return "write";
    if (nr == 5) return "open";
    if (nr == 6) return "close";
    if (nr == 7) return "waitpid";
    if (nr == 8) return "creat";
    if (nr == 9) return "link";
    if (nr == 10) return "unlink";
    if (nr == 11) return "execve";
    if (nr == 12) return "chdir";
    if (nr == 13) return "time";
    if (nr == 14) return "mknod";
    if (nr == 15) return "chmod";
    if (nr == 16) return "chown";
    if (nr == 17) return "break";
    if (nr == 18) return "stat";
    if (nr == 19) return "lseek";
    if (nr == 20) return "getpid";
    if (nr == 21) return "mount";
    if (nr == 22) return "umount";
    if (nr == 23) return "setuid";
    if (nr == 24) return "getuid";
    if (nr == 25) return "stime";
    if (nr == 26) return "ptrace";
    if (nr == 27) return "alarm";
    if (nr == 28) return "fstat";
    if (nr == 29) return "pause";
    if (nr == 30) return "utime";
    return "other";
}

int main() {
    struct trace_event events[256];
    int i, n;
    
    n = sys_trace_log(events, 256);
    
    if (n <= 0) {
        printf("No trace events\n");
        return 0;
    }
    
    printf("Trace Log (%d events):\n", n);
    for (i = 0; i < n; i++) {
        if (events[i].type == 2) {
            printf("[%lu] pid=%d %s %s\n",
                   events[i].jiffies,
                   events[i].pid,
                   type_name(events[i].type),
                   syscall_name(events[i].eax));
        } else {
            printf("[%lu] pid=%d %s eax=0x%x\n",
                   events[i].jiffies,
                   events[i].pid,
                   type_name(events[i].type),
                   events[i].eax);
        }
    }
    
    return 0;
}