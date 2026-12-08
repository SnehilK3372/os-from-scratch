# SimpleLoader: loads a 32-bit static ELF into memory with mmap and jumps to its entry point.
# Needs a 32-bit toolchain (on Debian/Ubuntu: sudo apt install gcc-multilib).
CC     := gcc
CFLAGS := -m32 -Wall -O2

.PHONY: all run clean
all: bin/lib_simpleloader.so bin/launch test/fib

bin:
	mkdir -p bin

# The loader as a shared library ...
bin/lib_simpleloader.so: loader.c loader.h | bin
	$(CC) $(CFLAGS) -fPIC -shared -o $@ loader.c

# ... and a small launcher that checks the ELF magic and calls it.
bin/launch: launcher/launch.c loader.h bin/lib_simpleloader.so
	$(CC) $(CFLAGS) -o $@ launcher/launch.c -Lbin -l_simpleloader -Wl,-rpath,'$$ORIGIN'

# Test program: no libc, no PIE, so it runs at the address its program headers ask for.
test/fib: test/fib.c
	$(CC) -m32 -O2 -no-pie -nostdlib -o $@ $<

run: all
	./bin/launch test/fib

clean:
	rm -rf bin test/fib
