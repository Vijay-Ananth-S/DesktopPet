#pragma once

// LineTaskSync.h
// --------------
// The heart of "notepad text -> To-Do tasks". Pure C++, no Qt.
//
// Rule (v1): every non-empty line is one task. We remember, for each
// non-empty line, which task it belongs to (a LineEntry). When the text
// changes we compare the OLD list of lines with the NEW list:
//
//   1. Find lines that are unchanged, using a Longest Common Subsequence
//      (LCS) - the same idea `git diff` uses. Those keep their task ids.
//   2. Between two unchanged lines there may be a "gap": some old lines
//      vanished and some new lines appeared. We pair them up in order:
//        old "Buy milk" + new "Buy oat milk"  -> UPDATE (same task, new text)
//      Extra new lines are CREATED, extra old lines are REMOVED.
//
// Because ids follow lines, editing a line keeps its completed status, and
// running sync twice on the same text produces no changes (no duplicates).
//
// Future task formats (e.g. "- [ ] item", "#tag") can be added by changing
// extractTasks() only; the diff logic stays the same.

#include "todo/Task.h"

#include <string>
#include <utility>
#include <vector>

namespace desktoppet {

struct LineEntry {
    std::string text;
    TaskId taskId = 0;  // 0 = new line, task not created yet
};

struct SyncResult {
    std::vector<LineEntry> entries;                         // new state, one per task line
    std::vector<std::size_t> created;                       // indices in `entries` needing a new task
    std::vector<std::pair<TaskId, std::string>> updated;    // (task, new text)
    std::vector<TaskId> removed;

    bool hasChanges() const { return !created.empty() || !updated.empty() || !removed.empty(); }
};

class LineTaskSync {
public:
    // Split text into task strings: trimmed, non-empty lines.
    static std::vector<std::string> extractTasks(const std::string& text);

    static SyncResult sync(const std::vector<LineEntry>& previous,
                           const std::vector<std::string>& lines);

    // Helpers for edits that start in the To-Do panel. `taskIndex` counts only
    // non-empty lines (the same numbering as entries).
    static std::string replaceTaskLine(const std::string& text, std::size_t taskIndex,
                                       const std::string& newText);
    static std::string removeTaskLine(const std::string& text, std::size_t taskIndex);
};

}  // namespace desktoppet
