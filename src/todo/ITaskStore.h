#pragma once

// ITaskStore.h
// ------------
// The storage "port" used by TodoManager. TodoManager only knows this tiny
// interface, not SQLite. DatabaseManager implements it for real use; unit
// tests can pass nullptr (pure in-memory) or their own fake.

#include "Task.h"

#include <vector>

namespace desktoppet {

class ITaskStore {
public:
    virtual ~ITaskStore() = default;
    virtual std::vector<Task> loadTasks() = 0;
    virtual TaskId insertTask(const Task& task) = 0;  // returns the new id
    virtual void updateTask(const Task& task) = 0;
    virtual void deleteTask(TaskId id) = 0;
};

}  // namespace desktoppet
