#include "allocation_table.hpp"
#include <cstdint>
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

/* The table never dereferences what it stores, so fake addresses keep the
 * tests free of real allocations and make print_leaks() output predictable. */
static void *fake_pointer(uintptr_t address) {
        return reinterpret_cast<void *>(address);
}

static bool contains(const std::string &text, const std::string &fragment) {
        return text.find(fragment) != std::string::npos;
}

/* live_bytes() returns __uint128_t, which has no operator<<, so gtest cannot
 * print it on failure. Narrowing keeps the assertions readable. */
static __uint64_t live_bytes_of(const AllocationTable &table) {
        return static_cast<__uint64_t>(table.live_bytes());
}

TEST(AllocationTableTest, StartsEmpty) {
        const AllocationTable table;

        EXPECT_EQ(table.live_blocks(), 0u);
        EXPECT_EQ(live_bytes_of(table), 0u);
        EXPECT_FALSE(table.exist(fake_pointer(0x1000)));
}

TEST(AllocationTableTest, InsertThenRemoveReturnsTheRecordedSize) {
        AllocationTable table;

        table.insert(fake_pointer(0x1000), 100);

        EXPECT_EQ(table.remove(fake_pointer(0x1000)), 100u);
}

TEST(AllocationTableTest, RemoveForgetsTheBlock) {
        AllocationTable table;

        table.insert(fake_pointer(0x1000), 100);
        table.remove(fake_pointer(0x1000));

        EXPECT_FALSE(table.exist(fake_pointer(0x1000)));
        EXPECT_EQ(table.live_blocks(), 0u);
        EXPECT_EQ(live_bytes_of(table), 0u);
}

TEST(AllocationTableTest, RemoveOfUntrackedPointerReturnsZero) {
        AllocationTable table;

        table.insert(fake_pointer(0x1000), 100);

        EXPECT_EQ(table.remove(fake_pointer(0x2000)), 0u);
        EXPECT_EQ(table.live_blocks(), 1u);
        EXPECT_EQ(live_bytes_of(table), 100u);
}

TEST(AllocationTableTest, RemoveTwiceReturnsZeroTheSecondTime) {
        AllocationTable table;

        table.insert(fake_pointer(0x1000), 100);

        ASSERT_EQ(table.remove(fake_pointer(0x1000)), 100u);
        EXPECT_EQ(table.remove(fake_pointer(0x1000)), 0u);
}

TEST(AllocationTableTest, InsertingTheSamePointerTwiceOverwrites) {
        AllocationTable table;

        table.insert(fake_pointer(0x1000), 100);
        table.insert(fake_pointer(0x1000), 200);

        EXPECT_EQ(table.live_blocks(), 1u);
        EXPECT_EQ(live_bytes_of(table), 200u);
        EXPECT_EQ(table.remove(fake_pointer(0x1000)), 200u);
}

TEST(AllocationTableTest, ExistReflectsInsertAndRemove) {
        AllocationTable table;

        EXPECT_FALSE(table.exist(fake_pointer(0x1000)));

        table.insert(fake_pointer(0x1000), 100);

        EXPECT_TRUE(table.exist(fake_pointer(0x1000)));
        EXPECT_FALSE(table.exist(fake_pointer(0x2000)));

        table.remove(fake_pointer(0x1000));

        EXPECT_FALSE(table.exist(fake_pointer(0x1000)));
}

TEST(AllocationTableTest, CountsFollowAMixedSequence) {
        AllocationTable table;

        table.insert(fake_pointer(0x1000), 10);
        table.insert(fake_pointer(0x2000), 20);
        table.insert(fake_pointer(0x3000), 30);

        ASSERT_EQ(table.live_blocks(), 3u);
        ASSERT_EQ(live_bytes_of(table), 60u);

        table.remove(fake_pointer(0x2000));

        EXPECT_EQ(table.live_blocks(), 2u);
        EXPECT_EQ(live_bytes_of(table), 40u);

        table.insert(fake_pointer(0x4000), 5);

        EXPECT_EQ(table.live_blocks(), 3u);
        EXPECT_EQ(live_bytes_of(table), 45u);
}

TEST(AllocationTableTest, ZeroSizeBlockIsTrackedButRemoveStillReturnsZero) {
        AllocationTable table;

        table.insert(fake_pointer(0x1000), 0);

        EXPECT_TRUE(table.exist(fake_pointer(0x1000)));
        EXPECT_EQ(table.live_blocks(), 1u);
        EXPECT_EQ(live_bytes_of(table), 0u);
        EXPECT_EQ(table.remove(fake_pointer(0x1000)), 0u);
}

TEST(AllocationTableTest, PrintLeaksSaysNothingLeakedWhenEmpty) {
        const AllocationTable table;
        std::ostringstream out;

        table.print_leaks(out);

        EXPECT_TRUE(contains(out.str(), "no leaks"));
}

TEST(AllocationTableTest, PrintLeaksListsEveryBlockWithItsSize) {
        AllocationTable table;
        std::ostringstream out;

        table.insert(fake_pointer(0x1000), 10);
        table.insert(fake_pointer(0x2000), 4096);

        table.print_leaks(out);

        const std::string text = out.str();

        EXPECT_TRUE(contains(text, "0x1000"));
        EXPECT_TRUE(contains(text, "10"));
        EXPECT_TRUE(contains(text, "0x2000"));
        EXPECT_TRUE(contains(text, "4096"));
}

TEST(AllocationTableTest, PrintLeaksReportsBlockCountAndByteTotal) {
        AllocationTable table;
        std::ostringstream out;

        table.insert(fake_pointer(0x1000), 10);
        table.insert(fake_pointer(0x2000), 4096);

        table.print_leaks(out);

        EXPECT_TRUE(contains(out.str(), "2 blocks, 4106 bytes"));
}

/* setw and left are sticky, so the method must hand the stream back in the
 * state it was given. */
TEST(AllocationTableTest, PrintLeaksRestoresStreamFormatFlags) {
        AllocationTable table;
        std::ostringstream out;

        table.insert(fake_pointer(0x1000), 10);

        out << std::left;

        const std::ios_base::fmtflags before = out.flags();

        table.print_leaks(out);

        EXPECT_EQ(out.flags(), before);
}

/* Weak as a race detector on its own — build this target with
 * -fsanitize=thread to get real coverage of the locking. */
TEST(AllocationTableTest, ConcurrentInsertsAreAllRecorded) {
        AllocationTable table;

        const int thread_count = 4;
        const int per_thread = 250;

        std::vector<std::thread> workers;

        for (int t = 0; t < thread_count; t++) {
                workers.emplace_back([&table, t, per_thread] {
                        for (int i = 0; i < per_thread; i++) {
                                const uintptr_t address =
                                    0x10000 + (t * per_thread + i) * 0x10;

                                table.insert(fake_pointer(address), 8);
                        }
                });
        }

        for (std::thread &worker : workers)
                worker.join();

        EXPECT_EQ(table.live_blocks(),
                  static_cast<__uint64_t>(thread_count * per_thread));
        EXPECT_EQ(live_bytes_of(table),
                  static_cast<__uint64_t>(thread_count * per_thread * 8));
}

TEST(AllocationTableTest, ConcurrentRemovesEmptyTheTable) {
        AllocationTable table;

        const int thread_count = 4;
        const int per_thread = 250;

        for (int i = 0; i < thread_count * per_thread; i++)
                table.insert(fake_pointer(0x10000 + i * 0x10), 8);

        ASSERT_EQ(table.live_blocks(),
                  static_cast<__uint64_t>(thread_count * per_thread));

        std::vector<std::thread> workers;

        for (int t = 0; t < thread_count; t++) {
                workers.emplace_back([&table, t, per_thread] {
                        for (int i = 0; i < per_thread; i++) {
                                const uintptr_t address =
                                    0x10000 + (t * per_thread + i) * 0x10;

                                EXPECT_EQ(table.remove(fake_pointer(address)),
                                          8u);
                        }
                });
        }

        for (std::thread &worker : workers)
                worker.join();

        EXPECT_EQ(table.live_blocks(), 0u);
        EXPECT_EQ(live_bytes_of(table), 0u);
}

/* allocation_table() hands out one table for the whole process, so every call
 * has to name the same object rather than build a new one. */
TEST(AllocationTableTest, AccessorReturnsTheSameObjectEveryCall) {
        AllocationTable &first = allocation_table();
        AllocationTable &second = allocation_table();

        EXPECT_EQ(&first, &second);
}
