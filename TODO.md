# TODO

## Track allocated pointers

Right now the detector only knows *how many* allocations happened and a running
byte total. It has no idea *which* pointers are still live, so it can report
"4 blocks not freed" but not where they are.

What's needed is a table mapping each live pointer to its allocation, so that:

- `before_free` can subtract the size the block was *requested* with instead of
  `malloc_size(p)`, which is the usable size and is usually larger. Today the
  add and the subtract are asymmetric, so `remaining_bytes_allocated` drifts
  and can underflow.
- `realloc` / `reallocf` can subtract the old block's size and add the new
  one, instead of only adding the new size.
- A free of a pointer we never saw allocated (common for blocks allocated
  before the interposer went live) can be recognised and skipped rather than
  silently subtracted.
- The report can list the leaked pointers themselves, not just a count.

## `AllocationTable` class

A class owning that mapping. Rough shape:

```cpp
class AllocationTable {
public:
        void insert(void *p, size_t size);
        /* returns the recorded size, or 0 if p was never tracked */
        size_t remove(void *p);

        __uint64_t live_blocks() const;
        __uint128_t live_bytes() const;

        /* for the destructor report */
        template <typename F> void for_each_live(F callback) const;
};
```

Constraints that make this harder than a normal hash map:

- **It must not allocate through `malloc`.** Every stub runs inside the
  interposer, so any `malloc`/`new` inside the table re-enters `malloc_stub`
  and recurses forever. Needs `mmap` for its own storage, or a fixed-size
  open-addressed table sized at startup.
- **It must be thread safe**, and the lock has to be held across the insert
  and the counter update or the two can disagree. A sharded lock keyed on the
  pointer keeps contention off the common path.
- **It must survive static destruction order.** `report()` runs as a
  destructor; if the table is a function-local static with a non-trivial
  destructor it may already be gone. Use a leaked pointer or
  `std::aligned_storage` that is never destroyed.
- Deallocation during thread teardown still hits `free_stub`, so the table
  cannot rely on any thread-local state being alive.

Once this exists, `remaining_bytes_allocated` and the `how_many_*` counters
become derived values and can be dropped, along with `u128_to_string` — a
pointer table makes the 128-bit counter unnecessary.

## Known bugs to fix first

- `aligned_alloc_stub` (`src/detector.cpp`) calls *itself* instead of
  `aligned_alloc` — infinite recursion, stack overflow on first use.
- `posix_memalign` adds `size` on success without checking that `*out` was
  actually written.
- Nothing has been compiled or run yet; there are no tests.
