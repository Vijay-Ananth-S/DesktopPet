#pragma once

// TodoWindow.h
// ------------
// The floating To-Do panel. It shows the tasks it is given and reports what
// the user wants to change; it never edits tasks itself. That keeps all task
// rules in TodoManager / NotepadController.

#include "Task.h"

#include <QWidget>

#include <vector>

class QLabel;
class QListWidget;
class QListWidgetItem;
class QProgressBar;
class QPushButton;

namespace desktoppet {

class TodoWindow : public QWidget {
    Q_OBJECT
public:
    explicit TodoWindow(QWidget* parent = nullptr);

    void refresh(const std::vector<Task>& tasks, const TaskStats& stats);
    void setStayOnTop(bool onTop);

signals:
    void completionToggled(desktoppet::TaskId id, bool completed);
    void editRequested(desktoppet::TaskId id, const QString& text);
    void deleteRequested(desktoppet::TaskId id);
    void stayOnTopToggled(bool onTop);
    void visibilityChanged(bool visible);
    void geometryChanged();

protected:
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void onItemChanged(QListWidgetItem* item);
    void deleteSelected();
    void showItemMenu(const QPoint& pos);

    QLabel* m_counts;
    QProgressBar* m_progress;
    QListWidget* m_list;
    QPushButton* m_pin;
    QLabel* m_empty;
};

}  // namespace desktoppet
