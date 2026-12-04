// The notepad -> To-Do synchronisation rules from the spec, one test each.
#include "notepad/LineTaskSync.h"

#include <gtest/gtest.h>

#include <map>

using namespace desktoppet;

namespace {

// Small helper that behaves like NotepadController: applies a sync result to
// an in-memory "task table" and hands out ids for new tasks.
struct Harness {
    std::vector<LineEntry> entries;
    std::map<TaskId, std::string> tasks;
    TaskId nextId = 1;
    SyncResult last;

    void type(const std::string& text)
    {
        last = LineTaskSync::sync(entries, LineTaskSync::extractTasks(text));
        for (TaskId id : last.removed) tasks.erase(id);
        for (auto& [id, t] : last.updated) tasks[id] = t;
        for (std::size_t i : last.created) {
            last.entries[i].taskId = nextId;
            tasks[nextId++] = last.entries[i].text;
        }
        entries = last.entries;
    }
    TaskId idAt(std::size_t i) const { return entries.at(i).taskId; }
};

}  // namespace

TEST(LineTaskSync, ExtractIgnoresBlankLinesAndTrims)
{
    const auto t = LineTaskSync::extractTasks("  one \n\n\t\ntwo\r\n   ");
    ASSERT_EQ(t.size(), 2u);
    EXPECT_EQ(t[0], "one");
    EXPECT_EQ(t[1], "two");
}

TEST(LineTaskSync, NewLinesCreateTasks)
{
    Harness h;
    h.type("Buy milk\nCall mum");
    EXPECT_EQ(h.last.created.size(), 2u);
    EXPECT_EQ(h.tasks.size(), 2u);
}

TEST(LineTaskSync, RepeatedSyncCreatesNoDuplicates)
{
    Harness h;
    h.type("Buy milk\nCall mum");
    h.type("Buy milk\nCall mum");
    h.type("Buy milk\nCall mum\n");
    EXPECT_FALSE(h.last.hasChanges());
    EXPECT_EQ(h.tasks.size(), 2u);
}

TEST(LineTaskSync, EditingALineUpdatesSameTask)
{
    Harness h;
    h.type("Buy milk\nCall mum");
    const TaskId milk = h.idAt(0);
    h.type("Buy oat milk\nCall mum");
    ASSERT_EQ(h.last.updated.size(), 1u);
    EXPECT_EQ(h.last.updated[0].first, milk);
    EXPECT_EQ(h.tasks[milk], "Buy oat milk");
    EXPECT_TRUE(h.last.created.empty());
}

TEST(LineTaskSync, DeletingALineRemovesItsTask)
{
    Harness h;
    h.type("a\nb\nc");
    const TaskId b = h.idAt(1);
    h.type("a\nc");
    ASSERT_EQ(h.last.removed.size(), 1u);
    EXPECT_EQ(h.last.removed[0], b);
    EXPECT_EQ(h.tasks.size(), 2u);
}

TEST(LineTaskSync, InsertingInTheMiddleKeepsOtherIds)
{
    Harness h;
    h.type("a\nc");
    const TaskId a = h.idAt(0), c = h.idAt(1);
    h.type("a\nb\nc");
    EXPECT_EQ(h.idAt(0), a);
    EXPECT_EQ(h.idAt(2), c);
    EXPECT_EQ(h.last.created.size(), 1u);
    EXPECT_TRUE(h.last.updated.empty());
}

TEST(LineTaskSync, DuplicateLinesAreSeparateTasks)
{
    Harness h;
    h.type("water plants\nwater plants");
    EXPECT_EQ(h.tasks.size(), 2u);
    h.type("water plants");
    EXPECT_EQ(h.tasks.size(), 1u);
}

TEST(LineTaskSync, BlankLinesDoNotAffectMapping)
{
    Harness h;
    h.type("a\nb");
    const TaskId b = h.idAt(1);
    h.type("a\n\n\nb");
    EXPECT_FALSE(h.last.hasChanges());
    EXPECT_EQ(h.idAt(1), b);
}

TEST(LineTaskSync, ClearingEverythingRemovesAll)
{
    Harness h;
    h.type("a\nb\nc");
    h.type("");
    EXPECT_EQ(h.last.removed.size(), 3u);
    EXPECT_TRUE(h.tasks.empty());
}

TEST(LineTaskSync, ReplaceAndRemoveTaskLineSkipBlankLines)
{
    const std::string text = "a\n\nb\nc";
    EXPECT_EQ(LineTaskSync::replaceTaskLine(text, 1, "B"), "a\n\nB\nc");
    EXPECT_EQ(LineTaskSync::removeTaskLine(text, 2), "a\n\nb");
    EXPECT_EQ(LineTaskSync::replaceTaskLine(text, 9, "x"), text);  // out of range: unchanged
}
