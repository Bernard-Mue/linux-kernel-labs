CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -g

all: sched_demo

sched_demo: sched_demo.c
	$(CC) $(CFLAGS) -o sched_demo sched_demo.c

clean:
	rm -f sched_demo

.PHONY: all clean