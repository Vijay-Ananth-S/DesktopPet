// Tests for the five-minute rotation rules. Time is simulated, so these run
// instantly instead of waiting real minutes.
#include "pet/CharacterManager.h"

#include <gtest/gtest.h>

using namespace desktoppet;
using namespace std::chrono_literals;

namespace {
const CharacterManager::TimePoint T0{};  // arbitrary "zero" time
}

TEST(CharacterManager, DoesNotRotateBeforeInterval)
{
    CharacterManager m(5, 5min);
    m.start(T0);
    EXPECT_FALSE(m.update(T0 + 4min + 59s).has_value());
    EXPECT_EQ(m.currentIndex(), 0u);
}

TEST(CharacterManager, RotatesEveryFiveMinutesAndWrapsAround)
{
    CharacterManager m(5, 5min);
    m.start(T0);
    for (std::size_t step = 1; step <= 6; ++step) {
        auto next = m.update(T0 + step * 5min);
        ASSERT_TRUE(next.has_value()) << "step " << step;
        EXPECT_EQ(*next, step % 5);  // 1,2,3,4,0,1
    }
}

TEST(CharacterManager, NoCatchUpBurstAfterLongPause)
{
    CharacterManager m(5, 5min);
    m.start(T0);
    // PC was asleep for an hour: advance exactly one character...
    EXPECT_EQ(m.update(T0 + 60min).value(), 1u);
    // ...and the next change is a full interval later.
    EXPECT_FALSE(m.update(T0 + 60min + 1s).has_value());
    EXPECT_EQ(m.update(T0 + 65min).value(), 2u);
}

TEST(CharacterManager, ManualSelectionRestartsCountdown)
{
    CharacterManager m(5, 5min);
    m.start(T0);
    ASSERT_TRUE(m.select(3, T0 + 4min));
    EXPECT_FALSE(m.update(T0 + 5min).has_value());       // old deadline ignored
    EXPECT_EQ(m.update(T0 + 9min).value(), 4u);          // 5 min after the pick
}

TEST(CharacterManager, RejectsInvalidSelection)
{
    CharacterManager m(5, 5min);
    m.start(T0);
    EXPECT_FALSE(m.select(5, T0));
    EXPECT_EQ(m.currentIndex(), 0u);
}

TEST(CharacterManager, DisabledAutoRotateFreezesCharacter)
{
    CharacterManager m(5, 5min);
    m.start(T0);
    m.setAutoRotate(false, T0);
    EXPECT_FALSE(m.update(T0 + 30min).has_value());
    m.setAutoRotate(true, T0 + 30min);  // fresh full interval
    EXPECT_FALSE(m.update(T0 + 34min).has_value());
    EXPECT_EQ(m.update(T0 + 35min).value(), 1u);
}

TEST(CharacterManager, NextFollowsManualPolicy)
{
    CharacterManager m(5, 5min);
    m.start(T0);
    EXPECT_EQ(m.selectNext(T0 + 1min), 1u);
    EXPECT_EQ(m.timeUntilNextRotation(T0 + 1min), 5min);
}

TEST(CharacterManager, SingleCharacterNeverRotates)
{
    CharacterManager m(1, 5min);
    m.start(T0);
    EXPECT_FALSE(m.update(T0 + 10min).has_value());
}

TEST(CharacterManager, RequiresCharacters)
{
    EXPECT_THROW(CharacterManager(0, 5min), std::invalid_argument);
}
