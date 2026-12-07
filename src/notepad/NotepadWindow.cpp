#include "NotepadWindow.h"

#include "ui/Theme.h"

#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QShortcut>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QVBoxLayout>

namespace desktoppet {

NotepadWindow::NotepadWindow(QWidget* parent)
    : FloatingCard(QStringLiteral("✏️"), tr("Notes"), parent)
{
    const Theme& th = Theme::current();
    resize(340 + 2 * kShadow, 400 + 2 * kShadow);

    // The editor sits in a soft "paper" panel with generous padding and line
    // spacing - closer to Notion/Apple Notes than to classic Notepad.
    m_editor = new QPlainTextEdit(this);
    m_editor->setPlaceholderText(tr("Start typing...\nEach line becomes a task\n\ne.g.  Buy cat food"));
    m_editor->setTabChangesFocus(true);
    m_editor->setFrameShape(QFrame::NoFrame);
    m_editor->setFont(Theme::uiFont(15));
    m_editor->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_editor->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { background:%1; color:%2; border:1px solid %3; border-radius:12px;"
        "  padding:10px 12px; selection-background-color:%4; selection-color:%2; }"
        "QPlainTextEdit:focus { border:1px solid %5; }"
        "QScrollBar:vertical { width:8px; background:transparent; margin:6px 2px; }"
        "QScrollBar::handle:vertical { background:%3; border-radius:3px; min-height:24px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }")
        .arg(Theme::rgba(th.surface), Theme::rgba(th.text), Theme::rgba(th.border),
             Theme::rgba(th.accentSoft), Theme::rgba(th.accent)));
    // Taller lines are easier to scan as a list.
    QTextBlockFormat fmt;
    fmt.setLineHeight(150, QTextBlockFormat::ProportionalHeight);
    QTextCursor all(m_editor->document());
    all.select(QTextCursor::Document);
    all.mergeBlockFormat(fmt);

    m_footer = new QLabel(this);
    m_footer->setFont(Theme::uiFont(12));
    m_footer->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::rgba(th.muted)));

    auto* tasksButton = new QPushButton(tr("View tasks"), this);
    tasksButton->setCursor(Qt::PointingHandCursor);
    tasksButton->setFont(Theme::uiFont(12, QFont::DemiBold));
    tasksButton->setStyleSheet(QStringLiteral(
        "QPushButton { background:%1; color:%2; border:none; border-radius:10px; padding:7px 14px; }"
        "QPushButton:hover { background:%3; color:white; }")
        .arg(Theme::rgba(th.accentSoft), Theme::rgba(th.accent), Theme::rgba(th.accent)));
    connect(tasksButton, &QPushButton::clicked, this, &NotepadWindow::showTodoRequested);

    auto* footer = new QHBoxLayout;
    footer->addWidget(m_footer, 1);
    footer->addWidget(tasksButton);

    contentLayout()->addWidget(m_editor, 1);
    contentLayout()->addLayout(footer);

    // textChanged fires for every keystroke; the controller debounces it.
    connect(m_editor, &QPlainTextEdit::textChanged, this, [this] {
        emit textEdited(m_editor->toPlainText());
    });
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
        QTextBlockFormat fmt;
        fmt.setLineHeight(150, QTextBlockFormat::ProportionalHeight);
        QTextCursor all(m_editor->document());
        all.select(QTextCursor::Document);
        all.mergeBlockFormat(fmt);
    }
    QTextCursor cursor = m_editor->textCursor();
    cursor.setPosition(qMin(cursorPos, m_editor->document()->characterCount() - 1));
    m_editor->setTextCursor(cursor);
}

void NotepadWindow::setTaskCount(int count)
{
    m_taskCount = count;
    updateFooter();
}

void NotepadWindow::updateFooter()
{
    const QString tasks = m_taskCount == 1 ? tr("1 task") : tr("%1 tasks").arg(m_taskCount);
    m_footer->setText(QStringLiteral("<span style='color:%1'>&#9679;</span>&nbsp; %2 &nbsp;&middot;&nbsp; %3")
                          .arg(Theme::current().success.name(), tr("Saved"), tasks));
    setSubtitle(tr("Auto-saves as you type"));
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

void NotepadWindow::showEvent(QShowEvent* event)
{
    FloatingCard::showEvent(event);
    m_editor->setFocus();
}

}  // namespace desktoppet
