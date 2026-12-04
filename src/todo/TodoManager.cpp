#include "TodoManager.h"

#include <algorithm>
#include <chrono>

namespace desktoppet {

TodoManager::TodoManager(ITaskStore* store)
    : m_store(store)
{
}

void TodoManager::load()
{
    m_tasks = m_store ? m_store->loadTasks() : std::vector<Task>{};
    for (const Task& t : m_tasks) {
        m_nextMemoryId = std::max(m_nextMemoryId, t.id + 1);
    }
    changed();
}

TaskId TodoManager::create(const std::string& text, int position)
{
    Task t;
    t.text = text;
    t.position = position;
    t.createdAt = t.updatedAt = nowSeconds();
    t.id = m_store ? m_store->insertTask(t) : m_nextMemoryId++;
    m_tasks.push_back(t);
    changed();
    return t.id;
}

bool TodoManager::setText(TaskId id, const std::string& text)
{
    Task* t = findMutable(id);
    if (!t || t->text == text) {
        return false;
    }
    t->text = text;
    t->updatedAt = nowSeconds();
    if (m_store) {
        m_store->updateTask(*t);
    }
    changed();
    return true;
}

bool TodoManager::setCompleted(TaskId id, bool completed)
{
    Task* t = findMutable(id);
    if (!t || t->completed == completed) {
        return false;
    }
    t->completed = completed;
    t->updatedAt = nowSeconds();
    if (m_store) {
        m_store->updateTask(*t);
    }
    changed();
    return true;
}

bool TodoManager::setPosition(TaskId id, int position)
{
    Task* t = findMutable(id);
    if (!t || t->position == position) {
        return false;
    }
    t->position = position;
    if (m_store) {
        m_store->updateTask(*t);
    }
    changed();
    return true;
}

bool TodoManager::remove(TaskId id)
{
    auto it = std::find_if(m_tasks.begin(), m_tasks.end(), [id](const Task& t) { return t.id == id; });
    if (it == m_tasks.end()) {
        return false;
    }
    m_tasks.erase(it);
    if (m_store) {
        m_store->deleteTask(id);
    }
    changed();
    return true;
}

std::optional<Task> TodoManager::find(TaskId id) const
{
    for (const Task& t : m_tasks) {
        if (t.id == id) {
            return t;
        }
    }
    return std::nullopt;
}

std::vector<Task> TodoManager::tasks() const
{
    std::vector<Task> sorted = m_tasks;
    std::stable_sort(sorted.begin(), sorted.end(),
                     [](const Task& a, const Task& b) { return a.position < b.position; });
    return sorted;
}

void TodoManager::endBatch()
{
    if (m_batchDepth > 0 && --m_batchDepth == 0 && m_dirty) {
        changed();
    }
}

Task* TodoManager::findMutable(TaskId id)
{
    for (Task& t : m_tasks) {
        if (t.id == id) {
            return &t;
        }
    }
    return nullptr;
}

void TodoManager::changed()
{
    if (m_batchDepth > 0) {
        m_dirty = true;  // notify once, when the batch ends
        return;
    }
    m_dirty = false;
    for (const Listener& l : m_listeners) {
        l();
    }
}

std::int64_t TodoManager::nowSeconds()
{
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

}  // namespace desktoppet
