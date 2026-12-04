// End-to-end check of notepad <-> tasks <-> SQLite, including a "restart".
#include "notepad/NotepadController.h"
#include "storage/DatabaseManager.h"
#include "todo/TodoManager.h"

#include <QTemporaryDir>

#include <gtest/gtest.h>

using namespace desktoppet;

TEST(NotepadController, TypingCreatesTasksAndRestartRestoresThem)
{
    QTemporaryDir dir;
    const std::string path = dir.filePath(QStringLiteral("notes.db")).toStdString();
    {
        DatabaseManager db;
        ASSERT_TRUE(db.open(path).ok);
        TodoManager todo(&db);
        todo.load();
        NotepadController notes(todo, &db);
        notes.load();

        notes.onTextEdited(QStringLiteral("Buy milk\nCall mum\nWater plants"));
        notes.flush();
        ASSERT_EQ(todo.tasks().size(), 3u);
        todo.setCompleted(todo.tasks()[1].id, true);

        notes.onTextEdited(QStringLiteral("Buy oat milk\nCall mum\nWater plants"));
        notes.flush();
        EXPECT_EQ(todo.tasks().size(), 3u);            // edited, not duplicated
        EXPECT_TRUE(todo.tasks()[1].completed);        // status kept
    }
    DatabaseManager db;
    ASSERT_TRUE(db.open(path).ok);
    TodoManager todo(&db);
    todo.load();
    NotepadController notes(todo, &db);
    notes.load();
    EXPECT_EQ(notes.text(), QStringLiteral("Buy oat milk\nCall mum\nWater plants"));
    const auto tasks = todo.tasks();
    ASSERT_EQ(tasks.size(), 3u);
    EXPECT_EQ(tasks[0].text, "Buy oat milk");
    EXPECT_TRUE(tasks[1].completed);
    EXPECT_EQ(todo.stats().percent, 33);
}

TEST(NotepadController, PanelEditAndDeleteRewriteNotepadText)
{
    TodoManager todo;
    NotepadController notes(todo, nullptr);
    QString replaced;
    QObject::connect(&notes, &NotepadController::textReplaced, [&](const QString& t) { replaced = t; });

    notes.onTextEdited(QStringLiteral("a\n\nb\nc"));
    notes.flush();
    const TaskId b = todo.tasks()[1].id;

    notes.editTask(b, QStringLiteral("B!"));
    EXPECT_EQ(replaced, QStringLiteral("a\n\nB!\nc"));
    EXPECT_EQ(todo.find(b)->text, "B!");

    notes.deleteTask(todo.tasks()[0].id);
    EXPECT_EQ(replaced, QStringLiteral("\nB!\nc"));
    EXPECT_EQ(todo.tasks().size(), 2u);
    EXPECT_EQ(todo.tasks()[0].text, "B!");
}

TEST(NotepadController, EditingToEmptyDeletes)
{
    TodoManager todo;
    NotepadController notes(todo, nullptr);
    notes.onTextEdited(QStringLiteral("a\nb"));
    notes.flush();
    notes.editTask(todo.tasks()[0].id, QStringLiteral("   "));
    EXPECT_EQ(todo.tasks().size(), 1u);
    EXPECT_EQ(notes.text(), QStringLiteral("b"));
}
