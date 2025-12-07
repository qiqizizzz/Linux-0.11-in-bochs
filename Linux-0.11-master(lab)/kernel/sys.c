/*
 *  linux/kernel/sys.c
 *
 *  (C) 1991  Linus Torvalds
 */

#include <errno.h>

#include <linux/sched.h>
#include <linux/tty.h>
#include <linux/kernel.h>
#include <asm/segment.h>
#include <sys/times.h>
#include <sys/utsname.h>
#include <linux/trace.h>
#include <linux/prctl.h> 
#include <linux/string.h>

int sys_prctrace(int pid, struct proc_info *uinfo);
int sys_prlimit(int pid, struct rlimit *rl);



static struct trace_entry trace_buf[TRACE_BUF_SIZE];
static int trace_index = 0;
static int trace_valid = 0;

int sys_ftime()
{
	return -ENOSYS;
}

int sys_break()
{
	return -ENOSYS;
}

int sys_ptrace()
{
	return -ENOSYS;
}

int sys_stty()
{
	return -ENOSYS;
}

int sys_gtty()
{
	return -ENOSYS;
}

int sys_rename()
{
	return -ENOSYS;
}

int sys_prof()
{
	return -ENOSYS;
}

int sys_setregid(int rgid, int egid)
{
	if (rgid>0) {
		if ((current->gid == rgid) || 
		    suser())
			current->gid = rgid;
		else
			return(-EPERM);
	}
	if (egid>0) {
		if ((current->gid == egid) ||
		    (current->egid == egid) ||
		    (current->sgid == egid) ||
		    suser())
			current->egid = egid;
		else
			return(-EPERM);
	}
	return 0;
}

int sys_setgid(int gid)
{
	return(sys_setregid(gid, gid));
}

int sys_acct()
{
	return -ENOSYS;
}

int sys_phys()
{
	return -ENOSYS;
}

int sys_lock()
{
	return -ENOSYS;
}

int sys_mpx()
{
	return -ENOSYS;
}

int sys_ulimit()
{
	return -ENOSYS;
}

int sys_time(long * tloc)
{
	trace_record(0x80, 0, 0, 13);
	int i;

	i = CURRENT_TIME;
	if (tloc) {
		verify_area(tloc,4);
		put_fs_long(i,(unsigned long *)tloc);
	}
	return i;
}

/*
 * Unprivileged users may change the real user id to the effective uid
 * or vice versa.
 */
int sys_setreuid(int ruid, int euid)
{
	int old_ruid = current->uid;
	
	if (ruid>0) {
		if ((current->euid==ruid) ||
                    (old_ruid == ruid) ||
		    suser())
			current->uid = ruid;
		else
			return(-EPERM);
	}
	if (euid>0) {
		if ((old_ruid == euid) ||
                    (current->euid == euid) ||
		    suser())
			current->euid = euid;
		else {
			current->uid = old_ruid;
			return(-EPERM);
		}
	}
	return 0;
}

int sys_setuid(int uid)
{
	return(sys_setreuid(uid, uid));
}

int sys_stime(long * tptr)
{
	if (!suser())
		return -EPERM;
	startup_time = get_fs_long((unsigned long *)tptr) - jiffies/HZ;
	return 0;
}

int sys_times(struct tms * tbuf)
{
	if (tbuf) {
		verify_area(tbuf,sizeof *tbuf);
		put_fs_long(current->utime,(unsigned long *)&tbuf->tms_utime);
		put_fs_long(current->stime,(unsigned long *)&tbuf->tms_stime);
		put_fs_long(current->cutime,(unsigned long *)&tbuf->tms_cutime);
		put_fs_long(current->cstime,(unsigned long *)&tbuf->tms_cstime);
	}
	return jiffies;
}

int sys_brk(unsigned long end_data_seg)
{
	if (end_data_seg >= current->end_code &&
	    end_data_seg < current->start_stack - 16384)
		current->brk = end_data_seg;
	return current->brk;
}

/*
 * This needs some heave checking ...
 * I just haven't get the stomach for it. I also don't fully
 * understand sessions/pgrp etc. Let somebody who does explain it.
 */
int sys_setpgid(int pid, int pgid)
{
	int i;

	if (!pid)
		pid = current->pid;
	if (!pgid)
		pgid = current->pid;
	for (i=0 ; i<NR_TASKS ; i++)
		if (task[i] && task[i]->pid==pid) {
			if (task[i]->leader)
				return -EPERM;
			if (task[i]->session != current->session)
				return -EPERM;
			task[i]->pgrp = pgid;
			return 0;
		}
	return -ESRCH;
}

int sys_getpgrp(void)
{
	return current->pgrp;
}

int sys_setsid(void)
{
	if (current->leader && !suser())
		return -EPERM;
	current->leader = 1;
	current->session = current->pgrp = current->pid;
	current->tty = -1;
	return current->pgrp;
}

int sys_uname(struct utsname * name)
{
	static struct utsname thisname = {
		"linux .0","nodename","release ","version ","machine "
	};
	int i;

	if (!name) return -ERROR;
	verify_area(name,sizeof *name);
	for(i=0;i<sizeof *name;i++)
		put_fs_byte(((char *) &thisname)[i],i+(char *) name);
	return 0;
}

int sys_umask(int mask)
{
	int old = current->umask;

	current->umask = mask & 0777;
	return (old);
}

int sys_trace_log(struct trace_entry *user_buf, int count)
{
    int i;
	int n = trace_index < count ? trace_index : count;

    if (!user_buf || count <= 0)
        return -EINVAL;

    for (i = 0; i < count && i < n; i++) {
        put_fs_long(trace_buf[i].pid,    &user_buf[i].pid);
        put_fs_long(trace_buf[i].type,   &user_buf[i].type);
        put_fs_long(trace_buf[i].jiffies,&user_buf[i].jiffies);
        put_fs_long(trace_buf[i].eip,    &user_buf[i].eip);
        put_fs_long(trace_buf[i].esp,    &user_buf[i].esp);
        put_fs_long(trace_buf[i].eax,    &user_buf[i].eax);
    }

    return i;
}

void trace_record(int type, unsigned long eip, unsigned long esp, unsigned long eax)
{
    struct trace_entry *entry = &trace_buf[trace_index];

    entry->pid = current->pid;
    entry->type = type;
    entry->jiffies = jiffies;
    entry->eip = eip;
    entry->esp = esp;
    entry->eax = eax;

    trace_index = (trace_index + 1) % TRACE_BUF_SIZE;
}

int sys_trace_clear(void)
{
	if (!suser())
		return -EPERM;
		
	trace_index = 0;
	return 0;
}

int sys_register_array(unsigned long base, unsigned long size)
{
    if (current->array_count >= MAX_ARR)
        return -1;

    current->arrays[current->array_count].base = base;
    current->arrays[current->array_count].size = size;
    current->array_count++;
    return 0;
}

/* helper to find task by pid (simple) */
static struct task_struct * find_task_by_pid(int pid)
{
    int i;
    for (i = 0; i < NR_TASKS; ++i) {
        if (task[i] && task[i]->pid == pid)
            return task[i];
    }
    return NULL;
}

/* sys_prctrace / sys_prlimit 放在 sys.c 中 */

#include <linux/sched.h>
#include <linux/prctl.h>
#include <asm/segment.h>

/* 找 task_struct 的辅助函数，已经有了 find_task_by_pid() */

/* sys_prctrace(pid, struct proc_info *uinfo) */
int sys_prctrace(int pid, struct proc_info *uinfo)
{
    struct task_struct *t;

    if (pid <= 0)
        return -EINVAL;

    t = find_task_by_pid(pid);
    if (!t)
        return -ESRCH;

    /* 将 task_struct 里对应字段写入用户空间 proc_info */
    put_fs_long(t->pid,   &uinfo->pid);
    put_fs_long(t->state, &uinfo->state);

    return 0;
}

/* sys_prlimit(pid, struct rlimit *rl) */
int sys_prlimit(int pid, struct rlimit *rl)
{
    struct task_struct *t;
    unsigned long cur, max; 

    if (!rl)
        return -EINVAL;
    
    verify_area(rl, sizeof(*rl)); 
    
   
    cur = get_fs_long((unsigned long *) &rl->rlim_cur);
    max = get_fs_long((unsigned long *) &rl->rlim_max);


    if (pid == 0)
        t = current;
    else {
        t = find_task_by_pid(pid);
        if (!t) return -ESRCH;
    }

    /* 写入 CPU 限制 */
    t->rlimit_cpu_cur = cur; 
    t->rlimit_cpu_max = max;

    /* 写入地址空间限制 */
    t->rlimit_as_cur = cur;
    t->rlimit_as_max = max;

    return 0;
}

void syscall_hook(long *stack_frame) 
{
    // 获取栈帧中的数据 (对应 system_call.s 中 pushl 的顺序)
    // EAX 是系统调用号 (call_nr)
    long call_nr = stack_frame[0];  
    // EBX 是 arg1 (通常是第一个参数)
    long arg1 = stack_frame[1];     
    // ECX 是 arg2
    long arg2 = stack_frame[2];     
    // EDX 是 arg3
    long arg3 = stack_frame[3];     

    // 我们可以使用现有的 trace_record 函数进行粗略记录
    // 审计类型设置为 0x90 以区别于其他跟踪
    trace_record(0x90, call_nr, arg1, current->pid); 
    
    // --- 审计功能：过滤 sys_execve (11) 和 sys_open (5) ---

    // 调用号 5: sys_open
    if (call_nr == 5) {
        char filename[64];
        char *user_ptr = (char *)arg1;
        int i = 0;
        
        // 🚨 安全地从用户空间复制字符串 (文件名指针在 arg1)
        do {
            filename[i] = get_fs_byte(user_ptr + i);
            if (i >= 63) {
                filename[63] = 0;
                break;
            }
        } while (filename[i++] != 0);

        // 记录 sys_open 的完整文件名 (使用 trace_record 记录关键信息)
        // 注意：trace_record 的参数有限，这里只能记录指针
        trace_record(0x95, (unsigned long)arg1, (unsigned long)arg2, (unsigned long)arg3);

        // 敏感操作检查：检查是否打开 /etc/passwd
        if (strcmp(filename, "/etc/passwd") == 0) {
            // 记录敏感操作警告 (使用一个特殊的 type 0x9F)
            trace_record(0x9F, (unsigned long)current->pid, current->uid, 0); 
        }
    } 
    
    // 调用号 11: sys_execve
    else if (call_nr == 11) {
        // 记录 sys_execve (可执行文件路径指针在 arg1)
        trace_record(0x9B, (unsigned long)arg1, (unsigned long)arg2, (unsigned long)arg3);
    }
}



