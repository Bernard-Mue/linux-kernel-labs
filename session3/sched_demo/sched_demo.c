#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sched.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>

static const char *policy_str(int policy)
{
    switch (policy) {
    case SCHED_OTHER: return "SCHED_OTHER (CFS)";
    case SCHED_FIFO:  return "SCHED_FIFO";
    case SCHED_RR:    return "SCHED_RR";
    case SCHED_BATCH: return "SCHED_BATCH";
    case SCHED_IDLE:  return "SCHED_IDLE";
#ifdef SCHED_DEADLINE
    case SCHED_DEADLINE: return "SCHED_DEADLINE";
#endif
    default:          return "unknown";
    }
}

int main(void)
{
    cpu_set_t set;
    struct sched_param sp;
    int pol, i, ret;

    pol = sched_getscheduler(0);
    printf("Initial policy : %s (%d)\n", policy_str(pol), pol);

    /* Read current affinity */
    CPU_ZERO(&set);
    if (sched_getaffinity(0, sizeof(set), &set) == 0) {
        printf("Affinity CPUs  : ");
        for (i = 0; i < CPU_SETSIZE; i++) {
            if (CPU_ISSET(i, &set))
                printf("%d ", i);
        }
        printf("\n");
    } else {
        printf("sched_getaffinity failed: %s\n", strerror(errno));
    }

    /* Hard affinity: pin to CPU 0 */
    CPU_ZERO(&set);
    CPU_SET(0, &set);
    ret = sched_setaffinity(0, sizeof(set), &set);
    if (ret == 0)
        printf("Affinity set   : CPU 0 only (hard affinity)\n");
    else
        printf("sched_setaffinity failed: %s\n", strerror(errno));

    /* Try real-time SCHED_FIFO priority 10 (needs CAP_SYS_NICE / root) */
    memset(&sp, 0, sizeof(sp));
    sp.sched_priority = 10;
    errno = 0;
    ret = sched_setscheduler(0, SCHED_FIFO, &sp);
    if (ret == 0)
        printf("Policy changed : SCHED_FIFO priority 10\n");
    else
        printf("sched_setscheduler(SCHED_FIFO) failed: %s (errno=%d)\n",
               strerror(errno), errno);

    /* nice() increment */
    errno = 0;
    int newnice = nice(5);
    if (newnice == -1 && errno != 0)
        printf("nice(5) failed: %s\n", strerror(errno));
    else
        printf("nice(5) -> %d (current nice=%d)\n", newnice, nice(0));

    /* Yield voluntarily */
    sched_yield();
    printf("Called sched_yield()\n");

    return 0;
}