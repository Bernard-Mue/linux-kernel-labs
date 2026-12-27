#define _GNU_SOURCE
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <asm/unistd.h>

int main(void)
{
    long pid, ppid, ret;

    /* 1. Raw syscall invocation via libc syscall() wrapper:
     *    puts syscall nr in rax/eax, args in registers, traps into kernel.
     */
    pid  = syscall(__NR_getpid);
    ppid = syscall(__NR_getppid);
    printf("[raw syscall] getpid=%ld getppid=%ld\n", pid, ppid);

    /* 2. Negative kernel error return -> libc wrapper returns -1 and sets errno */
    errno = 0;
    ret = syscall(__NR_close, -1);
    printf("[error demo] close(-1) returned %ld, errno=%d (%s)\n",
           ret, errno, strerror(errno));

    /* 3. ENOSYS demo: syscall number beyond NR_syscalls */
    errno = 0;
    ret = syscall(9999);
    printf("[ENOSYS demo] syscall(9999) returned %ld, errno=%d (%s)\n",
           ret, errno, strerror(errno));

    return 0;
}