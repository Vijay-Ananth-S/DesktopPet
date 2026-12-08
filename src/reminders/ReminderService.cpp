#include "ReminderService.h"

#include "todo/TodoManager.h"

#include <QDateTime>
#include <QDebug>

namespace desktoppet {

ReminderService::ReminderService(TodoManager& todo, QObject* parent)
    : QObject(parent)
    , m_todo(todo)
{
    m_timer.setInterval(15000);
    connect(&m_timer, &QTimer::timeout, this, &ReminderService::check);
    m_timer.start();
}

QStringList ReminderService::firedKeys() const
{
    QStringList out;
    for (const std::string& k : m_scheduler.firedKeys()) {
        out << QString::fromStdString(k);
    }
    return out;
}

void ReminderService::restoreFiredKeys(const QStringList& keys)
{
    std::vector<std::string> v;
    for (const QString& k : keys) {
        v.push_back(k.toStdString());
    }
    m_scheduler.restoreFiredKeys(v);
}

void ReminderService::check()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDate d = now.date();
    const int dayKey = d.year() * 10000 + d.month() * 100 + d.day();
    const int minutes = now.time().hour() * 60 + now.time().minute();
    const auto due = m_scheduler.check(m_todo.tasks(), dayKey, minutes);
    if (!due.empty()) {
        emit firedKeysChanged();
    }
    for (const DueReminder& r : due) {
        qInfo() << "Reminder due at" << QString::fromStdString(ReminderParser::format(r.time));
        emit reminderDue(QString::fromStdString(r.text),
                         QString::fromStdString(ReminderParser::format(r.time)));
    }
}

}  // namespace desktoppet
