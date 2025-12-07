#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

struct trace_entry {
	unsigned long pid;
	unsigned long type;
	unsigned long jiffies;
	unsigned long eip;
	unsigned long esp;
	unsigned long eax;
};

#define TRACE_FLOPPY_ENTER 0xCC
#define TRACE_FLOPPY_EXIT  0xDD
#define TRACE_TIMER_ENTER  0xAA
#define TRACE_TIMER_EXIT   0xBB

#define __NR_trace_log 74
#define __NR_trace_clear 78

static inline int sys_trace_log(struct trace_entry *user_buf, int count) {
	long __res;
	__asm__ volatile ("int $0x80"
		: "=a" (__res)
		: "0" (__NR_trace_log),"b" ((long)(user_buf)),"c" ((long)(count)));
	if (__res >= 0)
		return (int) __res;
	errno = -__res;
	return -1;
}

static inline void sys_trace_clear(void) {
	long __res;
	__asm__ volatile ("int $0x80"
		: "=a" (__res)
		: "0" (__NR_trace_clear));
}


void print_trace_log(struct trace_entry *buf, int count) {
	int i;
	printf("\n--- Trace Log Results (%d entries) ---\n", count);
	for (i = 0; i < count; i++) {
		const char *event;
		switch (buf[i].type) {
			case TRACE_FLOPPY_ENTER: event = "FLOPPY_ENTER (IRQ6)"; break;
			case TRACE_FLOPPY_EXIT:  event = "FLOPPY_EXIT (IRQ6)"; break;
			case TRACE_TIMER_ENTER:  event = "TIMER_ENTER (IRQ0)"; break;
			case TRACE_TIMER_EXIT:   event = "TIMER_EXIT (IRQ0)"; break;
			default:                 event = "OTHER"; break;
		}
		printf("[%d] PID:%ld, JIFFIES:%ld, TYPE:0x%X (%s) EIP:0x%lX\n",
				i, buf[i].pid, buf[i].jiffies, buf[i].type, event, buf[i].eip);
	}
}


int main() {
	int fd;
	char buffer[1024];
	int bytes_read;
	
	struct trace_entry log_buffer[64];
	int log_count;
	
    printf("Clearing previous trace logs...\n");
    sys_trace_clear();

	printf("--- IRQ Preemption Test Start ---\n");
	
	printf("1. Opening /dev/fd0...\n");
	fd = open("/dev/fd0", O_RDONLY);
	if (fd < 0) {
		perror("Error opening /dev/fd0. Make sure a floppy image is mounted!");
		printf("Test FAILED (Cannot trigger IRQ6)\n");
		return 1;
	}
	
	printf("2. Reading 1024 bytes from /dev/fd0 to trigger IRQ6...\n");
	bytes_read = read(fd, buffer, sizeof(buffer));
	
	if (bytes_read < 0) {
		perror("Error reading from /dev/fd0");
		printf("Test FAILED (IRQ6 might not have fired correctly)\n");
		close(fd);
		return 1;
	}
	
	printf("3. Floppy I/O completed (%d bytes read).\n", bytes_read);
	close(fd);
	
	log_count = sys_trace_log(log_buffer, 64);
	if (log_count < 0) {
		perror("Error calling sys_trace_log");
		return 1;
	}
	
	print_trace_log(log_buffer, log_count);

	printf("\n--- Analysis ---\n");
	
	if (log_count >= 4) {
		if (log_buffer[0].type == TRACE_FLOPPY_ENTER &&
			log_buffer[1].type == TRACE_TIMER_ENTER &&
			log_buffer[2].type == TRACE_TIMER_EXIT &&
			log_buffer[3].type == TRACE_FLOPPY_EXIT) {
			
			printf("✅ SUCCESS: Priority Preemption Confirmed!\n");
			printf("    Log sequence: IRQ6 (Enter) -> IRQ0 (Enter) -> IRQ0 (Exit) -> IRQ6 (Exit).\n");
		} else {
			printf("❌ FAILURE: Preemption NOT Confirmed.\n");
			printf("    Observed sequence does not match expected preemptive order.\n");
            printf("    Observed: 0x%X -> 0x%X -> 0x%X -> 0x%X\n",
                log_buffer[0].type, log_buffer[1].type, log_buffer[2].type, log_buffer[3].type);
		}
	} else {
		printf("⚠️ WARNING: Not enough trace entries (%d) to confirm preemption.\n", log_count);
	}
	
	return 0;
}