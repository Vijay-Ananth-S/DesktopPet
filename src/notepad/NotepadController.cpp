#include "NotepadController.h"

#include "storage/DatabaseManager.h"
#include "todo/TodoManager.h"

#include <QDebug>

#include <optional>

namespace desktoppet {

NotepadController::NotepadController(TodoManager& todo, DatabaseManager* db, QObject* parent)
    : QObject(parent)
    , m_todo(todo)
    , m_db(db)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(300);  // sync after the user pauses typing briefly
    connect(&m_debounce, &QTimer::timeout, this, &NotepadController::flush);
}

void NotepadController::load()
{
    const std::string note = m_db ? m_db->loadNote() : std::string();
    // Start from what the database says the line->task mapping is...
    m_entries.clear();
    for (const Task& t : m_todo.tasks()) {
        m_entries.push_back({t.text, t.id});
    }
    // ...then sync against the stored text. Normally this changes nothing; if
    // the two ever disagree (crash, manual DB edit) this repairs them.
    applyText(note);
}

void NotepadController::onTextEdited(const QString& text)
{
    m_pendingText = text;
    m_hasPending = true;
    m_debounce.start();  // restart the 300 ms countdown on every keystroke
}

void NotepadController::flush()
{
    m_debounce.stop();
    if (!m_hasPending) {
        return;
    }
    m_hasPending = false;
    applyText(m_pendingText.toStdString());
}

void NotepadController::applyText(const std::string& text)
{
    const SyncResult result = LineTaskSync::sync(m_entries, LineTaskSync::extractTasks(text));
    m_text = QString::fromStdString(text);
    m_entries = result.entries;

    std::optional<DatabaseManager::Transaction> tx;
    if (m_db) {
        tx.emplace(*m_db);
    }
    m_todo.beginBatch();
    for (TaskId id : result.removed) {
        m_todo.remove(id);
    }
    for (const auto& [id, newText] : result.updated) {
        m_todo.setText(id, newText);
    }
    for (std::size_t index : result.created) {
        m_entries[index].taskId = m_todo.create(m_entries[index].text, int(index));
    }
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        m_todo.setPosition(m_entries[i].taskId, int(i));  // keep panel order = line order
    }
    m_todo.endBatch();
    saveNote();
    if (tx) {
        tx->commit();
    }
    if (result.hasChanges()) {
        qInfo().nospace() << "Notepad sync: +" << result.created.size() << " ~"
                          << result.updated.size() << " -" << result.removed.size();
    }
    emit synced(int(m_entries.size()));
}

int NotepadController::indexOf(TaskId id) const
{
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].taskId == id) {
            return int(i);
        }
    }
    return -1;
}

void NotepadController::editTask(TaskId id, const QString& newText)
{
    flush();  // make sure we work on the latest text
    const QString trimmed = newText.simplified();  // also turns any newline into a space
    if (trimmed.isEmpty()) {
        deleteTask(id);  // editing a task to nothing = deleting it
        return;
    }
    const int index = indexOf(id);
    if (index < 0) {
        return;
    }
    m_text = QString::fromStdString(
        LineTaskSync::replaceTaskLine(m_text.toStdString(), std::size_t(index), trimmed.toStdString()));
    m_entries[std::size_t(index)].text = trimmed.toStdString();

    std::optional<DatabaseManager::Transaction> tx;
    if (m_db) {
        tx.emplace(*m_db);
    }
    m_todo.setText(id, trimmed.toStdString());
    saveNote();
    if (tx) {
        tx->commit();
    }
    emit textReplaced(m_text);
}

void NotepadController::deleteTask(TaskId id)
{
    flush();
    const int index = indexOf(id);
    if (index < 0) {
        m_todo.remove(id);  // not linked to a line (should not happen) - just remove
        return;
    }
    m_text = QString::fromStdString(LineTaskSync::removeTaskLine(m_text.toStdString(), std::size_t(index)));
    m_entries.erase(m_entries.begin() + index);

    std::optional<DatabaseManager::Transaction> tx;
    if (m_db) {
        tx.emplace(*m_db);
    }
    m_todo.beginBatch();
    m_todo.remove(id);
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        m_todo.setPosition(m_entries[i].taskId, int(i));
    }
    m_todo.endBatch();
    saveNote();
    if (tx) {
        tx->commit();
    }
    emit textReplaced(m_text);
    emit synced(int(m_entries.size()));
}

void NotepadController::saveNote()
{
    if (m_db) {
        m_db->saveNote(m_text.toStdString());
    }
}

}  // namespace desktoppet
