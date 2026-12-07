#include "FloatingCard.h"

#include "Theme.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace desktoppet {

FloatingCard::FloatingCard(const QString& emoji, const QString& title, QWidget* parent)
    : QWidget(parent)
{
    // Frameless + translucent lets us paint our own rounded card and shadow.
    // Tool keeps it out of the taskbar, like a sticky note.
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle(title);
    setMinimumSize(240 + 2 * kShadow, 220 + 2 * kShadow);
    setMouseTracking(true);

    const Theme& th = Theme::current();

    auto* badge = new QLabel(emoji, this);
    badge->setFixedSize(30, 30);
    badge->setAlignment(Qt::AlignCenter);
    badge->setFont(Theme::uiFont(16));
    badge->setStyleSheet(QStringLiteral("background:%1; border-radius:10px;").arg(Theme::rgba(th.accentSoft)));

    auto* titleLabel = new QLabel(title, this);
    titleLabel->setFont(Theme::uiFont(15, QFont::DemiBold));
    titleLabel->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::rgba(th.text)));
    m_subtitle = new QLabel(this);
    m_subtitle->setFont(Theme::uiFont(11));
    m_subtitle->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::rgba(th.muted)));

    auto* titles = new QVBoxLayout;
    titles->setSpacing(0);
    titles->addWidget(titleLabel);
    titles->addWidget(m_subtitle);

    const QString iconButton = QStringLiteral(
        "QToolButton { border:none; border-radius:8px; padding:4px; background:transparent; }"
        "QToolButton:hover { background:%1; }"
        "QToolButton:checked { background:%2; }")
        .arg(Theme::rgba(th.surfaceHover), Theme::rgba(th.accentSoft));

    m_pin = new QToolButton(this);
    m_pin->setIcon(QIcon(QStringLiteral(":/ui/pin.svg")));
    m_pin->setCheckable(true);
    m_pin->setChecked(true);
    m_pin->setToolTip(tr("Keep on top"));
    m_pin->setStyleSheet(iconButton);
    m_pin->setCursor(Qt::PointingHandCursor);
    connect(m_pin, &QToolButton::toggled, this, [this](bool on) {
        setStayOnTop(on);
        emit stayOnTopToggled(on);
    });

    auto* close = new QToolButton(this);
    close->setIcon(QIcon(QStringLiteral(":/ui/close.svg")));
    close->setToolTip(tr("Hide (the pet keeps running)"));
    close->setStyleSheet(iconButton);
    close->setCursor(Qt::PointingHandCursor);
    connect(close, &QToolButton::clicked, this, &QWidget::hide);

    auto* header = new QHBoxLayout;
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(10);
    header->addWidget(badge);
    header->addLayout(titles, 1);
    header->addWidget(m_pin);
    header->addWidget(close);

    m_content = new QVBoxLayout;
    m_content->setContentsMargins(0, 0, 0, 0);
    m_content->setSpacing(10);

    auto* outer = new QVBoxLayout(this);
    // Shadow margin + inner padding of the card.
    outer->setContentsMargins(kShadow + 16, kShadow + 12, kShadow + 16, kShadow + 14);
    outer->setSpacing(12);
    outer->addLayout(header);
    outer->addLayout(m_content, 1);
}

void FloatingCard::setSubtitle(const QString& text)
{
    m_subtitle->setText(text);
}

bool FloatingCard::stayOnTop() const
{
    return windowFlags() & Qt::WindowStaysOnTopHint;
}

void FloatingCard::setStayOnTop(bool onTop)
{
    const QSignalBlocker block(m_pin);
    m_pin->setChecked(onTop);
    if (stayOnTop() == onTop) {
        return;
    }
    const bool wasVisible = isVisible();
    setWindowFlag(Qt::WindowStaysOnTopHint, onTop);  // changing flags hides the window...
    if (wasVisible) {
        show();                                       // ...so show it again
    }
}

QRect FloatingCard::cardRect() const
{
    return rect().adjusted(kShadow, kShadow, -kShadow, -kShadow);
}

void FloatingCard::paintEvent(QPaintEvent*)
{
    const Theme& th = Theme::current();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Soft shadow: several rounded rectangles, each larger and fainter.
    // (Cheaper and more portable than a blur effect.)
    const QRectF card = cardRect();
    p.setPen(Qt::NoPen);
    for (int i = kShadow; i > 0; --i) {
        QColor c = th.shadow;
        c.setAlphaF(th.shadow.alphaF() * std::pow(1.0 - double(i) / kShadow, 2.0) * 0.35);
        p.setBrush(c);
        p.drawRoundedRect(card.adjusted(-i, -i + 4, i, i + 4), th.radius + i, th.radius + i);
    }

    // The card itself.
    p.setBrush(th.window);
    p.setPen(QPen(th.border, 1));
    p.drawRoundedRect(card.adjusted(0.5, 0.5, -0.5, -0.5), th.radius, th.radius);

    // Resize grip: three tiny dots in the bottom-right corner.
    p.setPen(Qt::NoPen);
    p.setBrush(th.muted);
    const QPointF corner = card.bottomRight() - QPointF(9, 9);
    for (const QPointF& d : {QPointF(0, 0), QPointF(-5, 0), QPointF(0, -5)}) {
        p.drawEllipse(corner + d, 1.3, 1.3);
    }
}

bool FloatingCard::inHeader(const QPoint& pos) const
{
    return cardRect().contains(pos) && pos.y() < cardRect().top() + kHeader;
}

bool FloatingCard::inResizeCorner(const QPoint& pos) const
{
    const QRect c = cardRect();
    return pos.x() > c.right() - 18 && pos.y() > c.bottom() - 18 && c.contains(pos);
}

void FloatingCard::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        return QWidget::mousePressEvent(event);
    }
    const QPoint pos = event->position().toPoint();
    if (inResizeCorner(pos)) {
        m_drag = Drag::Resize;
    } else if (inHeader(pos)) {
        m_drag = Drag::Move;
    } else {
        return QWidget::mousePressEvent(event);
    }
    m_dragStart = event->globalPosition().toPoint();
    m_startGeometry = geometry();
}

void FloatingCard::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint pos = event->position().toPoint();
    const QPoint delta = event->globalPosition().toPoint() - m_dragStart;
    switch (m_drag) {
    case Drag::Move:
        move(m_startGeometry.topLeft() + delta);
        break;
    case Drag::Resize:
        resize(std::max(minimumWidth(), m_startGeometry.width() + delta.x()),
               std::max(minimumHeight(), m_startGeometry.height() + delta.y()));
        break;
    case Drag::None:
        setCursor(inResizeCorner(pos) ? Qt::SizeFDiagCursor
                  : inHeader(pos)     ? Qt::SizeAllCursor
                                      : Qt::ArrowCursor);
        break;
    }
}

void FloatingCard::mouseReleaseEvent(QMouseEvent* event)
{
    m_drag = Drag::None;
    QWidget::mouseReleaseEvent(event);
}

void FloatingCard::closeEvent(QCloseEvent* event)
{
    event->ignore();  // never destroy - just hide
    hide();
}

void FloatingCard::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    emit visibilityChanged(true);
}

void FloatingCard::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    emit visibilityChanged(false);
}

void FloatingCard::moveEvent(QMoveEvent* event)
{
    QWidget::moveEvent(event);
    emit geometryChanged();
}

void FloatingCard::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    emit geometryChanged();
}

}  // namespace desktoppet
