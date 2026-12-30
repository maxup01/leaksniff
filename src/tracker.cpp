#include "tracker.hpp"
#include "hook_guard.hpp"

std::atomic<__uint64_t> how_many_malloc_allocations{0};
std::atomic<__uint64_t> how_many_calloc_allocations{0};
std::atomic<__uint64_t> how_many_realloc_allocations{0};
std::atomic<__uint64_t> how_many_aligned_alloc_allocations{0};
std::atomic<__uint64_t> how_many_free{0};

void after_malloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_malloc_allocations++;
        allocation_table().insert(p, size);
}

void after_calloc(void *p, size_t count, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        const size_t total = count * size;

        how_many_calloc_allocations++;
        allocation_table().insert(p, total);
}

void after_realloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_realloc_allocations++;
        allocation_table().insert(p, size);
}

void after_aligned_alloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_aligned_alloc_allocations++;
        allocation_table().insert(p, size);
}

void before_free(void *p) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_free++;
        allocation_table().remove(p);
}

#if defined(__APPLE__) || defined(__linux__)

std::atomic<__uint64_t> how_many_posix_memalign_allocations{0};
std::atomic<__uint64_t> how_many_valloc_allocations{0};

void after_posix_memalign(int err, void **out, size_t size) {
        const HookGuard guard;

        if (err != 0 || !out || !*out || guard.reentered)
                return;

        how_many_posix_memalign_allocations++;
        allocation_table().insert(*out, size);
}

void after_valloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_valloc_allocations++;
        allocation_table().insert(p, size);
}

#endif

#if defined(__APPLE__)

std::atomic<__uint64_t> how_many_reallocf_allocations{0};

void after_reallocf(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_reallocf_allocations++;
        allocation_table().insert(p, size);
}

#elif defined(__linux__)

std::atomic<__uint64_t> how_many_memalign_allocations{0};
std::atomic<__uint64_t> how_many_pvalloc_allocations{0};
std::atomic<__uint64_t> how_many_reallocarray_allocations{0};

void after_memalign(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_memalign_allocations++;
        allocation_table().insert(p, size);
}

void after_pvalloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_pvalloc_allocations++;
        allocation_table().insert(p, size);
}

void after_reallocarray(void *p, size_t count, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        const size_t total = count * size;

        how_many_reallocarray_allocations++;
        allocation_table().insert(p, total);
}

#else
#error "Unsupported system"
#endif
