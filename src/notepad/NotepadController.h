#pragma once

// NotepadController.h
// -------------------
// Keeps three things consistent:  notepad text  <->  task list  <->  database.
//
//  Typing in the notepad:
//    NotepadWindow --textEdited--> NotepadController (waits 300 ms of quiet)
//      -> LineTaskSync::sync(old lines, new lines)
//      -> TodoManager create/update/remove (each written to SQLite)
//      -> note text saved, all in ONE database transaction
//      -> TodoManager notifies the To-Do panel, which refreshes
//
//  Editing/deleting in the To-Do panel:
//    TodoWindow --editRequested/deleteRequested--> NotepadController
//      -> rewrites that line of the note text, updates the task
//      -> emits textReplaced() so an open notepad shows the new text
//
// The controller owns the text even while the notepad window is closed, so
// closing the window never loses anything.

#include "LineTaskSync.h"
#include "todo/Task.h"

#include <QObject>
#include <QString>
#include <QTimer>

#include <vector>

namespace desktoppet {

class DatabaseManager;
class TodoManager;

class NotepadController : public QObject {
    Q_OBJECT
public:
    NotepadController(TodoManager& todo, DatabaseManager* db, QObject* parent = nullptr);

    void load();                 // read note + tasks from DB and reconcile them
    QString text() const { return m_text; }
    int taskLineCount() const { return int(m_entries.size()); }

public slots:
    void onTextEdited(const QString& text);  // from the notepad window (debounced)
    void flush();                            // apply any pending edit now
    void editTask(desktoppet::TaskId id, const QString& newText);
    void deleteTask(desktoppet::TaskId id);

signals:
    void textReplaced(const QString& text);  // text changed by the controller
    void synced(int taskCount);

private:
    void applyText(const std::string& text);
    int indexOf(TaskId id) const;
    void saveNote();

    TodoManager& m_todo;
    DatabaseManager* m_db;
    QString m_text;
    QString m_pendingText;
    bool m_hasPending = false;
    std::vector<LineEntry> m_entries;
    QTimer m_debounce;
};

}  // namespace desktoppet
