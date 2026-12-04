#pragma once

// TodoManager.h
// -------------
// The single source of truth for tasks while the app runs. Every change goes
// through here, is written to the store immediately, and then listeners (the
// To-Do panel) are told to refresh.
//
// Batching: the notepad may create/update/delete several tasks for one edit.
// Wrap those in beginBatch()/endBatch() so listeners refresh only once.

#include "ITaskStore.h"
#include "Task.h"

#include <functional>
#include <optional>
#include <vector>

namespace desktoppet {

class TodoManager {
public:
    using Listener = std::function<void()>;

    explicit TodoManager(ITaskStore* store = nullptr);

    void load();  // read all tasks from the store

    TaskId create(const std::string& text, int position);
    bool setText(TaskId id, const std::string& text);
    bool setCompleted(TaskId id, bool completed);
    bool setPosition(TaskId id, int position);
    bool remove(TaskId id);

    std::optional<Task> find(TaskId id) const;
    std::vector<Task> tasks() const;  // sorted by position
    TaskStats stats() const { return computeStats(m_tasks); }

    void addListener(Listener listener) { m_listeners.push_back(std::move(listener)); }
    void beginBatch() { ++m_batchDepth; }
    void endBatch();

private:
    Task* findMutable(TaskId id);
    void changed();
    static std::int64_t nowSeconds();

    ITaskStore* m_store;
    std::vector<Task> m_tasks;
    std::vector<Listener> m_listeners;
    TaskId m_nextMemoryId = 1;
    int m_batchDepth = 0;
    bool m_dirty = false;
};

}  // namespace desktoppet
