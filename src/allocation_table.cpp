#include "allocation_table.hpp"
#include <cstdlib>
#include <iomanip>

/* Never destroyed on purpose: report() runs as a destructor, and a table with
 * static storage duration could already be gone by then. */
AllocationTable &allocation_table() {
        static AllocationTable *table = new AllocationTable();

        return *table;
}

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

void AllocationTable::print_leaks(std::ostream &out) const {
        const std::lock_guard<std::mutex> guard(lock);

        if (data.empty()) {
                out << "\n  no leaks\n\n" << std::flush;
                return;
        }

        const std::ios_base::fmtflags saved = out.flags();

        out << "\n  leaked blocks\n"
            << "  ---------------------------------\n";

        size_t total = 0;

        for (const auto &[p, size] : data) {
                total += size;

                out << "  " << std::left << std::setw(20) << p << std::right
                    << std::setw(12) << size << " bytes\n";
        }

        out << "  ---------------------------------\n"
            << "  " << data.size() << " blocks, " << total << " bytes\n\n"
            << std::flush;

        out.flags(saved);
}

__uint128_t AllocationTable::live_bytes() const {
        const std::lock_guard<std::mutex> guard(lock);

        __uint128_t total = 0;

        for (const auto &[p, size] : data)
                total += size;

        return total;
}
