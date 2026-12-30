#include "report.hpp"
#include "hook_guard.hpp"
#include "tracker.hpp"
#include <cstdio>

#if defined(__APPLE__) || defined(__linux__)

void print_report_header() {
        fprintf(stderr, "\n"
                        "  leaksniff report\n"
                        "  ---------------------------------\n");
}

void print_report_row(const char *name, __uint64_t count) {
        fprintf(stderr, "  %-22s%12llu\n", name, (unsigned long long)count);
}

/* Prints the totals and then every block that was never freed. */
void print_report_footer(__uint64_t allocations, __uint64_t frees) {
        fprintf(stderr,
                "  ---------------------------------\n"
                "  allocations           %12llu\n"
                "  frees                 %12llu\n"
                "  not freed             %12lld\n",
                (unsigned long long)allocations, (unsigned long long)frees,
                (long long)(allocations - frees));

        fprintf(stderr, "\n");

        allocation_table().print_leaks();
}

#endif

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

        print_report_header();
        print_report_row("malloc", mallocs);
        print_report_row("calloc", callocs);
        print_report_row("realloc", reallocs);
        print_report_row("reallocf", reallocfs);
        print_report_row("aligned_alloc", aligned_allocs);
        print_report_row("posix_memalign", posix_memaligns);
        print_report_row("valloc", vallocs);
        print_report_footer(allocations, frees);
}

#elif defined(__linux__)

/* It frees the emergency exception pool libstdc++ allocates at startup, which
 * would otherwise show up as a leak. Weak, so a runtime without it is fine. */
namespace __gnu_cxx {

__attribute__((weak)) void __freeres();

}

__attribute__((destructor)) void report() {
        /* Before the guard, so the free reaches the table. */
        if (__gnu_cxx::__freeres)
                __gnu_cxx::__freeres();

        const HookGuard guard;

        const __uint64_t mallocs = how_many_malloc_allocations.load();
        const __uint64_t callocs = how_many_calloc_allocations.load();
        const __uint64_t reallocs = how_many_realloc_allocations.load();
        const __uint64_t reallocarrays =
            how_many_reallocarray_allocations.load();
        const __uint64_t aligned_allocs =
            how_many_aligned_alloc_allocations.load();
        const __uint64_t memaligns = how_many_memalign_allocations.load();
        const __uint64_t posix_memaligns =
            how_many_posix_memalign_allocations.load();
        const __uint64_t vallocs = how_many_valloc_allocations.load();
        const __uint64_t pvallocs = how_many_pvalloc_allocations.load();
        const __uint64_t frees = how_many_free.load();

        const __uint64_t allocations =
            mallocs + callocs + reallocs + reallocarrays + aligned_allocs +
            memaligns + posix_memaligns + vallocs + pvallocs;

        print_report_header();
        print_report_row("malloc", mallocs);
        print_report_row("calloc", callocs);
        print_report_row("realloc", reallocs);
        print_report_row("reallocarray", reallocarrays);
        print_report_row("aligned_alloc", aligned_allocs);
        print_report_row("memalign", memaligns);
        print_report_row("posix_memalign", posix_memaligns);
        print_report_row("valloc", vallocs);
        print_report_row("pvalloc", pvallocs);
        print_report_footer(allocations, frees);
}

#else
#error "Unsupported system"
#endif
