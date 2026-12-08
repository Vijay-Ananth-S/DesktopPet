#include "SpeechBubble.h"

#include "ui/Theme.h"

#include <QFontMetrics>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>

namespace desktoppet {

namespace {
constexpr int kPad = 12;        // text padding inside the bubble
constexpr int kTail = 10;       // height of the little pointer
constexpr int kMargin = 6;      // room for the shadow
constexpr int kMaxTextWidth = 220;
}  // namespace

SpeechBubble::SpeechBubble(QWidget* parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint
                   | Qt::WindowDoesNotAcceptFocus);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFont(Theme::uiFont(13, QFont::DemiBold));

    m_hideTimer.setSingleShot(true);
    connect(&m_hideTimer, &QTimer::timeout, this, [this] {
        m_fadingIn = false;
        m_fadeTimer.start();
    });
    m_fadeTimer.setInterval(16);
    connect(&m_fadeTimer, &QTimer::timeout, this, &SpeechBubble::fadeStep);
}

void SpeechBubble::say(const QString& text, const QPoint& anchorGlobal, int durationMs)
{
    m_text = text;
    const QFontMetrics fm(font());
    const QRect textRect = fm.boundingRect(QRect(0, 0, kMaxTextWidth, 1000),
                                           Qt::TextWordWrap | Qt::AlignCenter, m_text);
    resize(textRect.width() + 2 * kPad + 2 * kMargin,
           textRect.height() + 2 * kPad - 4 + kTail + 2 * kMargin);
    moveTo(anchorGlobal);

    m_fadingIn = true;
    m_fadeTimer.start();
    m_hideTimer.start(durationMs);
    show();
    raise();
    update();
}

void SpeechBubble::moveTo(const QPoint& anchorGlobal)
{
    QPoint topLeft(anchorGlobal.x() - width() / 2, anchorGlobal.y() - height());
    // Keep the bubble on screen (e.g. when the pet sits at the very top).
    if (QScreen* screen = QGuiApplication::screenAt(anchorGlobal)) {
        const QRect avail = screen->availableGeometry();
        topLeft.setX(qBound(avail.left(), topLeft.x(), avail.right() - width()));
        topLeft.setY(qMax(avail.top(), topLeft.y()));
    }
    move(topLeft);
}

void SpeechBubble::fadeStep()
{
    m_opacity += m_fadingIn ? 0.12 : -0.08;
    if (m_opacity >= 1.0) {
        m_opacity = 1.0;
        m_fadeTimer.stop();
    } else if (m_opacity <= 0.0) {
        m_opacity = 0.0;
        m_fadeTimer.stop();
        hide();
    }
    update();
}

void SpeechBubble::mousePressEvent(QMouseEvent*)
{
    m_hideTimer.stop();
    m_fadingIn = false;
    m_fadeTimer.start();
}

void SpeechBubble::paintEvent(QPaintEvent*)
{
    const Theme& th = Theme::current();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setOpacity(m_opacity);

    const QRectF body(kMargin, kMargin, width() - 2 * kMargin, height() - 2 * kMargin - kTail);
    const double cx = width() / 2.0;

    // Bubble outline: rounded rectangle + a small tail pointing down at the pet.
    QPainterPath bubble;
    bubble.addRoundedRect(body, 14, 14);
    QPainterPath tail;
    tail.moveTo(cx - 9, body.bottom() - 1);
    tail.quadTo(cx - 2, body.bottom() + kTail * 0.6, cx - 4, body.bottom() + kTail);
    tail.quadTo(cx + 6, body.bottom() + kTail * 0.5, cx + 10, body.bottom() - 1);
    bubble = bubble.united(tail);

    // Soft shadow, then the bubble itself.
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 35));
    p.drawPath(bubble.translated(0, 2.5));
    p.setBrush(th.window);
    p.setPen(QPen(th.border, 1));
    p.drawPath(bubble);

    p.setPen(th.text);
    p.drawText(body.adjusted(kPad, kPad - 2, -kPad, -kPad + 2), Qt::TextWordWrap | Qt::AlignCenter, m_text);
}

}  // namespace desktoppet
