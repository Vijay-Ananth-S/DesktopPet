#include "pet/TapCounter.h"

#include <gtest/gtest.h>

using namespace desktoppet;
using namespace std::chrono_literals;

namespace {
const TapCounter::TimePoint T0{};
}

TEST(TapCounter, SingleTapResolvesAfterPause)
{
    TapCounter c(380ms);
    EXPECT_FALSE(c.registerTap(T0));
    EXPECT_FALSE(c.poll(T0 + 100ms));
    EXPECT_EQ(c.poll(T0 + 380ms).value(), 1);
}

TEST(TapCounter, DoubleTap)
{
    TapCounter c(380ms);
    c.registerTap(T0);
    c.registerTap(T0 + 200ms);
    EXPECT_FALSE(c.poll(T0 + 400ms));  // only 200 ms since the 2nd tap
    EXPECT_EQ(c.poll(T0 + 580ms).value(), 2);
}

TEST(TapCounter, TripleTapResolvesImmediately)
{
    TapCounter c(380ms);
    c.registerTap(T0);
    c.registerTap(T0 + 150ms);
    EXPECT_EQ(c.registerTap(T0 + 300ms).value(), 3);
    EXPECT_EQ(c.pending(), 0);
}

TEST(TapCounter, SlowTapsAreSeparateGestures)
{
    TapCounter c(380ms);
    c.registerTap(T0);
    c.registerTap(T0 + 1s);  // too slow: starts again
    EXPECT_EQ(c.pending(), 1);
}
