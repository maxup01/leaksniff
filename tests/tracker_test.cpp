#include "hook_guard.hpp"
#include "tracker.hpp"
#include <cerrno>
#include <cstdint>
#include <gtest/gtest.h>

/* The hooks never dereference what they are handed, so fake addresses keep
 * these tests free of real allocations. The table and the counters are
 * process-wide, so every test uses its own address and compares counter
 * deltas rather than absolute values. */
static void *fake_pointer(uintptr_t address) {
        return reinterpret_cast<void *>(address);
}

TEST(TrackerTest, AfterMallocRecordsTheBlock) {
        void *const p = fake_pointer(0x10100);
        const __uint64_t before = how_many_malloc_allocations.load();

        after_malloc(p, 100);

        EXPECT_EQ(how_many_malloc_allocations.load(), before + 1);
        ASSERT_TRUE(allocation_table().exist(p));
        EXPECT_EQ(allocation_table().remove(p), 100u);
}

TEST(TrackerTest, AfterMallocIgnoresAFailedAllocation) {
        const __uint64_t before = how_many_malloc_allocations.load();

        after_malloc(nullptr, 100);

        EXPECT_EQ(how_many_malloc_allocations.load(), before);
}

/* calloc takes a count and an element size; the table stores their product. */
TEST(TrackerTest, AfterCallocRecordsCountTimesSize) {
        void *const p = fake_pointer(0x10200);
        const __uint64_t before = how_many_calloc_allocations.load();

        after_calloc(p, 4, 25);

        EXPECT_EQ(how_many_calloc_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 100u);
}

TEST(TrackerTest, AfterCallocIgnoresAFailedAllocation) {
        const __uint64_t before = how_many_calloc_allocations.load();

        after_calloc(nullptr, 4, 25);

        EXPECT_EQ(how_many_calloc_allocations.load(), before);
}

TEST(TrackerTest, AfterReallocRecordsTheBlock) {
        void *const p = fake_pointer(0x10300);
        const __uint64_t before = how_many_realloc_allocations.load();

        after_realloc(p, 256);

        EXPECT_EQ(how_many_realloc_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 256u);
}

TEST(TrackerTest, AfterReallocIgnoresAFailedAllocation) {
        const __uint64_t before = how_many_realloc_allocations.load();

        after_realloc(nullptr, 256);

        EXPECT_EQ(how_many_realloc_allocations.load(), before);
}

TEST(TrackerTest, AfterAlignedAllocRecordsTheBlock) {
        void *const p = fake_pointer(0x10400);
        const __uint64_t before = how_many_aligned_alloc_allocations.load();

        after_aligned_alloc(p, 64);

        EXPECT_EQ(how_many_aligned_alloc_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 64u);
}

TEST(TrackerTest, AfterVallocRecordsTheBlock) {
        void *const p = fake_pointer(0x10500);
        const __uint64_t before = how_many_valloc_allocations.load();

        after_valloc(p, 4096);

        EXPECT_EQ(how_many_valloc_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 4096u);
}

/* posix_memalign reports success through its return value and hands back the
 * pointer through an out parameter, so the hook records *out, not out. */
TEST(TrackerTest, AfterPosixMemalignRecordsThePointerItWasGiven) {
        void *out = fake_pointer(0x10700);
        const __uint64_t before = how_many_posix_memalign_allocations.load();

        after_posix_memalign(0, &out, 128);

        EXPECT_EQ(how_many_posix_memalign_allocations.load(), before + 1);
        ASSERT_TRUE(allocation_table().exist(fake_pointer(0x10700)));
        EXPECT_EQ(allocation_table().remove(fake_pointer(0x10700)), 128u);
}

TEST(TrackerTest, AfterPosixMemalignIgnoresAnError) {
        void *out = fake_pointer(0x10800);
        const __uint64_t before = how_many_posix_memalign_allocations.load();

        after_posix_memalign(EINVAL, &out, 128);

        EXPECT_EQ(how_many_posix_memalign_allocations.load(), before);
        EXPECT_FALSE(allocation_table().exist(fake_pointer(0x10800)));
}

TEST(TrackerTest, AfterPosixMemalignIgnoresAnUnwrittenOutParameter) {
        void *out = nullptr;
        const __uint64_t before = how_many_posix_memalign_allocations.load();

        after_posix_memalign(0, &out, 128);
        after_posix_memalign(0, nullptr, 128);

        EXPECT_EQ(how_many_posix_memalign_allocations.load(), before);
}

TEST(TrackerTest, BeforeFreeForgetsTheBlock) {
        void *const p = fake_pointer(0x10900);
        const __uint64_t before = how_many_free.load();

        after_malloc(p, 100);
        ASSERT_TRUE(allocation_table().exist(p));

        before_free(p);

        EXPECT_EQ(how_many_free.load(), before + 1);
        EXPECT_FALSE(allocation_table().exist(p));
}

TEST(TrackerTest, BeforeFreeIgnoresNull) {
        const __uint64_t before = how_many_free.load();

        before_free(nullptr);

        EXPECT_EQ(how_many_free.load(), before);
}

/* A block allocated before the detector was injected still reaches free_stub.
 * It counts as a free, and the table simply has nothing to drop. */
TEST(TrackerTest, BeforeFreeStillCountsAnUntrackedPointer) {
        void *const p = fake_pointer(0x10a00);
        const __uint64_t before = how_many_free.load();
        const __uint64_t blocks_before = allocation_table().live_blocks();

        before_free(p);

        EXPECT_EQ(how_many_free.load(), before + 1);
        EXPECT_EQ(allocation_table().live_blocks(), blocks_before);
}

TEST(TrackerTest, BalancedAllocationsAndFreesLeaveNothingBehind) {
        const __uint64_t blocks_before = allocation_table().live_blocks();

        for (uintptr_t i = 0; i < 50; i++)
                after_malloc(fake_pointer(0x20000 + i * 0x10), 8);

        ASSERT_EQ(allocation_table().live_blocks(), blocks_before + 50);

        for (uintptr_t i = 0; i < 50; i++)
                before_free(fake_pointer(0x20000 + i * 0x10));

        EXPECT_EQ(allocation_table().live_blocks(), blocks_before);
}

/* The re-entrancy contract: a hook entered from inside another hook is the
 * detector's own bookkeeping, and must record nothing at all. */
TEST(TrackerTest, NestedCallRecordsNothing) {
        void *const p = fake_pointer(0x10b00);
        const HookGuard outer;

        ASSERT_FALSE(outer.reentered);

        const __uint64_t before = how_many_malloc_allocations.load();

        after_malloc(p, 100);

        EXPECT_EQ(how_many_malloc_allocations.load(), before);
        EXPECT_FALSE(allocation_table().exist(p));
}

TEST(TrackerTest, NestedBeforeFreeRecordsNothing) {
        void *const p = fake_pointer(0x10c00);

        after_malloc(p, 100);
        ASSERT_TRUE(allocation_table().exist(p));

        {
                const HookGuard outer;
                const __uint64_t before = how_many_free.load();

                before_free(p);

                EXPECT_EQ(how_many_free.load(), before);
                EXPECT_TRUE(allocation_table().exist(p));
        }

        before_free(p);

        EXPECT_FALSE(allocation_table().exist(p));
}

#if defined(__APPLE__)

TEST(TrackerTest, AfterReallocfRecordsTheBlock) {
        void *const p = fake_pointer(0x10600);
        const __uint64_t before = how_many_reallocf_allocations.load();

        after_reallocf(p, 32);

        EXPECT_EQ(how_many_reallocf_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 32u);
}

#elif defined(__linux__)

TEST(TrackerTest, AfterMemalignRecordsTheBlock) {
        void *const p = fake_pointer(0x10d00);
        const __uint64_t before = how_many_memalign_allocations.load();

        after_memalign(p, 256);

        EXPECT_EQ(how_many_memalign_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 256u);
}

TEST(TrackerTest, AfterMemalignIgnoresAFailedAllocation) {
        const __uint64_t before = how_many_memalign_allocations.load();

        after_memalign(nullptr, 256);

        EXPECT_EQ(how_many_memalign_allocations.load(), before);
}

TEST(TrackerTest, AfterPvallocRecordsTheBlock) {
        void *const p = fake_pointer(0x10e00);
        const __uint64_t before = how_many_pvalloc_allocations.load();

        after_pvalloc(p, 4096);

        EXPECT_EQ(how_many_pvalloc_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 4096u);
}

TEST(TrackerTest, AfterPvallocIgnoresAFailedAllocation) {
        const __uint64_t before = how_many_pvalloc_allocations.load();

        after_pvalloc(nullptr, 4096);

        EXPECT_EQ(how_many_pvalloc_allocations.load(), before);
}

/* reallocarray takes a count and an element size like calloc; the table
 * stores their product. */
TEST(TrackerTest, AfterReallocarrayRecordsTheBlock) {
        void *const p = fake_pointer(0x10f00);
        const __uint64_t before = how_many_reallocarray_allocations.load();

        after_reallocarray(p, 8, 16);

        EXPECT_EQ(how_many_reallocarray_allocations.load(), before + 1);
        EXPECT_EQ(allocation_table().remove(p), 128u);
}

TEST(TrackerTest, AfterReallocarrayIgnoresAFailedAllocation) {
        const __uint64_t before = how_many_reallocarray_allocations.load();

        after_reallocarray(nullptr, 8, 16);

        EXPECT_EQ(how_many_reallocarray_allocations.load(), before);
}

#endif
