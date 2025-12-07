#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>

#define __NR_prctrace   76
#define __NR_prlimit    77

struct proc_info {
    unsigned long pid;
    unsigned long state;
};

struct rlimit {
    unsigned long rlim_cur;
    unsigned long rlim_max;
};

#define _syscall2(type,name,atype,a,btype,b) \
type name(atype a,btype b) \
{ \
    long __res; \
    __asm__ volatile ("int $0x80" \
        : "=a" (__res) \
        : "0" (__NR_##name),"b" ((long)(a)),"c" ((long)(b))); \
    if (__res >= 0) \
        return (type) __res; \
    return -1; \
}

_syscall2(int, prctrace, int, pid, struct proc_info*, info)
_syscall2(int, prlimit, int, pid, struct rlimit*, rl)

void main() {
    struct proc_info info;
    struct rlimit rl;
    int ret;

    printf("=== 测试 prctrace ===\n");
    printf("1. 获取自身进程信息:\n");
    ret = prctrace(getpid(), &info);
    if (ret == 0) {
        printf("  成功: pid=%lu, state=%lu\n", info.pid, info.state);
    } else {
        printf("  失败: ret=%d\n", ret);
    }

    printf("\n2. 获取 init 进程信息:\n");
    ret = prctrace(1, &info);
    if (ret == 0) {
        printf("  成功: pid=%lu, state=%lu\n", info.pid, info.state);
    } else {
        printf("  失败: ret=%d\n", ret);
    }

    printf("\n=== 测试 prlimit ===\n");
    printf("3. 设置 CPU 限制(10秒):\n");
    rl.rlim_cur = 10;
    rl.rlim_max = 20;
    ret = prlimit(getpid(), &rl);
    if (ret == 0) {
        printf("  成功: cur=%lu, max=%lu\n", rl.rlim_cur, rl.rlim_max);
    } else {
        printf("  失败: ret=%d\n", ret);
    }

    printf("\n4. 设置地址空间限制(100MB):\n");
    rl.rlim_cur = 100*1024*1024;
    rl.rlim_max = 200*1024*1024;
    ret = prlimit(getpid(), &rl);
    if (ret == 0) {
        printf("  成功: cur=%luMB, max=%luMB\n", rl.rlim_cur/(1024*1024), rl.rlim_max/(1024*1024));
    } else {
        printf("  失败: ret=%d\n", ret);
    }
}
