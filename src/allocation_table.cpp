#include "allocation_table.hpp"
#include <cstdlib>

void AllocationTable::insert(void *p, size_t size) { data[p] = size; }

size_t AllocationTable::remove(void *p) {
        const auto entry = data.find(p);

        if (entry == data.end())
                return 0;

        const size_t size = entry->second;

        data.erase(entry);

        return size;
}

__uint64_t AllocationTable::live_blocks() const { return data.size(); }

__uint128_t AllocationTable::live_bytes() const {
        __uint128_t total = 0;

        for (const auto &[p, size] : data)
                total += size;

        return total;
}
