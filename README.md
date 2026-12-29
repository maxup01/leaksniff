# leaksniff

A memory leak detector for programs you run from the terminal. It injects a
small library into the process, replaces the `malloc` family with wrappers that
record every allocation and free, and prints a report when the program exits —
how many times each allocator was called, how many bytes are still held, and
the address and size of every block that was never freed.

No recompilation needed: it works on an already-built binary.

> [!CAUTION]
> macOS only for now. The detector relies on `DYLD_INSERT_LIBRARIES` and Darwin
> function interposition, so it will not build or run on Linux or Windows.

## Requirements

- macOS
- CMake 3.30+
- A C++20 compiler
- Python 3

## Install

```sh
python3 install.py
```

This builds the library, copies it to `~/.local/lib/detector.dylib`, installs
the `leaksniff` command into `~/.local/bin`, and adds that directory to your
`PATH` in `~/.zshrc` if it isn't there already. Open a new terminal afterwards.

## Run

```sh
leaksniff ./program [arguments...]
```

The program runs normally and the report goes to stderr when it exits:

```
  leaksniff report
  ---------------------------------
  malloc                          12
  calloc                           3
  realloc                          1
  reallocf                         0
  aligned_alloc                    0
  posix_memalign                   0
  valloc                           0
  ---------------------------------
  allocations                     16
  frees                           14
  not freed                        2
  ---------------------------------
  bytes still allocated         4106 (4.0 KiB)

  leaked blocks
  ---------------------------------
  0x600003a04000                  10 bytes
  0x600003a04020                4096 bytes
  ---------------------------------
  2 blocks, 4106 bytes
```
