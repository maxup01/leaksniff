#include "tracker.hpp"
#include <cstdlib>

/* Nothing here but the functions dyld swaps in for the real allocators. The
 * bookkeeping they call into lives in tracker.cpp. */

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

        if (p && ptr)
                before_free(ptr);

        after_realloc(p, size);

        return p;
}

static void *aligned_alloc_stub(size_t alignment, size_t size) {
        void *p = aligned_alloc(alignment, size);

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

#elif defined(__linux__)
#else
#error "Unsupported system"
#endif
