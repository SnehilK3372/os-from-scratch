CC     := gcc
CFLAGS := -Wall -O2

.PHONY: all clean
all: shell examples_fib examples_helloworld

shell: simple_shell.c shell.h
	$(CC) $(CFLAGS) -o $@ simple_shell.c

examples_%: examples_%.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f shell examples_fib examples_helloworld
