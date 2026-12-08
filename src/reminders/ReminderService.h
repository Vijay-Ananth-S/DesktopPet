#pragma once

// ReminderService.h
// -----------------
// Checks the task list every 15 seconds for "@time" reminders that are due
// (logic in ReminderScheduler) and emits reminderDue() for each one.

#include "Reminder.h"

#include <QObject>
#include <QStringList>
#include <QTimer>

namespace desktoppet {

class TodoManager;

class ReminderService : public QObject {
    Q_OBJECT
public:
    explicit ReminderService(TodoManager& todo, QObject* parent = nullptr);

    QStringList firedKeys() const;
    void restoreFiredKeys(const QStringList& keys);

signals:
    void reminderDue(const QString& taskText, const QString& time);
    void firedKeysChanged();   // save them, so a restart doesn't repeat a reminder

private:
    void check();

    TodoManager& m_todo;
    ReminderScheduler m_scheduler;
    QTimer m_timer;
};

}  // namespace desktoppet
