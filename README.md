# os-from-scratch

[![CI](https://github.com/SnehilK3372/os-from-scratch/actions/workflows/ci.yml/badge.svg)](https://github.com/SnehilK3372/os-from-scratch/actions/workflows/ci.yml)

Three operating-system building blocks written in C and C++ with raw POSIX calls: an ELF loader, a Unix shell and a thread-pool-style `parallel_for`. They began as Operating Systems course assignments at IIIT Delhi (group 97) and now live in one repo, each with its original commit history.

| Part | What it does | Key system calls |
|---|---|---|
| [`loader/`](loader) | Loads a 32-bit static ELF executable into memory and jumps to its entry point | `open`, `read`, `lseek`, `mmap` |
| [`shell/`](shell) | Interactive shell with pipelines, background jobs and command history | `fork`, `execvp`, `pipe`, `dup2`, `waitpid` |
| [`multithreader/`](multithreader) | `parallel_for` over 1D and 2D ranges that splits work across pthreads | `pthread_create`, `pthread_join` |

## Build and run

Linux (or WSL). The loader needs a 32-bit toolchain: `sudo apt install gcc-multilib`.

```bash
make -C loader run          # loads test/fib and prints: User _start return value = 102334155
make -C shell && ./shell/shell
make -C multithreader && ./multithreader/matrix 2 768
```

CI builds all three and runs the loader and multithreader on every push.

## loader: a minimal ELF loader

`launch` checks the file's ELF magic, then calls `load_and_run_elf` from `lib_simpleloader.so`:

1. Read the ELF header and the program header table.
2. For every `PT_LOAD` segment, `mmap` anonymous memory at the segment's virtual address (`MAP_FIXED`) and copy the segment's bytes from the file into it.
3. Cast `e_entry` to a function pointer and call it.

The test program `test/fib.c` is built with `-m32 -no-pie -nostdlib`, so it has no libc and runs at fixed addresses. Its `_start` returns `fib(40)`, which the launcher prints.

**Limits:** 32-bit, statically linked, non-PIE executables only. Segments are mapped read-write-execute, and `p_vaddr` is assumed page-aligned.

## shell: a small Unix shell

- Runs programs with `fork` + `execvp` and waits for them.
- **Pipelines** of any length (`ls | grep c | wc -l`): one pipe per stage, wired with `dup2`.
- **Background jobs** with a trailing `&`; the shell prints the child's PID and doesn't wait.
- **Built-ins:** `cd`, `echo` (with `$$` for the shell's PID) and `exit`.
- **History:** each command's text, PID, CPU time and start time, printed on `exit`, Ctrl+C or end of input.

Fixed after the import: `echo` also ran `/bin/echo` and dropped its last word; `echo $$` compared pointers instead of strings; end of input looped forever; history and background jobs showed the shell's PID instead of the child's; and piped output was printed twice because stdout wasn't flushed before `fork`.

## multithreader: `parallel_for` on pthreads

```cpp
parallel_for(0, n, [&](int i) { C[i] = A[i] + B[i]; }, numThreads);
parallel_for(0, n, 0, n, [&](int i, int j) { /* C[i][j] = ... */ }, numThreads);
```

The range is cut into `numThreads` contiguous chunks, and each chunk runs on its own pthread. A `std::function` inside a plain struct carries the C++ lambda through `pthread_create`'s `void*` argument. Each call reports its wall time.

768 × 768 matrix multiply on a 2-core cloud VM: **606 ms** with 1 thread, **349 ms** with 2 (1.7× faster).

## Layout

```
loader/          loader.c, loader.h, launcher/launch.c, test/fib.c, Makefile
shell/           simple_shell.c, shell.h, example programs, Makefile
multithreader/   simple-multithreader.h, vector.cpp, matrix.cpp, Makefile
```
