
#ifndef _LINUX_PRCTL_H
#define _LINUX_PRCTL_H
struct proc_info {
    unsigned long pid;
    unsigned long state;
};


struct rlimit {
    unsigned long rlim_cur;
    unsigned long rlim_max;
};

#endif
