# leaksniff

A memory leak detector for programs you run from the terminal. It injects a
small library into the process, replaces the `malloc` family with wrappers that
record every allocation and free, and prints a report when the program exits —
how many times each allocator was called, how many bytes are still held, and
the address and size of every block that was never freed.

No recompilation needed: it works on an already-built binary.

## Platforms

| Platform | Injection               | Hooked functions                                                                                                           |
| -------- | ----------------------- | -------------------------------------------------------------------------------------------------------------------------- |
| macOS    | `DYLD_INSERT_LIBRARIES` | `malloc`, `calloc`, `realloc`, `reallocf`, `aligned_alloc`, `posix_memalign`, `valloc`, `free`                             |
| Linux    | `LD_PRELOAD`            | `malloc`, `calloc`, `realloc`, `reallocarray`, `aligned_alloc`, `memalign`, `posix_memalign`, `valloc`, `pvalloc`, `free`, |
|          |                         | `free_sized`, `free_aligned_sized`                                                                                         |

C++ `new` and `delete` are counted too, because the standard library implements
them on top of `malloc` and `free`.

> [!CAUTION]
> Windows is not supported.

## Requirements

- macOS, or Linux with glibc
- CMake 3.30+
- A C++20 compiler
- Python 3

## Install

```sh
python3 install.py
```

This builds the library, copies it to `~/.local/lib` (`detector.dylib` on
macOS, `detector.so` on Linux), installs the `leaksniff` command into
`~/.local/bin`, and adds that directory to your `PATH` if it isn't there
already. The line goes into the startup file of the shell in `$SHELL`:

| Shell         | File                         |
| ------------- | ---------------------------- |
| zsh           | `~/.zshrc`                   |
| bash on Linux | `~/.bashrc`                  |
| bash on macOS | `~/.bash_profile`            |
| fish          | `~/.config/fish/config.fish` |
| anything else | `~/.profile`                 |

Open a new terminal afterwards.

## Run

```sh
leaksniff ./program [arguments...]
```

`leaksniff` injects the library with `DYLD_INSERT_LIBRARIES` on macOS and
`LD_PRELOAD` on Linux, keeping any libraries already listed there, and exits
with the program's own exit code.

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

  leaked blocks
  ---------------------------------
  0x600003a04000                  10 bytes
  0x600003a04020                4096 bytes
  ---------------------------------
  2 blocks, 4106 bytes
```

On Linux the counter rows are `malloc`, `calloc`, `realloc`, `reallocarray`,
`aligned_alloc`, `memalign`, `posix_memalign`, `valloc` and `pvalloc`.

## Limitations

- Statically linked binaries and setuid programs ignore `LD_PRELOAD` and
  `DYLD_INSERT_LIBRARIES`, so nothing is recorded for them.
