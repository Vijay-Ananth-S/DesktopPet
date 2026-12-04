#pragma once

// Task.h
// ------
// A single To-Do item. Plain data, no Qt, so it can be stored, tested and
// passed between modules freely.

#include <cstdint>
#include <string>
#include <vector>

namespace desktoppet {

using TaskId = std::int64_t;  // SQLite row id; 0 means "not saved yet"

struct Task {
    TaskId id = 0;
    std::string text;
    bool completed = false;
    int position = 0;            // order in the notepad (0 = first non-empty line)
    std::int64_t createdAt = 0;  // unix seconds
    std::int64_t updatedAt = 0;
};

struct TaskStats {
    int total = 0;
    int completed = 0;
    int pending = 0;
    int percent = 0;  // completed / total, rounded to nearest whole percent
};

TaskStats computeStats(const std::vector<Task>& tasks);

}  // namespace desktoppet
