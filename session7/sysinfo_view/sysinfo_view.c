#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

static void head_lines(const char *path, int n)
{
    FILE *fp = fopen(path, "r");
    char line[512];
    int i = 0;

    printf("=== %s (first %d lines) ===\n", path, n);
    if (!fp) {
        fprintf(stderr, "Error opening %s: %s\n", path, strerror(errno));
        return;
    }

    while (i < n && fgets(line, sizeof(line), fp)) {
        printf("%s", line);
        i++;
    }
    fclose(fp);
    printf("\n");
}

int main(void)
{
    long ticks_per_sec = sysconf(_SC_CLK_TCK);

    printf("sysconf(_SC_CLK_TCK) = %ld  (matches USER_HZ)\n\n", ticks_per_sec);

    head_lines("/proc/uptime", 1);
    head_lines("/proc/meminfo", 5);
    head_lines("/proc/slabinfo", 8);

    return 0;
}