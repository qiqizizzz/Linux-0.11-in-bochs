#ifndef _TRACE_H
#define _TRACE_H

#define TRACE_BUF_SIZE 512

// 事件类型
#define TRACE_SYSCALL 0
#define TRACE_INTERRUPT 1
#define TRACE_EXCEPTION 2

struct trace_entry {
    unsigned long pid;                  // 当前进程 PID
    unsigned long type;                 // 事件类型
    unsigned long jiffies;    // 触发时间
    unsigned long eip;
    unsigned long esp;
    unsigned long eax;
};

void trace_record(int type, unsigned long eip, unsigned long esp, unsigned long eax);

#endif
