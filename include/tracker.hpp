#ifndef TRACKER_HPP
#define TRACKER_HPP

#include "allocation_table.hpp"
#include <atomic>
#include <cstdlib>

extern std::atomic<__uint64_t> how_many_malloc_allocations;
extern std::atomic<__uint64_t> how_many_calloc_allocations;
extern std::atomic<__uint64_t> how_many_realloc_allocations;
extern std::atomic<__uint64_t> how_many_aligned_alloc_allocations;
extern std::atomic<__uint64_t> how_many_free;

void after_malloc(void *p, size_t size);
void after_calloc(void *p, size_t count, size_t size);
void after_realloc(void *p, size_t size);
void after_aligned_alloc(void *p, size_t size);

void before_free(void *p);

#if defined(__linux__) || defined(__APPLE__)

extern std::atomic<__uint64_t> how_many_posix_memalign_allocations;
extern std::atomic<__uint64_t> how_many_valloc_allocations;

void after_posix_memalign(int err, void **out, size_t size);
void after_valloc(void *p, size_t size);

#endif

#if defined(__APPLE__)

extern std::atomic<__uint64_t> how_many_reallocf_allocations;

void after_reallocf(void *p, size_t size);

#elif defined(__linux__)

extern std::atomic<__uint64_t> how_many_memalign_allocations;
extern std::atomic<__uint64_t> how_many_pvalloc_allocations;
extern std::atomic<__uint64_t> how_many_reallocarray_allocations;

void after_memalign(void *p, size_t size);
void after_pvalloc(void *p, size_t size);
void after_reallocarray(void *p, size_t count, size_t size);

#else
#error "Unsupported system"
#endif

#endif
