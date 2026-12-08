#include "TodoWindow.h"

#include "reminders/Reminder.h"
#include "ui/Theme.h"

#include <QButtonGroup>
#include <QIcon>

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
    : FloatingCard(QStringLiteral("✅"), tr("Tasks"), parent)
{
    const Theme& th = Theme::current();
    resize(320 + 2 * kShadow, 440 + 2 * kShadow);

    // --- Stats: three small "chips" and a big percentage ---------------------
    m_total = makeChip(tr("Total"));
    m_done = makeChip(tr("Done"));
    m_pending = makeChip(tr("Pending"));
    m_percent = new QLabel(this);
    m_percent->setFont(Theme::uiFont(24, QFont::Bold));
    m_percent->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::rgba(th.accent)));
    m_percent->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto* chips = new QHBoxLayout;
    chips->setSpacing(6);
    chips->addWidget(m_total);
    chips->addWidget(m_done);
    chips->addWidget(m_pending);
    chips->addStretch(1);
    chips->addWidget(m_percent);

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setTextVisible(false);
    m_progress->setFixedHeight(8);
    m_progress->setStyleSheet(QStringLiteral(
        "QProgressBar { background:%1; border:none; border-radius:4px; }"
        "QProgressBar::chunk { border-radius:4px; background: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        " stop:0 %2, stop:1 %3); }")
        .arg(Theme::rgba(th.surface), Theme::rgba(th.accent), Theme::rgba(th.success)));

    // --- Task list -------------------------------------------------------------
    m_list = new QListWidget(this);
    m_list->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    m_list->setWordWrap(true);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setResizeMode(QListView::Adjust);
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setSpacing(2);
    m_list->setFont(Theme::uiFont(14));
    m_list->setStyleSheet(QStringLiteral(
        "QListWidget { background:transparent; outline:0; color:%1; }"
        "QListWidget::item { padding:9px 8px; border-radius:10px; }"
        "QListWidget::item:hover { background:%2; }"
        "QListWidget::item:selected { background:%3; color:%1; }"
        "QListWidget::indicator { width:18px; height:18px; border-radius:9px; border:2px solid %4; margin-right:6px; }"
        "QListWidget::indicator:hover { border-color:%5; }"
        "QListWidget::indicator:checked { background:%5; border-color:%5; image:url(:/ui/check.svg); }"
        "QLineEdit { border:1px solid %5; border-radius:6px; padding:2px 4px; }"
        "QScrollBar:vertical { width:8px; background:transparent; margin:2px; }"
        "QScrollBar::handle:vertical { background:%4; border-radius:3px; min-height:24px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }")
        .arg(Theme::rgba(th.text), Theme::rgba(th.surfaceHover), Theme::rgba(th.accentSoft),
             Theme::rgba(th.border), Theme::rgba(th.accent)));

    m_empty = new QLabel(tr("No tasks yet.\nTap your pet and start typing \U0001F43E"), this);
    m_empty->setAlignment(Qt::AlignCenter);
    m_empty->setFont(Theme::uiFont(13));
    m_empty->setStyleSheet(QStringLiteral("color:%1; padding:24px;").arg(Theme::rgba(th.muted)));

    // --- Filter tabs (All / Active / Done) and "Clear completed" ---------------
    auto* filters = new QHBoxLayout;
    filters->setSpacing(4);
    auto* group = new QButtonGroup(this);
    const QString tabStyle = QStringLiteral(
        "QPushButton { background:transparent; color:%1; border:none; border-radius:8px; padding:5px 10px; }"
        "QPushButton:hover { background:%2; }"
        "QPushButton:checked { background:%3; color:%4; font-weight:600; }")
        .arg(Theme::rgba(th.muted), Theme::rgba(th.surfaceHover), Theme::rgba(th.accentSoft),
             Theme::rgba(th.accent));
    int index = 0;
    for (const QString& name : {tr("All"), tr("Active"), tr("Done")}) {
        auto* b = new QPushButton(name, this);
        b->setCheckable(true);
        b->setChecked(index == 0);
        b->setCursor(Qt::PointingHandCursor);
        b->setFont(Theme::uiFont(12));
        b->setStyleSheet(tabStyle);
        group->addButton(b, index++);
        filters->addWidget(b);
        m_filterButtons.push_back(b);
    }
    connect(group, &QButtonGroup::idClicked, this, [this](int id) {
        m_filter = static_cast<Filter>(id);
        rebuildList();
    });
    filters->addStretch(1);
    m_clearDone = new QPushButton(tr("Clear completed"), this);
    m_clearDone->setCursor(Qt::PointingHandCursor);
    m_clearDone->setFont(Theme::uiFont(12));
    m_clearDone->setStyleSheet(QStringLiteral(
        "QPushButton { background:transparent; color:%1; border:none; padding:5px 6px; }"
        "QPushButton:hover { color:#E5484D; }"
        "QPushButton:disabled { color:%2; }")
        .arg(Theme::rgba(th.muted), Theme::rgba(th.border)));
    connect(m_clearDone, &QPushButton::clicked, this, &TodoWindow::clearCompletedRequested);
    filters->addWidget(m_clearDone);

    auto* hint = new QLabel(tr("Double-click to edit \u00B7 type @18:30 for a reminder"), this);
    hint->setFont(Theme::uiFont(11));
    hint->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::rgba(th.muted)));

    contentLayout()->addLayout(chips);
    contentLayout()->addWidget(m_progress);
    contentLayout()->addLayout(filters);
    contentLayout()->addWidget(m_list, 1);
    contentLayout()->addWidget(m_empty, 1);
    contentLayout()->addWidget(hint);

    connect(m_list, &QListWidget::itemChanged, this, &TodoWindow::onItemChanged);
    connect(m_list, &QListWidget::customContextMenuRequested, this, &TodoWindow::showItemMenu);
    auto* delKey = new QShortcut(QKeySequence::Delete, m_list, nullptr, nullptr, Qt::WidgetShortcut);
    connect(delKey, &QShortcut::activated, this, &TodoWindow::deleteSelected);

    refresh({}, {});
}

QLabel* TodoWindow::makeChip(const QString& caption)
{
    const Theme& th = Theme::current();
    auto* chip = new QLabel(this);
    chip->setProperty("caption", caption);
    chip->setFont(Theme::uiFont(12));
    chip->setStyleSheet(QStringLiteral("background:%1; color:%2; border-radius:9px; padding:4px 9px;")
                            .arg(Theme::rgba(th.surface), Theme::rgba(th.muted)));
    return chip;
}

void TodoWindow::refresh(const std::vector<Task>& tasks, const TaskStats& stats)
{
    const Theme& th = Theme::current();
    auto setChip = [&](QLabel* chip, int value) {
        chip->setText(QStringLiteral("<b style='color:%1'>%2</b> %3")
                          .arg(th.text.name()).arg(value).arg(chip->property("caption").toString()));
    };
    setChip(m_total, stats.total);
    setChip(m_done, stats.completed);
    setChip(m_pending, stats.pending);
    m_percent->setText(QStringLiteral("%1%").arg(stats.percent));
    m_progress->setValue(stats.percent);
    setSubtitle(stats.total == 0 ? tr("Nothing planned yet")
                : stats.pending == 0 ? tr("All done - nice work! \U0001F389")
                                     : tr("%1 of %2 done").arg(stats.completed).arg(stats.total));
    m_clearDone->setEnabled(stats.completed > 0);
    m_tasks = tasks;
    rebuildList();
}

void TodoWindow::rebuildList()
{
    const Theme& th = Theme::current();
    std::vector<const Task*> visible;
    for (const Task& t : m_tasks) {
        if (m_filter == Filter::All || (m_filter == Filter::Done) == t.completed) {
            visible.push_back(&t);
        }
    }
    m_empty->setText(m_tasks.empty()            ? tr("No tasks yet.\nTap your pet and start typing \U0001F43E")
                     : m_filter == Filter::Done ? tr("Nothing completed yet.")
                                                : tr("All clear! \U0001F389"));
    m_empty->setVisible(visible.empty());
    m_list->setVisible(!visible.empty());

    // Remember selection and scroll so a refresh doesn't jump around.
    const QVariant selectedId = m_list->currentItem() ? m_list->currentItem()->data(kIdRole) : QVariant();
    const int scroll = m_list->verticalScrollBar()->value();

    static const QIcon clock(QStringLiteral(":/ui/clock.svg"));
    QSignalBlocker block(m_list);  // rebuilding must not look like user edits
    m_list->clear();
    for (const Task* t : visible) {
        const QString text = QString::fromStdString(t->text);
        auto* item = new QListWidgetItem(text, m_list);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable
                       | Qt::ItemIsEditable);
        item->setCheckState(t->completed ? Qt::Checked : Qt::Unchecked);
        item->setData(kIdRole, QVariant::fromValue<qlonglong>(t->id));
        item->setData(kTextRole, text);
        item->setData(kDoneRole, t->completed);
        if (const auto when = ReminderParser::parse(t->text)) {
            item->setIcon(clock);  // reminder badge
            item->setToolTip(tr("Reminder at %1").arg(QString::fromStdString(ReminderParser::format(*when))));
        }
        // Completed = muted + strikethrough; pending = normal text.
        QFont f = m_list->font();
        f.setStrikeOut(t->completed);
        item->setFont(f);
        item->setForeground(t->completed ? th.muted : th.text);
        if (selectedId.isValid() && selectedId.toLongLong() == t->id) {
            m_list->setCurrentItem(item);
        }
    }
    m_list->verticalScrollBar()->setValue(scroll);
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

}  // namespace desktoppet
