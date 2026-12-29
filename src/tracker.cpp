#include "tracker.hpp"
#include "hook_guard.hpp"
#include <cstdio>

/* Never destroyed on purpose: report() runs as a destructor, and a table with
 * static storage duration could already be gone by then. */
AllocationTable &allocation_table() {
        static AllocationTable *table = new AllocationTable();

        return *table;
}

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

#if defined(__APPLE__)

std::atomic<__uint64_t> how_many_reallocf_allocations{0};
std::atomic<__uint64_t> how_many_posix_memalign_allocations{0};
std::atomic<__uint64_t> how_many_valloc_allocations{0};

void after_valloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_valloc_allocations++;
        allocation_table().insert(p, size);
}

void after_reallocf(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_reallocf_allocations++;
        allocation_table().insert(p, size);
}

void after_posix_memalign(int err, void **out, size_t size) {
        const HookGuard guard;

        if (err != 0 || !out || !*out || guard.reentered)
                return;

        how_many_posix_memalign_allocations++;
        allocation_table().insert(*out, size);
}

__attribute__((destructor)) void report() {
        const HookGuard guard;

        const __uint64_t mallocs = how_many_malloc_allocations.load();
        const __uint64_t callocs = how_many_calloc_allocations.load();
        const __uint64_t reallocs = how_many_realloc_allocations.load();
        const __uint64_t reallocfs = how_many_reallocf_allocations.load();
        const __uint64_t aligned_allocs =
            how_many_aligned_alloc_allocations.load();
        const __uint64_t posix_memaligns =
            how_many_posix_memalign_allocations.load();
        const __uint64_t vallocs = how_many_valloc_allocations.load();
        const __uint64_t frees = how_many_free.load();

        const __uint64_t allocations = mallocs + callocs + reallocs +
                                       reallocfs + aligned_allocs +
                                       posix_memaligns + vallocs;

        fprintf(stderr,
                "\n"
                "  leaksniff report\n"
                "  ---------------------------------\n"
                "  malloc                %12llu\n"
                "  calloc                %12llu\n"
                "  realloc               %12llu\n"
                "  reallocf              %12llu\n"
                "  aligned_alloc         %12llu\n"
                "  posix_memalign        %12llu\n"
                "  valloc                %12llu\n"
                "  ---------------------------------\n"
                "  allocations           %12llu\n"
                "  frees                 %12llu\n"
                "  not freed             %12lld\n",
                mallocs, callocs, reallocs, reallocfs, aligned_allocs,
                posix_memaligns, vallocs, allocations, frees,
                (long long)(allocations - frees));

        fprintf(stderr, "\n");

        allocation_table().print_leaks();
}

#else
#error "Unsupported system"
#endif
