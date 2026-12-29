CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -g

all: sysinfo_view

sysinfo_view: sysinfo_view.c
	$(CC) $(CFLAGS) -o sysinfo_view sysinfo_view.c

clean:
	rm -f sysinfo_view

.PHONY: all clean