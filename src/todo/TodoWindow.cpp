#include "TodoWindow.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QShortcut>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace desktoppet {

namespace {
// Extra data stored on each list item.
constexpr int kIdRole = Qt::UserRole;
constexpr int kTextRole = Qt::UserRole + 1;
constexpr int kDoneRole = Qt::UserRole + 2;
}  // namespace

TodoWindow::TodoWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::Tool | Qt::WindowStaysOnTopHint);
    setWindowTitle(tr("Desktop Pet - To-Do"));
    resize(280, 360);

    m_counts = new QLabel(this);
    m_counts->setWordWrap(true);
    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setFormat(tr("Progress: %p%"));
    m_progress->setStyleSheet(QStringLiteral(
        "QProgressBar { border: 1px solid #ccc; border-radius: 5px; text-align: center; height: 16px; }"
        "QProgressBar::chunk { background: #6CC070; border-radius: 4px; }"));

    m_list = new QListWidget(this);
    m_list->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    m_list->setWordWrap(true);                                    // long tasks wrap
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setResizeMode(QListView::Adjust);
    m_list->setStyleSheet(QStringLiteral("QListWidget::item { padding: 4px; }"));

    m_empty = new QLabel(tr("No tasks yet. Tap the pet and type in the notepad."), this);
    m_empty->setWordWrap(true);
    m_empty->setStyleSheet(QStringLiteral("color: #888;"));

    auto* del = new QPushButton(tr("Delete"), this);
    del->setToolTip(tr("Delete the selected task (Del)"));
    m_pin = new QPushButton(tr("Keep on top"), this);
    m_pin->setCheckable(true);
    m_pin->setChecked(true);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(del);
    buttons->addStretch(1);
    buttons->addWidget(m_pin);

    auto* hint = new QLabel(tr("Tick = done · double-click = edit"), this);
    hint->setStyleSheet(QStringLiteral("color: #888; font-size: 11px;"));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->addWidget(m_counts);
    layout->addWidget(m_progress);
    layout->addWidget(m_list, 1);
    layout->addWidget(m_empty);
    layout->addWidget(hint);
    layout->addLayout(buttons);

    connect(m_list, &QListWidget::itemChanged, this, &TodoWindow::onItemChanged);
    connect(m_list, &QListWidget::customContextMenuRequested, this, &TodoWindow::showItemMenu);
    connect(del, &QPushButton::clicked, this, &TodoWindow::deleteSelected);
    connect(m_pin, &QPushButton::toggled, this, [this](bool on) {
        setStayOnTop(on);
        emit stayOnTopToggled(on);
    });
    auto* delKey = new QShortcut(QKeySequence::Delete, m_list, nullptr, nullptr, Qt::WidgetShortcut);
    connect(delKey, &QShortcut::activated, this, &TodoWindow::deleteSelected);

    refresh({}, {});
}

void TodoWindow::refresh(const std::vector<Task>& tasks, const TaskStats& stats)
{
    m_counts->setText(tr("Total tasks: %1   Completed: %2   Pending: %3")
                          .arg(stats.total).arg(stats.completed).arg(stats.pending));
    m_progress->setValue(stats.percent);
    m_empty->setVisible(tasks.empty());

    // Remember selection and scroll so a refresh doesn't jump around.
    const QVariant selectedId = m_list->currentItem() ? m_list->currentItem()->data(kIdRole) : QVariant();
    const int scroll = m_list->verticalScrollBar() ? m_list->verticalScrollBar()->value() : 0;

    QSignalBlocker block(m_list);  // rebuilding must not look like user edits
    m_list->clear();
    for (const Task& t : tasks) {
        const QString text = QString::fromStdString(t.text);
        auto* item = new QListWidgetItem(text, m_list);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable
                       | Qt::ItemIsEditable);
        item->setCheckState(t.completed ? Qt::Checked : Qt::Unchecked);
        item->setData(kIdRole, QVariant::fromValue<qlonglong>(t.id));
        item->setData(kTextRole, text);
        item->setData(kDoneRole, t.completed);
        // Completed = grey + strikethrough; pending = normal text.
        QFont f = item->font();
        f.setStrikeOut(t.completed);
        item->setFont(f);
        item->setForeground(t.completed ? QColor(150, 150, 150) : palette().color(QPalette::Text));
        if (selectedId.isValid() && selectedId.toLongLong() == t.id) {
            m_list->setCurrentItem(item);
        }
    }
    if (m_list->verticalScrollBar()) {
        m_list->verticalScrollBar()->setValue(scroll);
    }
}

void TodoWindow::onItemChanged(QListWidgetItem* item)
{
    const TaskId id = item->data(kIdRole).toLongLong();
    const bool done = item->checkState() == Qt::Checked;
    if (done != item->data(kDoneRole).toBool()) {
        emit completionToggled(id, done);
        return;
    }
    if (item->text() != item->data(kTextRole).toString()) {
        emit editRequested(id, item->text());
    }
}

void TodoWindow::deleteSelected()
{
    if (auto* item = m_list->currentItem()) {
        emit deleteRequested(item->data(kIdRole).toLongLong());
    }
}

void TodoWindow::showItemMenu(const QPoint& pos)
{
    QListWidgetItem* item = m_list->itemAt(pos);
    if (!item) {
        return;
    }
    QMenu menu(this);
    const bool done = item->checkState() == Qt::Checked;
    menu.addAction(done ? tr("Mark as pending") : tr("Mark as completed"), this, [this, item, done] {
        emit completionToggled(item->data(kIdRole).toLongLong(), !done);
    });
    menu.addAction(tr("Edit"), this, [this, item] { m_list->editItem(item); });
    menu.addAction(tr("Delete"), this, [this, item] {
        emit deleteRequested(item->data(kIdRole).toLongLong());
    });
    menu.exec(m_list->viewport()->mapToGlobal(pos));
}

void TodoWindow::setStayOnTop(bool onTop)
{
    QSignalBlocker block(m_pin);
    m_pin->setChecked(onTop);
    if (bool(windowFlags() & Qt::WindowStaysOnTopHint) == onTop) {
        return;
    }
    const bool wasVisible = isVisible();
    setWindowFlag(Qt::WindowStaysOnTopHint, onTop);  // changing flags hides the window...
    if (wasVisible) {
        show();                                       // ...so show it again
    }
}

void TodoWindow::closeEvent(QCloseEvent* event)
{
    event->ignore();
    hide();
}

void TodoWindow::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    emit visibilityChanged(true);
}

void TodoWindow::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    emit visibilityChanged(false);
}

void TodoWindow::moveEvent(QMoveEvent* event)
{
    QWidget::moveEvent(event);
    emit geometryChanged();
}

void TodoWindow::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    emit geometryChanged();
}

}  // namespace desktoppet
