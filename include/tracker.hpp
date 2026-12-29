#ifndef TRACKER_HPP
#define TRACKER_HPP

#include "allocation_table.hpp"
#include <atomic>
#include <cstdlib>

/* One table for the whole process */
AllocationTable &allocation_table();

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

#if defined(__APPLE__)

extern std::atomic<__uint64_t> how_many_reallocf_allocations;
extern std::atomic<__uint64_t> how_many_posix_memalign_allocations;
extern std::atomic<__uint64_t> how_many_valloc_allocations;

void after_valloc(void *p, size_t size);
void after_reallocf(void *p, size_t size);
void after_posix_memalign(int err, void **out, size_t size);

void report();

#else
#error "Unsupported system"
#endif

#endif
