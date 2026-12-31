#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define PAGE 4096

static void dump_maps_excerpt(void)
{
	FILE *fp = fopen("/proc/self/maps", "r");
	char line[512];
	int shown = 0;

	if (!fp) {
		perror("fopen /proc/self/maps");
		return;
	}

	printf("=== /proc/self/maps excerpt (mmap_lab, mmap_lab_data, anon) ===\n");
	while (fgets(line, sizeof(line), fp) && shown < 40) {
		if (strstr(line, "mmap_lab") || strstr(line, "[heap]") ||
		    strstr(line, "[stack]")) {
			printf("%s", line);
			shown++;
		}
	}
	fclose(fp);
	printf("=== end excerpt ===\n");
}

int main(void)
{
	const char *path = "/tmp/mmap_lab_data";
	const char *content =
		"Hello MMAP world! The quick brown fox jumps over the lazy dog.\n";
	int fd;
	size_t wlen;
	size_t size;
	char *map;
	char *anon;
	unsigned char vec[16];
	int i;

	/* 1. Create a test file in /tmp */
	fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
	if (fd < 0) {
		perror("open write");
		return 1;
	}
	wlen = strlen(content);
	if (write(fd, content, wlen) != (ssize_t)wlen) {
		perror("write");
		close(fd);
		return 1;
	}
	fsync(fd);

	/* Round length up to a full page */
	size = (wlen + PAGE) & ~((size_t)PAGE - 1);

	/* 2. Shared, read-only mmap */
	map = mmap(NULL, size, PROT_READ, MAP_SHARED, fd, 0);
	if (map == MAP_FAILED) {
		perror("mmap shared");
		close(fd);
		return 1;
	}
	printf("[shared] first byte = '%c', last content byte = '%c'\n",
	       map[0], map[wlen - 1]);
	printf("[shared] text = %.30s\n", map);

	/* 3. mincore(): which pages are resident in the page cache? */
	memset(vec, 0, sizeof(vec));
	if (mincore(map, size, vec) == 0) {
		size_t npages = size / PAGE;
		if (npages > sizeof(vec))
			npages = sizeof(vec);
		printf("[mincore] resident pages: ");
		for (i = 0; i < (int)npages; i++)
			printf("%d", vec[i] ? 1 : 0);
		printf("  (1=resident in page cache, 0=not loaded)\n");
	} else {
		perror("mincore");
	}

	munmap(map, size);

	/* 4. Private, read-write mmap — write triggers COW */
	map = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
	if (map == MAP_FAILED) {
		perror("mmap private");
		close(fd);
		return 1;
	}
	printf("\n[private] byte 2 before write = '%c'\n", map[2]);
	map[2] = 'L';  /* 'l' -> 'L' in "Hello" */
	printf("[private] byte 2 after write  = '%c' (mapped view)\n", map[2]);

	{
		char buf[4] = {0};
		if (pread(fd, buf, 3, 0) == 3)
			printf("[private] file byte 2 on disk/cache = '%c' (unchanged: COW)\n",
			       buf[2]);
	}

	/* 5. Anonymous mmap — backed by the zero page on first read */
	anon = mmap(NULL, PAGE, PROT_READ | PROT_WRITE,
		    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (anon == MAP_FAILED) {
		perror("mmap anon");
		munmap(map, size);
		close(fd);
		return 1;
	}
	printf("\n[anon] byte 0 before write = %d (zero page)\n", anon[0]);
	anon[0] = 'Z';
	anon[PAGE - 1] = 'A';
	printf("[anon] after write: anon[0]='%c', anon[last]='%c'\n",
	       anon[0], anon[PAGE - 1]);

	/* 6. Show the VMAs created by this process */
	printf("\n");
	dump_maps_excerpt();

	munmap(anon, PAGE);
	munmap(map, size);
	close(fd);
	unlink(path);
	return 0;
}
