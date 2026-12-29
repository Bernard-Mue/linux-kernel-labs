CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -g

all: vfs_dump

vfs_dump: vfs_dump.c
	$(CC) $(CFLAGS) -o vfs_dump vfs_dump.c

clean:
	rm -f vfs_dump

.PHONY: all clean