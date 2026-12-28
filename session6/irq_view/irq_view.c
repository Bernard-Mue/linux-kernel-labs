#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define MAX_LINE 1024

static void parse_file(const char *path, int max_print)
{
    FILE *fp = fopen(path, "r");
    char line[MAX_LINE];
    unsigned long line_count = 0;
    unsigned long long total_numbers = 0;
    int shown = 0;

    if (!fp) {
        fprintf(stderr, "Error opening %s: %s\n", path, strerror(errno));
        return;
    }

    printf("=== %s ===\n", path);
    while (fgets(line, sizeof(line), fp)) {
        char *p = line;

        line_count++;

        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0' || *p == '\n')
            continue;

        /* Sum numeric tokens (per-CPU counts, IDs) */
        {
            char *q = p;
            while (*q) {
                if (isdigit((unsigned char)*q)) {
                    char *end = NULL;
                    unsigned long long v = strtoull(q, &end, 10);
                    if (end && end != q) {
                        total_numbers += v;
                        q = end;
                        continue;
                    }
                }
                q++;
            }
        }

        if (shown < max_print) {
            printf("%s", line);
            shown++;
        }
    }

    printf("lines_parsed: %lu, total_numeric_sum: %llu\n\n",
           line_count, total_numbers);
    fclose(fp);
}

int main(void)
{
    parse_file("/proc/interrupts", 12);
    parse_file("/proc/softirqs", 12);
    return 0;
}