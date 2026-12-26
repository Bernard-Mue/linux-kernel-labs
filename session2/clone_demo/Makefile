CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -g

all: clone_demo

clone_demo: clone_demo.c
	$(CC) $(CFLAGS) -o clone_demo clone_demo.c

clean:
	rm -f clone_demo

.PHONY: all clean