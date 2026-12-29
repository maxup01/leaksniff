#include "hook_guard.hpp"
#include <gtest/gtest.h>
#include <thread>

static bool guarded_call() {
        const HookGuard guard;

        return guard.reentered;
}

TEST(HookGuardTest, OutermostGuardIsNotReentered) {
        const HookGuard guard;

        EXPECT_FALSE(guard.reentered);
}

TEST(HookGuardTest, NestedGuardIsReentered) {
        const HookGuard outer;
        const HookGuard inner;

        EXPECT_FALSE(outer.reentered);
        EXPECT_TRUE(inner.reentered);
}

TEST(HookGuardTest, NestingGoesArbitrarilyDeep) {
        const HookGuard first;
        const HookGuard second;
        const HookGuard third;

        EXPECT_FALSE(first.reentered);
        EXPECT_TRUE(second.reentered);
        EXPECT_TRUE(third.reentered);
}

TEST(HookGuardTest, OutermostGuardClearsTheFlagOnDestruction) {
        {
                const HookGuard guard;

                ASSERT_FALSE(guard.reentered);
        }

        const HookGuard guard;

        EXPECT_FALSE(guard.reentered);
}

TEST(HookGuardTest, NestedGuardLeavesTheFlagSetForTheOuterOne) {
        const HookGuard outer;

        {
                const HookGuard inner;

                ASSERT_TRUE(inner.reentered);
        }

        const HookGuard after_inner;

        EXPECT_TRUE(after_inner.reentered);
}

TEST(HookGuardTest, SequentialGuardsAreEachOutermost) {
        for (int i = 0; i < 3; i++) {
                const HookGuard guard;

                EXPECT_FALSE(guard.reentered);
        }
}

TEST(HookGuardTest, FlagIsClearedWhenTheScopeReturnsEarly) {
        EXPECT_FALSE(guarded_call());
        EXPECT_FALSE(guarded_call());
}

TEST(HookGuardTest, FlagIsPerThread) {
        const HookGuard guard;

        ASSERT_FALSE(guard.reentered);

        bool reentered_on_worker = true;

        std::thread worker([&reentered_on_worker] {
                const HookGuard other_thread_guard;

                reentered_on_worker = other_thread_guard.reentered;
        });

        worker.join();

        EXPECT_FALSE(reentered_on_worker);
}

TEST(HookGuardTest, WorkerThreadNestingIsIndependentOfTheMainThread) {
        bool nested_on_worker = false;

        std::thread worker([&nested_on_worker] {
                const HookGuard outer;
                const HookGuard inner;

                nested_on_worker = !outer.reentered && inner.reentered;
        });

        worker.join();

        EXPECT_TRUE(nested_on_worker);
}
