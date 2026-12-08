#pragma once

// TodoWindow.h
// ------------
// The floating To-Do panel: a modern rounded card showing stats chips, a
// progress bar and the task list. It shows the tasks it is given and reports
// what the user wants to change; it never edits tasks itself. That keeps all
// task rules in TodoManager / NotepadController.

#include "Task.h"
#include "ui/FloatingCard.h"

#include <vector>

class QLabel;
class QListWidget;
class QListWidgetItem;
class QProgressBar;
class QPushButton;

namespace desktoppet {

class TodoWindow : public FloatingCard {
    Q_OBJECT
public:
    explicit TodoWindow(QWidget* parent = nullptr);

    void refresh(const std::vector<Task>& tasks, const TaskStats& stats);

signals:
    void completionToggled(desktoppet::TaskId id, bool completed);
    void editRequested(desktoppet::TaskId id, const QString& text);
    void deleteRequested(desktoppet::TaskId id);
    void clearCompletedRequested();

private:
    void onItemChanged(QListWidgetItem* item);
    void deleteSelected();
    void showItemMenu(const QPoint& pos);
    QLabel* makeChip(const QString& caption);
    void rebuildList();

    enum class Filter { All, Active, Done };
    Filter m_filter = Filter::All;
    std::vector<Task> m_tasks;   // last tasks received, before filtering
    QPushButton* m_clearDone;
    QList<QPushButton*> m_filterButtons;

    QLabel* m_total;
    QLabel* m_done;
    QLabel* m_pending;
    QLabel* m_percent;
    QProgressBar* m_progress;
    QListWidget* m_list;
    QLabel* m_empty;
};

}  // namespace desktoppet
