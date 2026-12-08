#include "pet/IdleTracker.h"

#include <gtest/gtest.h>

using namespace desktoppet;
using namespace std::chrono_literals;
using E = IdleTracker::Event;

TEST(IdleTracker, BecomesIdleThenReturns)
{
    IdleTracker t(10min);
    const IdleTracker::TimePoint T0{};
    EXPECT_EQ(t.update(100, 100, T0), E::None);
    EXPECT_EQ(t.update(100, 100, T0 + 9min), E::None);
    EXPECT_EQ(t.update(101, 100, T0 + 9min + 30s), E::None);   // tiny jitter ignored
    EXPECT_EQ(t.update(100, 100, T0 + 10min), E::BecameIdle);
    EXPECT_EQ(t.update(100, 100, T0 + 20min), E::None);        // reported once
    EXPECT_EQ(t.update(300, 200, T0 + 21min), E::Returned);
    EXPECT_FALSE(t.isIdle());
}

TEST(IdleTracker, ZeroDisables)
{
    IdleTracker t(0ms);
    const IdleTracker::TimePoint T0{};
    t.update(0, 0, T0);
    EXPECT_EQ(t.update(0, 0, T0 + 10h), E::None);
}
