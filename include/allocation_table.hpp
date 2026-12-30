#ifndef ALLOCATION_TABLE_HPP
#define ALLOCATION_TABLE_HPP

#include <cstdlib>
#include <iostream>
#include <mutex>
#include <unordered_map>

class AllocationTable {
      private:
        std::unordered_map<void *, size_t> data{};
        mutable std::mutex lock{};

      public:
        void insert(void *p, size_t size);
        /* Returns 0 when memory is not allocated on given pointer */
        size_t remove(void *p);

        bool exist(void *p) const;

        __uint64_t live_blocks() const;
        __uint128_t live_bytes() const;

        void print_leaks(std::ostream &out = std::cerr) const;
};

/* One table for the whole process */
AllocationTable &allocation_table();

#endif
