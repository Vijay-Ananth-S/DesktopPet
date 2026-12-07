#pragma once

// NotepadWindow.h
// ---------------
// The floating notepad: a modern rounded card (see FloatingCard) with a
// clean, borderless editor. It only displays text and reports edits;
// NotepadController decides what the text means. Closing it just hides it.

#include "ui/FloatingCard.h"

#include <QHash>

class QLabel;
class QPlainTextEdit;

namespace desktoppet {

class NotepadWindow : public FloatingCard {
    Q_OBJECT
public:
    explicit NotepadWindow(QWidget* parent = nullptr);

    // Replace the text without emitting textEdited (used for changes that
    // came from the To-Do panel), keeping the cursor roughly where it was.
    void setTextSilently(const QString& text);
    void setTaskCount(int count);
    void applyShortcuts(const QHash<QString, QString>& shortcuts);

signals:
    void textEdited(const QString& text);
    void showTodoRequested();

protected:
    void showEvent(QShowEvent* event) override;

private:
    void updateFooter();

    QPlainTextEdit* m_editor;
    QLabel* m_footer;
    QList<QObject*> m_shortcuts;
    int m_taskCount = 0;
};

}  // namespace desktoppet
