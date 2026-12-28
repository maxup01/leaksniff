#include "allocation_table.hpp"
#include <cstdlib>

void AllocationTable::insert(void *p, size_t size) {
        const std::lock_guard<std::mutex> guard(lock);

        data[p] = size;
}

size_t AllocationTable::remove(void *p) {
        const std::lock_guard<std::mutex> guard(lock);

        const auto entry = data.find(p);

        if (entry == data.end())
                return 0;

        const size_t size = entry->second;

        data.erase(entry);

        return size;
}

bool AllocationTable::exist(void *p) const {
        const std::lock_guard<std::mutex> guard(lock);

        return data.contains(p);
}

__uint64_t AllocationTable::live_blocks() const {
        const std::lock_guard<std::mutex> guard(lock);

        return data.size();
}

__uint128_t AllocationTable::live_bytes() const {
        const std::lock_guard<std::mutex> guard(lock);

        __uint128_t total = 0;

        for (const auto &[p, size] : data)
                total += size;

        return total;
}
