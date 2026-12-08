#include "reminders/Reminder.h"

#include <gtest/gtest.h>

using namespace desktoppet;

TEST(ReminderParser, ParsesCommonFormats)
{
    EXPECT_EQ(ReminderParser::parse("Call mum @18:30"), (TimeOfDay{18, 30}));
    EXPECT_EQ(ReminderParser::parse("Stand-up @9:15 sharp"), (TimeOfDay{9, 15}));
    EXPECT_EQ(ReminderParser::parse("Pay rent @7pm"), (TimeOfDay{19, 0}));
    EXPECT_EQ(ReminderParser::parse("Coffee @10.30am"), (TimeOfDay{10, 30}));
    EXPECT_EQ(ReminderParser::parse("Lunch @12 pm"), (TimeOfDay{12, 0}));
    EXPECT_EQ(ReminderParser::parse("Night @12am"), (TimeOfDay{0, 0}));
    EXPECT_EQ(ReminderParser::parse("@14"), (TimeOfDay{14, 0}));
}

TEST(ReminderParser, RejectsNonTimes)
{
    EXPECT_FALSE(ReminderParser::parse("Buy milk"));
    EXPECT_FALSE(ReminderParser::parse("email me@10.com"));   // e-mail-like
    EXPECT_FALSE(ReminderParser::parse("@25:00"));
    EXPECT_FALSE(ReminderParser::parse("@10:7"));
    EXPECT_FALSE(ReminderParser::parse("@13pm"));
    EXPECT_FALSE(ReminderParser::parse("@team sync"));
    EXPECT_FALSE(ReminderParser::parse("@10:30x"));
}

TEST(ReminderParser, Format)
{
    EXPECT_EQ(ReminderParser::format({9, 5}), "09:05");
}

namespace {
Task task(TaskId id, const std::string& text, bool done = false)
{
    Task t;
    t.id = id;
    t.text = text;
    t.completed = done;
    return t;
}
}  // namespace

TEST(ReminderScheduler, FiresOnceAtTheRightTime)
{
    ReminderScheduler s;
    const std::vector<Task> tasks{task(1, "Call mum @18:30"), task(2, "No reminder")};
    EXPECT_TRUE(s.check(tasks, 1, 18 * 60 + 29).empty());
    auto due = s.check(tasks, 1, 18 * 60 + 30);
    ASSERT_EQ(due.size(), 1u);
    EXPECT_EQ(due[0].taskId, 1);
    EXPECT_TRUE(s.check(tasks, 1, 18 * 60 + 31).empty());  // not again
    EXPECT_EQ(s.check(tasks, 2, 18 * 60 + 30).size(), 1u);  // next day: again
}

TEST(ReminderScheduler, SkipsCompletedAndStaleReminders)
{
    ReminderScheduler s;
    EXPECT_TRUE(s.check({task(1, "Done @9:00", true)}, 1, 9 * 60).empty());
    // App started at 15:00: the 9:00 reminder is too old to show.
    EXPECT_TRUE(s.check({task(2, "Morning @9:00")}, 1, 15 * 60).empty());
    // Within the grace period it still fires.
    EXPECT_EQ(s.check({task(3, "Soon @15:00")}, 1, 15 * 60 + 2).size(), 1u);
}

TEST(ReminderScheduler, FiredRemindersSurviveRestart)
{
    ReminderScheduler first;
    ASSERT_EQ(first.check({task(1, "X @10:00")}, 20261208, 600).size(), 1u);
    ReminderScheduler afterRestart;
    afterRestart.restoreFiredKeys(first.firedKeys());
    EXPECT_TRUE(afterRestart.check({task(1, "X @10:00")}, 20261208, 601).empty());
}

TEST(ReminderScheduler, ChangedTimeIsANewReminder)
{
    ReminderScheduler s;
    EXPECT_EQ(s.check({task(1, "X @10:00")}, 1, 600).size(), 1u);
    EXPECT_EQ(s.check({task(1, "X @10:05")}, 1, 605).size(), 1u);
}
