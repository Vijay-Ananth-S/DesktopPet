#pragma once

// ReminderService.h
// -----------------
// Checks the task list every 15 seconds for "@time" reminders that are due
// (logic in ReminderScheduler) and emits reminderDue() for each one.

#include "Reminder.h"

#include <QObject>
#include <QTimer>

namespace desktoppet {

class TodoManager;

class ReminderService : public QObject {
    Q_OBJECT
public:
    explicit ReminderService(TodoManager& todo, QObject* parent = nullptr);

signals:
    void reminderDue(const QString& taskText, const QString& time);

private:
    void check();

    TodoManager& m_todo;
    ReminderScheduler m_scheduler;
    QTimer m_timer;
};

}  // namespace desktoppet
