#include "todo/Task.h"

#include <gtest/gtest.h>

using namespace desktoppet;

TEST(TaskStats, EmptyListIsZeroPercent)
{
    const TaskStats s = computeStats({});
    EXPECT_EQ(s.total, 0);
    EXPECT_EQ(s.percent, 0);
}

TEST(TaskStats, MatchesSpecExample)
{
    std::vector<Task> tasks(5);
    tasks[0].completed = tasks[3].completed = true;
    const TaskStats s = computeStats(tasks);
    EXPECT_EQ(s.total, 5);
    EXPECT_EQ(s.completed, 2);
    EXPECT_EQ(s.pending, 3);
    EXPECT_EQ(s.percent, 40);
}

TEST(TaskStats, RoundsToNearest)
{
    std::vector<Task> tasks(3);
    tasks[0].completed = tasks[1].completed = true;
    EXPECT_EQ(computeStats(tasks).percent, 67);
}
