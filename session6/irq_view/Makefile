CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -g

all: irq_view

irq_view: irq_view.c
	$(CC) $(CFLAGS) -o irq_view irq_view.c

clean:
	rm -f irq_view

.PHONY: all clean