#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/vfs.h>
#include <time.h>

static void print_stat(const char *path)
{
    struct stat st;

    if (stat(path, &st) != 0) {
        fprintf(stderr, "stat(%s) failed: %s\n", path, strerror(errno));
        return;
    }

    printf("=== stat(%s) ===\n", path);
    printf("st_ino     : %llu\n", (unsigned long long)st.st_ino);
    printf("st_mode    : 0%o (%s)\n", (unsigned int)st.st_mode,
           S_ISDIR(st.st_mode)  ? "dir" :
           S_ISREG(st.st_mode)  ? "regular" :
           S_ISLNK(st.st_mode)  ? "symlink" :
           S_ISCHR(st.st_mode)  ? "chardev" :
           S_ISBLK(st.st_mode)  ? "blockdev" :
           S_ISFIFO(st.st_mode) ? "fifo" :
           S_ISSOCK(st.st_mode) ? "socket" : "other");
    printf("st_size    : %lld\n", (long long)st.st_size);
    printf("st_uid/gid : %u / %u\n",
           (unsigned int)st.st_uid, (unsigned int)st.st_gid);
    printf("st_nlink   : %lu\n", (unsigned long)st.st_nlink);
    printf("st_blksize : %ld\n", (long)st.st_blksize);
    printf("st_blocks  : %lld\n", (long long)st.st_blocks);

    {
        char tbuf[64];
        struct tm tm;

        localtime_r(&st.st_atime, &tm);
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tm);
        printf("st_atime   : %s\n", tbuf);

        localtime_r(&st.st_mtime, &tm);
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tm);
        printf("st_mtime   : %s\n", tbuf);

        localtime_r(&st.st_ctime, &tm);
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tm);
        printf("st_ctime   : %s\n", tbuf);
    }
}

static void print_statfs(const char *path)
{
    struct statfs sf;

    if (statfs(path, &sf) != 0) {
        fprintf(stderr, "statfs(%s) failed: %s\n", path, strerror(errno));
        return;
    }

    printf("\n=== statfs(%s) ===\n", path);
    printf("f_type    : 0x%lx\n", (unsigned long)sf.f_type);
    printf("f_bsize   : %ld\n", (long)sf.f_bsize);
    printf("f_blocks  : %llu\n", (unsigned long long)sf.f_blocks);
    printf("f_bfree   : %llu\n", (unsigned long long)sf.f_bfree);
    printf("f_files   : %llu\n", (unsigned long long)sf.f_files);
    printf("f_ffree   : %llu\n", (unsigned long long)sf.f_ffree);
    printf("f_namelen : %ld\n", (long)sf.f_namelen);
}

int main(int argc, char **argv)
{
    const char *path = (argc > 1) ? argv[1] : "/etc/hostname";

    print_stat(path);
    print_statfs(path);
    return 0;
}