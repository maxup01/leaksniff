#include <atomic>
#include <cstdio>
#include <cstdlib>

static std::atomic<long> how_many_malloc_allocations{0};
static std::atomic<long> how_many_free{0};

static void after_malloc(void *p, size_t size) {
        if (p)
                how_many_malloc_allocations++;
}

static void after_free(void *p) {
        if (p)
                how_many_free++;
}

__attribute__((destructor)) static void report() {
        fprintf(stderr, "malloc: %ld, free: %ld\n",
                how_many_malloc_allocations.load(), how_many_free.load());
}
