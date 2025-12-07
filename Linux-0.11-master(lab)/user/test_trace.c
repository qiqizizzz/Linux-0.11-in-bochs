#include <stdio.h>

#define __NR_trace_log 74

struct trace_entry {
    long pid;
    long type;
    long jiffies;
    long eip;
    long esp;
    long eax;
};

int main()
{
    struct trace_entry buf[10];
    int ret;
	int i;

    asm volatile (
        "int $0x80"
        : "=a"(ret)
        : "a"(__NR_trace_log),
          "b"((long)buf),
          "c"(10)
    );

    printf("sys_trace_log returned: %d\n", ret);

    
    for (i = 0; i < ret; i++) {
        printf("%d: pid=%ld type=%ld jiffies=%ld\n",
            i, buf[i].pid, buf[i].type, buf[i].jiffies);
    }

    return 0;
}
