#include <atomic>
#include <cstdio>
#include <cstdlib>

static std::atomic<long> how_many_malloc_allocations{0};
static std::atomic<long> how_many_calloc_allocations{0};
static std::atomic<long> how_many_realloc_allocations{0};
static std::atomic<long> how_many_aligned_alloc_allocations{0};
static std::atomic<long> how_many_free{0};

static void after_malloc(void *p, size_t size) {
        if (p)
                how_many_malloc_allocations++;
}

static void after_calloc(void *p, size_t count, size_t size) {
        if (p)
                how_many_calloc_allocations++;
}

static void after_realloc(void *p, size_t size) {
        if (p)
                how_many_realloc_allocations++;
}

static void after_aligned_alloc(void *p, size_t size) {
        if (p)
                how_many_aligned_alloc_allocations++;
}

static void before_free(void *p) {
        if (p)
                how_many_free++;
}

__attribute__((destructor)) static void report() {
        fprintf(stderr, "malloc: %ld, free: %ld\n",
                how_many_malloc_allocations.load(), how_many_free.load());
}

#if defined(__APPLE__)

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

struct FunctionReplacement {
        const void *new_func;
        const void *old_func;
};

__attribute__((used,
               section("__DATA,__interpose"))) static const FunctionReplacement
    replacements[] = {
        {(const void *)malloc_stub, (const void *)malloc},
        {(const void *)free_stub, (const void *)free},
        {(const void *)calloc_stub, (const void *)calloc},
        {(const void *)realloc_stub, (const void *)realloc},
        {(const void *)aligned_alloc_stub, (const void *)aligned_alloc}};

#else
#error "Unsupported system"
#endif
