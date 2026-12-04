#include "Task.h"

namespace desktoppet {

TaskStats computeStats(const std::vector<Task>& tasks)
{
    TaskStats s;
    s.total = int(tasks.size());
    for (const Task& t : tasks) {
        if (t.completed) {
            ++s.completed;
        }
    }
    s.pending = s.total - s.completed;
    // Integer rounding: (a*100 + total/2) / total. Avoids divide-by-zero.
    s.percent = s.total == 0 ? 0 : (s.completed * 100 + s.total / 2) / s.total;
    return s;
}

}  // namespace desktoppet
