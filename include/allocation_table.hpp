#ifndef ALLOCATION_TABLE_HPP
#define ALLOCATION_TABLE_HPP

#include <cstdlib>

class AllocationTable {
      public:
        void insert(void *p, size_t size);
        size_t remove(void *p);

        __uint64_t live_blocks() const;
        __uint128_t live_bytes() const;
};

#endif
