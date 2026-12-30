#ifndef REPORT_HPP
#define REPORT_HPP

#include <cstdint>

#if defined(__APPLE__) || defined(__linux__)

void print_report_header();
void print_report_row(const char *name, __uint64_t count);
void print_report_footer(__uint64_t allocations, __uint64_t frees);

#endif

#if defined(__APPLE__)

void report();

#elif defined(__linux__)

void report();

#else
#error "Unsupported system"
#endif

#endif
