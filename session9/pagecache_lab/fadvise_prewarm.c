#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

int main(int argc, char **argv)
{
	int fd;

	if (argc < 2) {
		fprintf(stderr, "usage: %s <file> [WILLNEED|DONTNEED|SEQUENTIAL|RANDOM]\n",
			argv[0]);
		return 1;
	}

	fd = open(argv[1], O_RDONLY);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	int advice = POSIX_FADV_WILLNEED;
	if (argc >= 3) {
		if (strcmp(argv[2], "DONTNEED") == 0)
			advice = POSIX_FADV_DONTNEED;
		else if (strcmp(argv[2], "SEQUENTIAL") == 0)
			advice = POSIX_FADV_SEQUENTIAL;
		else if (strcmp(argv[2], "RANDOM") == 0)
			advice = POSIX_FADV_RANDOM;
	}

	if (posix_fadvise(fd, 0, 0, advice) != 0) {
		perror("posix_fadvise");
		close(fd);
		return 1;
	}

	printf("posix_fadvise(%s, %s) issued\n", argv[1],
	       argc >= 3 ? argv[2] : "WILLNEED");
	close(fd);
	return 0;
}
