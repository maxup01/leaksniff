#include "report.hpp"
#include "hook_guard.hpp"
#include "tracker.hpp"
#include <cstdio>

#if defined(__APPLE__)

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
#elif defined(__linux__)
#else
#error "Unsupported system"
#endif
