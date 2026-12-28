#include "allocation_table.hpp"
#include "hook_guard.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <malloc/malloc.h>

/* Never destroyed on purpose: report() runs as a destructor, and a table with
 * static storage duration could already be gone by then. */
static AllocationTable &allocation_table() {
        static AllocationTable *table = new AllocationTable();

        return *table;
}

static std::atomic<__uint128_t> remaining_bytes_allocated{0};

static std::atomic<__uint64_t> how_many_malloc_allocations{0};
static std::atomic<__uint64_t> how_many_calloc_allocations{0};
static std::atomic<__uint64_t> how_many_realloc_allocations{0};
static std::atomic<__uint64_t> how_many_aligned_alloc_allocations{0};
static std::atomic<__uint64_t> how_many_free{0};

static void after_malloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_malloc_allocations++;
        remaining_bytes_allocated += size;
        allocation_table().insert(p, size);
}

static void after_calloc(void *p, size_t count, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        const size_t total = count * size;

        how_many_calloc_allocations++;
        remaining_bytes_allocated += total;
        allocation_table().insert(p, total);
}

static void after_realloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_realloc_allocations++;
        remaining_bytes_allocated += size;
        allocation_table().insert(p, size);
}

static void after_aligned_alloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_aligned_alloc_allocations++;
        remaining_bytes_allocated += size;
        allocation_table().insert(p, size);
}

static void before_free(void *p) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_free++;
        remaining_bytes_allocated -= allocation_table().remove(p);
}

#if defined(__APPLE__)

static std::atomic<__uint64_t> how_many_reallocf_allocations{0};
static std::atomic<__uint64_t> how_many_posix_memalign_allocations{0};
static std::atomic<__uint64_t> how_many_valloc_allocations{0};

static void after_posix_memalign(int err, void **out, size_t size) {
        const HookGuard guard;

        if (err != 0 || !out || !*out || guard.reentered)
                return;

        how_many_posix_memalign_allocations++;
        remaining_bytes_allocated += size;
        allocation_table().insert(*out, size);
}

static void after_valloc(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_valloc_allocations++;
        remaining_bytes_allocated += size;
        allocation_table().insert(p, size);
}

static void after_reallocf(void *p, size_t size) {
        const HookGuard guard;

        if (!p || guard.reentered)
                return;

        how_many_reallocf_allocations++;
        remaining_bytes_allocated += size;
        allocation_table().insert(p, size);
}

static void *malloc_stub(size_t size) {
        void *p = malloc(size);

        after_malloc(p, size);

        return p;
}

static void *calloc_stub(size_t count, size_t size) {
        void *p = calloc(count, size);

        after_calloc(p, count, size);

        return p;
}

static void *realloc_stub(void *ptr, size_t size) {
        void *p = realloc(ptr, size);

        if (p && ptr)
                before_free(ptr);

        after_realloc(p, size);

        return p;
}

static void *aligned_alloc_stub(size_t alignment, size_t size) {
        void *p = aligned_alloc_stub(alignment, size);

        after_aligned_alloc(p, size);

        return p;
}

static void free_stub(void *p) {
        before_free(p);

        free(p);
}

static void *valloc_stub(size_t size) {
        void *p = valloc(size);

        after_valloc(p, size);

        return p;
}

static int posix_memalign_stub(void **out, size_t alignment, size_t size) {
        int err = posix_memalign(out, alignment, size);
        after_posix_memalign(err, out, size);
        return err;
}

static void *reallocf_stub(void *ptr, size_t size) {
        void *p = reallocf(ptr, size);

        if (ptr)
                before_free(ptr);

        after_reallocf(p, size);

        return p;
}

struct FunctionReplacement {
        const void *new_func;
        const void *old_func;
};

__attribute__((used,
               section("__DATA,__interpose"))) static const FunctionReplacement
    replacements[] = {
        {(const void *)malloc_stub, (const void *)malloc},
        {(const void *)calloc_stub, (const void *)calloc},
        {(const void *)realloc_stub, (const void *)realloc},
        {(const void *)aligned_alloc_stub, (const void *)aligned_alloc},
        {(const void *)free_stub, (const void *)free},
        {(const void *)reallocf_stub, (const void *)reallocf},
        {(const void *)posix_memalign_stub, (const void *)posix_memalign},
        {(const void *)valloc_stub, (const void *)valloc}};

static const char *u128_to_string(__uint128_t value, char *buf, size_t len) {
        char *end = buf + len - 1;

        *end = '\0';

        if (value == 0)
                *--end = '0';

        while (value) {
                *--end = (char)('0' + (unsigned)(value % 10));
                value /= 10;
        }

        return end;
}

__attribute__((destructor)) static void report() {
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

        const __uint128_t remaining = remaining_bytes_allocated.load();

        char buf[48];
        const char *remaining_text =
            u128_to_string(remaining, buf, sizeof(buf));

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
                "  not freed             %12lld\n"
                "  ---------------------------------\n"
                "  bytes still allocated %12s",
                mallocs, callocs, reallocs, reallocfs, aligned_allocs,
                posix_memaligns, vallocs, allocations, frees,
                (long long)(allocations - frees), remaining_text);

        if (remaining >= 1024) {
                static const char *const units[] = {"B",   "KiB", "MiB", "GiB",
                                                    "TiB", "PiB", "EiB"};
                double scaled = (double)remaining;
                int unit = 0;

                while (scaled >= 1024.0 && unit < 6) {
                        scaled /= 1024.0;
                        unit++;
                }

                fprintf(stderr, " (%.1f %s)", scaled, units[unit]);
        }

        fprintf(stderr, "\n");

        allocation_table().print_leaks();
}

#else
#error "Unsupported system"
#endif
