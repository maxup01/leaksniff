#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <malloc/malloc.h>

static std::atomic<__uint128_t> remaining_bytes_allocated{0};

static std::atomic<long> how_many_malloc_allocations{0};
static std::atomic<long> how_many_calloc_allocations{0};
static std::atomic<long> how_many_realloc_allocations{0};
static std::atomic<long> how_many_aligned_alloc_allocations{0};
static std::atomic<long> how_many_free{0};

static void after_malloc(void *p, size_t size) {
        if (p) {
                how_many_malloc_allocations++;
                remaining_bytes_allocated += size;
        }
}

static void after_calloc(void *p, size_t count, size_t size) {
        if (p) {
                how_many_calloc_allocations++;
                remaining_bytes_allocated += (__uint128_t)count * size;
        }
}

static void after_realloc(void *p, size_t size) {
        if (p) {
                how_many_realloc_allocations++;
                remaining_bytes_allocated += size;
        }
}

static void after_aligned_alloc(void *p, size_t size) {
        if (p) {
                how_many_aligned_alloc_allocations++;
                remaining_bytes_allocated += size;
        }
}

static void before_free(void *p) {
        if (p) {
                how_many_free++;
                remaining_bytes_allocated -= malloc_size(p);
        }
}

#if defined(__APPLE__)

static std::atomic<long> how_many_reallocf_allocations{0};
static std::atomic<long> how_many_posix_memalign_allocations{0};
static std::atomic<long> how_many_valloc_allocations{0};

static void after_posix_memalign(int err, void **out, size_t size) {
        if (err == 0) {
                how_many_posix_memalign_allocations++;
                remaining_bytes_allocated += size;
        }
}

static void after_valloc(void *p, size_t size) {
        if (p) {
                how_many_valloc_allocations++;
                remaining_bytes_allocated += size;
        }
}

static void after_reallocf(void *p, size_t size) {
        if (p) {
                how_many_reallocf_allocations++;
                remaining_bytes_allocated += size;
        }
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
        size_t old_size = ptr ? malloc_size(ptr) : 0;

        void *p = reallocf(ptr, size);

        remaining_bytes_allocated -= old_size;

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

__attribute__((destructor)) static void report() {
        fprintf(stderr, "malloc: %ld, free: %ld\n",
                how_many_malloc_allocations.load(), how_many_free.load());
}

#else
#error "Unsupported system"
#endif
