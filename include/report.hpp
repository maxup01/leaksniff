#ifndef REPORT_HPP
#define REPORT_HPP

#if defined(__APPLE__)

void report();

#elif defined(__linux__)
#else
#error "Unsupported system"
#endif

#endif
