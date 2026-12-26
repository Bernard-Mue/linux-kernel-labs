#define _GNU_SOURCE
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>

#define STACK_SIZE (1 << 20)  /* 1 MB stack for child */
static int shared_var = 100;

static int child_fn(void *arg)
{
    (void)arg;
    printf("[child]  pid=%d ppid=%d shared_var=%d &shared_var=%p\n",
           getpid(), getppid(), shared_var, (void *)&shared_var);
    shared_var = 999; /* visible to parent because CLONE_VM is set */
    _exit(0);
}

int main(void)
{
    char *stack = mmap(NULL, STACK_SIZE,
                       PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
    if (stack == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    /* CLONE_VM: share address space; SIGCHLD: notify parent on exit */
    int flags = CLONE_VM | SIGCHLD;
    int pid = clone(child_fn, stack + STACK_SIZE, flags, NULL);
    if (pid < 0) {
        perror("clone");
        munmap(stack, STACK_SIZE);
        return 1;
    }

    waitpid(pid, NULL, 0);
    printf("[parent] pid=%d child=%d shared_var=%d &shared_var=%p\n",
           getpid(), pid, shared_var, (void *)&shared_var);

    munmap(stack, STACK_SIZE);
    return 0;
}