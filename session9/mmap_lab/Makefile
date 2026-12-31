CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -Werror -O2 -g

all: mmap_lab

mmap_lab: mmap_lab.c
	$(CC) $(CFLAGS) -o mmap_lab mmap_lab.c

clean:
	rm -f mmap_lab

.PHONY: all clean
