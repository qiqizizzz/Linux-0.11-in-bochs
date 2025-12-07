#include <stdio.h>
#include <unistd.h>
#include <linux/trace.h>

// inline syscall 调用 trace_log，假设 syscall号在 sys_call_table 里是 99
static inline int trace_log(struct trace_event *buf, int count)
{
    int ret;
    asm volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(99),      // syscall号
          "b"(buf),
          "c"(count)
    );
    return ret;
}

int main()
{
    char *msg = "Hello Trace!\n";
    write(1, msg, 13);   // 触发 sys_write

    struct trace_event buf[128];
    int n = trace_log(buf, 128);

    printf("Read %d trace events:\n", n);
    for(int i=0;i<n;i++)
        printf("[%lu] PID=%d Type=%d EIP=0x%08x EAX=0x%08x\n",
            buf[i].jiffies, buf[i].pid, buf[i].type, buf[i].eip, buf[i].eax);

    return 0;
}
