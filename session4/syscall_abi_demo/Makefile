CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -g

all: syscall_abi_demo

syscall_abi_demo: syscall_abi_demo.c
	$(CC) $(CFLAGS) -o syscall_abi_demo syscall_abi_demo.c

clean:
	rm -f syscall_abi_demo

.PHONY: all clean