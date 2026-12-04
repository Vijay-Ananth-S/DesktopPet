#include "todo/TodoManager.h"

#include <gtest/gtest.h>

using namespace desktoppet;

TEST(TodoManager, CreateCompleteEditDelete)
{
    TodoManager m;
    const TaskId a = m.create("Buy milk", 0);
    const TaskId b = m.create("Call mum", 1);
    EXPECT_NE(a, b);
    EXPECT_TRUE(m.setCompleted(a, true));
    EXPECT_TRUE(m.setText(b, "Call mum tonight"));
    EXPECT_EQ(m.find(b)->text, "Call mum tonight");
    EXPECT_EQ(m.stats().completed, 1);
    EXPECT_TRUE(m.remove(a));
    EXPECT_FALSE(m.find(a).has_value());
    EXPECT_EQ(m.stats().total, 1);
}

TEST(TodoManager, BatchNotifiesOnce)
{
    TodoManager m;
    int notifications = 0;
    m.addListener([&] { ++notifications; });
    m.beginBatch();
    m.create("a", 0);
    m.create("b", 1);
    m.create("c", 2);
    EXPECT_EQ(notifications, 0);
    m.endBatch();
    EXPECT_EQ(notifications, 1);
}

TEST(TodoManager, TasksSortedByPosition)
{
    TodoManager m;
    const TaskId a = m.create("a", 0);
    m.create("b", 1);
    m.setPosition(a, 5);
    const auto tasks = m.tasks();
    EXPECT_EQ(tasks.front().text, "b");
    EXPECT_EQ(tasks.back().text, "a");
}

TEST(TodoManager, NoChangeReturnsFalse)
{
    TodoManager m;
    const TaskId a = m.create("a", 0);
    EXPECT_FALSE(m.setText(a, "a"));
    EXPECT_FALSE(m.setCompleted(a, false));
    EXPECT_FALSE(m.setText(999, "x"));
}
