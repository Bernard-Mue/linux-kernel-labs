CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -Werror -O2 -g

all: fadvise_prewarm

fadvise_prewarm: fadvise_prewarm.c
	$(CC) $(CFLAGS) -o fadvise_prewarm fadvise_prewarm.c

run: all
	bash ./run_pagecache_lab.sh

clean:
	rm -f fadvise_prewarm

.PHONY: all run clean
