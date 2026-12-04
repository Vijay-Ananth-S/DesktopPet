#include "NotepadWindow.h"

#include <QCloseEvent>
#include <QKeySequence>
#include <QLabel>
#include <QPlainTextEdit>
#include <QShortcut>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QVBoxLayout>

namespace desktoppet {

NotepadWindow::NotepadWindow(QWidget* parent)
    : QWidget(parent)
{
    // Tool: small floating window without a taskbar button. The normal title
    // bar is kept on purpose: it makes the window draggable and closable in
    // the way every Windows user already knows.
    setWindowFlags(Qt::Tool | Qt::WindowStaysOnTopHint);
    setWindowTitle(tr("Desktop Pet - Notepad"));
    resize(300, 340);

    auto* hint = new QLabel(tr("One task per line. Changes save automatically."), this);
    hint->setStyleSheet(QStringLiteral("color: #666; font-size: 11px;"));

    m_editor = new QPlainTextEdit(this);
    m_editor->setPlaceholderText(tr("Buy cat food\nReply to emails\nWater the plants"));
    m_editor->setTabChangesFocus(true);
    m_editor->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { background: #FFFBEA; border: 1px solid #E8DDB5; border-radius: 6px;"
        " padding: 6px; font-size: 13px; }"));

    m_status = new QLabel(this);
    m_status->setStyleSheet(QStringLiteral("color: #666; font-size: 11px;"));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->addWidget(hint);
    layout->addWidget(m_editor, 1);
    layout->addWidget(m_status);

    // textChanged fires for every keystroke; the controller debounces it.
    connect(m_editor, &QPlainTextEdit::textChanged, this,
            [this] { emit textEdited(m_editor->toPlainText()); });
    setTaskCount(0);
}

void NotepadWindow::setTextSilently(const QString& text)
{
    if (text == m_editor->toPlainText()) {
        return;
    }
    const int cursorPos = m_editor->textCursor().position();
    {
        QSignalBlocker block(m_editor);  // don't echo our own change back
        m_editor->setPlainText(text);
    }
    QTextCursor cursor = m_editor->textCursor();
    cursor.setPosition(qMin(cursorPos, text.size()));
    m_editor->setTextCursor(cursor);
}

void NotepadWindow::setTaskCount(int count)
{
    m_status->setText(count == 1 ? tr("1 task synced") : tr("%1 tasks synced").arg(count));
}

void NotepadWindow::applyShortcuts(const QHash<QString, QString>& shortcuts)
{
    qDeleteAll(m_shortcuts);
    m_shortcuts.clear();
    // Qt::WindowShortcut: only active while THIS window has focus. Nothing is
    // captured globally and other applications are never observed.
    auto add = [&](const QString& name, auto slot) {
        const QKeySequence seq(shortcuts.value(name));
        if (seq.isEmpty()) {
            return;
        }
        auto* sc = new QShortcut(seq, this, slot, Qt::WindowShortcut);
        m_shortcuts.push_back(sc);
    };
    add(QStringLiteral("showTodo"), [this] { emit showTodoRequested(); });
    add(QStringLiteral("hideNotepad"), [this] { hide(); });
}

void NotepadWindow::closeEvent(QCloseEvent* event)
{
    event->ignore();  // never destroy - just hide
    hide();
}

void NotepadWindow::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    m_editor->setFocus();
    emit visibilityChanged(true);
}

void NotepadWindow::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    emit visibilityChanged(false);
}

void NotepadWindow::moveEvent(QMoveEvent* event)
{
    QWidget::moveEvent(event);
    emit geometryChanged();
}

void NotepadWindow::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    emit geometryChanged();
}

}  // namespace desktoppet
