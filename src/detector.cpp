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

#include <dlfcn.h>
#include <malloc.h>
#include <unistd.h>

using malloc_fn = void *(*)(size_t);
using calloc_fn = void *(*)(size_t, size_t);
using realloc_fn = void *(*)(void *, size_t);
using reallocarray_fn = void *(*)(void *, size_t, size_t);
using aligned_alloc_fn = void *(*)(size_t, size_t);
using posix_memalign_fn = int (*)(void **, size_t, size_t);
using valloc_fn = void *(*)(size_t);
using free_fn = void (*)(void *);
using free_sized_fn = void (*)(void *, size_t);
using free_aligned_sized_fn = void (*)(void *, size_t, size_t);

static malloc_fn real_malloc = nullptr;
static calloc_fn real_calloc = nullptr;
static realloc_fn real_realloc = nullptr;
static reallocarray_fn real_reallocarray = nullptr;
static aligned_alloc_fn real_aligned_alloc = nullptr;
static aligned_alloc_fn real_memalign = nullptr;
static posix_memalign_fn real_posix_memalign = nullptr;
static valloc_fn real_valloc = nullptr;
static valloc_fn real_pvalloc = nullptr;
static free_fn real_free = nullptr;
static free_sized_fn real_free_sized = nullptr;
static free_aligned_sized_fn real_free_aligned_sized = nullptr;

static thread_local bool resolving = false;

template <typename F> static void resolve_one(F &slot, const char *name) {
        slot = reinterpret_cast<F>(dlsym(RTLD_NEXT, name));
}

__attribute__((constructor)) static void resolve() {
        if (real_free || resolving)
                return;

        resolving = true;

        resolve_one(real_malloc, "malloc");
        resolve_one(real_calloc, "calloc");
        resolve_one(real_realloc, "realloc");
        resolve_one(real_reallocarray, "reallocarray");
        resolve_one(real_aligned_alloc, "aligned_alloc");
        resolve_one(real_memalign, "memalign");
        resolve_one(real_posix_memalign, "posix_memalign");
        resolve_one(real_valloc, "valloc");
        resolve_one(real_pvalloc, "pvalloc");
        /* Only in glibc 2.43 and newer; free() is the fallback. */
        resolve_one(real_free_sized, "free_sized");
        resolve_one(real_free_aligned_sized, "free_aligned_sized");
        resolve_one(real_free, "free");

        resolving = false;
}

extern "C" void *malloc(size_t size) noexcept {
        resolve();

        void *p = real_malloc(size);

        after_malloc(p, size);

        return p;
}

extern "C" void *calloc(size_t count, size_t size) noexcept {
        resolve();

        void *p = real_calloc(count, size);

        after_calloc(p, count, size);

        return p;
}

extern "C" void *realloc(void *ptr, size_t size) noexcept {
        resolve();

        void *p = real_realloc(ptr, size);

        /* glibc's realloc(ptr, 0) frees ptr and returns NULL. */
        if (ptr && (p || size == 0))
                before_free(ptr);

        after_realloc(p, size);

        return p;
}

extern "C" void *reallocarray(void *ptr, size_t count, size_t size) noexcept {
        resolve();

        void *p = real_reallocarray(ptr, count, size);

        /* A zero total behaves like realloc(ptr, 0) */
        if (ptr && (p || count == 0 || size == 0))
                before_free(ptr);

        after_reallocarray(p, count, size);

        return p;
}

extern "C" void *aligned_alloc(size_t alignment, size_t size) noexcept {
        resolve();

        void *p = real_aligned_alloc(alignment, size);

        after_aligned_alloc(p, size);

        return p;
}

extern "C" void *memalign(size_t alignment, size_t size) noexcept {
        resolve();

        void *p = real_memalign(alignment, size);

        after_memalign(p, size);

        return p;
}

extern "C" int posix_memalign(void **out, size_t alignment,
                              size_t size) noexcept {
        resolve();

        int err = real_posix_memalign(out, alignment, size);

        after_posix_memalign(err, out, size);

        return err;
}

extern "C" void *valloc(size_t size) noexcept {
        resolve();

        void *p = real_valloc(size);

        after_valloc(p, size);

        return p;
}

extern "C" void *pvalloc(size_t size) noexcept {
        resolve();

        void *p = real_pvalloc(size);

        /* pvalloc rounds up to whole pages, and pvalloc(0) still gets one. */
        const size_t page = static_cast<size_t>(sysconf(_SC_PAGESIZE));
        const size_t rounded = size ? (size + page - 1) & ~(page - 1) : page;

        after_pvalloc(p, rounded);

        return p;
}

extern "C" void free(void *p) noexcept {
        resolve();

        /* Still resolving: leak the block rather than crash. */
        if (!real_free)
                return;

        before_free(p);

        real_free(p);
}

#else
#error "Unsupported system"
#endif
