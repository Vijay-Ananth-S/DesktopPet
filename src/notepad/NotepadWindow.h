#pragma once

// NotepadWindow.h
// ---------------
// The floating notepad: a small always-on-top window with a plain-text
// editor. It only displays text and reports edits; NotepadController decides
// what the text means. Closing it just hides it (the pet keeps running).

#include <QHash>
#include <QWidget>

class QLabel;
class QPlainTextEdit;

namespace desktoppet {

class NotepadWindow : public QWidget {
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
    void visibilityChanged(bool visible);
    void geometryChanged();

protected:
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QPlainTextEdit* m_editor;
    QLabel* m_status;
    QList<QObject*> m_shortcuts;
};

}  // namespace desktoppet
