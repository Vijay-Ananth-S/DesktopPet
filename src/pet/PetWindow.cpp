#include "PetWindow.h"

#include "common/AppConfig.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QCursor>
#include <QFont>
#include <QMouseEvent>
#include <QPainter>
#include <QSvgRenderer>

#include <cmath>

namespace desktoppet {

PetWindow::PetWindow(PetAnimator* animator, QWidget* parent)
    : QWidget(parent)
    , m_animator(animator)
{
    // FramelessWindowHint   -> no title bar or border
    // WindowStaysOnTopHint  -> above normal application windows
    // Tool                  -> no taskbar button, does not show in Alt+Tab
    // WindowDoesNotAcceptFocus -> clicking the pet never steals keyboard focus
    //                             from the app the user is typing in
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool
                   | Qt::WindowDoesNotAcceptFocus);
    // Per-pixel transparency. On Windows this makes a "layered window": fully
    // transparent pixels let mouse clicks pass through to whatever is below.
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFixedSize(config::kPetWidth, config::kPetHeight);
    setCursor(Qt::OpenHandCursor);
    setToolTip(tr("Tap: notepad  |  2 taps: sleep/wake  |  3 taps: quit  |  Right-click: menu"));

    connect(m_animator, &PetAnimator::frameChanged, this, qOverload<>(&QWidget::update));

    // Fires shortly after the last click to decide "1 or 2 taps". Coarse timers
    // may fire a little early, so if the gesture isn't finished yet we simply
    // check again a moment later.
    m_tapTimer.setSingleShot(true);
    m_tapTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_tapTimer, &QTimer::timeout, this, [this] {
        if (auto count = m_taps.poll(TapCounter::Clock::now())) {
            emit tapped(*count);
        } else if (m_taps.pending() > 0) {
            m_tapTimer.start(15);
        }
    });
}

void PetWindow::setCharacter(const CharacterAsset& character)
{
    m_character = character;
    m_framesDpr = 0;  // force re-render on next paint
    update();
}

QRectF PetWindow::characterRect() const
{
    // Leave room above the animal for the sleeping "z"s.
    const qreal side = width() - 10;
    return QRectF(5, height() - side, side, side);
}

void PetWindow::rebuildFrames()
{
    const qreal dpr = devicePixelRatioF();
    const QSize logical = characterRect().size().toSize();
    auto render = [&](const QString& path) {
        QPixmap pm(logical * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QSvgRenderer svg(path);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        svg.render(&p, QRectF(QPointF(0, 0), QSizeF(logical)));
        return pm;
    };
    m_awake = render(m_character.awakeSvg);
    m_blink = render(m_character.blinkSvg);
    m_sleep = render(m_character.sleepSvg);
    m_framesDpr = dpr;
}

void PetWindow::paintEvent(QPaintEvent*)
{
    if (m_character.id.isEmpty()) {
        return;
    }
    if (!qFuzzyCompare(m_framesDpr, devicePixelRatioF())) {
        rebuildFrames();  // first paint, new character or moved to another monitor
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setOpacity(m_animator->opacity());

    // Breathing: scale around the bottom-centre so the paws stay on the "floor".
    const QRectF base = characterRect();
    const double s = m_animator->breathScale();
    const QPointF anchor(base.center().x(), base.bottom());
    painter.translate(anchor);
    painter.scale(2.0 - s, s);  // a little taller, a little narrower
    painter.translate(-anchor);

    const bool sleeping = m_animator->state() == PetState::Sleeping;
    if (sleeping) {
        painter.drawPixmap(base.topLeft(), m_sleep);
        painter.resetTransform();
        painter.setOpacity(m_animator->opacity());
        drawSleepZs(painter, base);
    } else if (m_animator->isBlinking()) {
        painter.drawPixmap(base.topLeft(), m_blink);
    } else {
        painter.drawPixmap(base.topLeft(), m_awake);
        drawPupils(painter, base);
    }
}

QPointF PetWindow::pupilOffset(const QPointF& eyeCenterWidget) const
{
    // Direction from the eye (in screen coordinates) to the mouse cursor.
    // QCursor::pos() only reads the pointer position; we never install a
    // global mouse or keyboard hook.
    const QPointF eyeGlobal = mapToGlobal(eyeCenterWidget.toPoint());
    const QPointF delta = QCursor::pos() - eyeGlobal;
    const double distance = std::hypot(delta.x(), delta.y());
    if (distance < 1.0) {
        return {};
    }
    // Pupils move further the further away the cursor is, up to maxPupilOffset.
    const double reach = m_character.maxPupilOffset * std::min(1.0, distance / 120.0);
    return delta / distance * reach;
}

void PetWindow::drawPupils(QPainter& painter, const QRectF& target)
{
    // Map from the SVG's viewBox (e.g. 200x200) to the on-screen rect.
    const double sx = target.width() / m_character.viewBox.width();
    const double sy = target.height() / m_character.viewBox.height();
    painter.save();
    painter.translate(target.topLeft());
    painter.scale(sx, sy);
    painter.setPen(Qt::NoPen);
    for (const QPointF& eye : m_character.eyeCenters) {
        const QPointF eyeWidget = target.topLeft() + QPointF(eye.x() * sx, eye.y() * sy);
        const QPointF offset = pupilOffset(eyeWidget);
        const QPointF c = eye + offset;
        painter.setBrush(m_character.irisColor);
        painter.drawEllipse(c, m_character.irisRadius, m_character.irisRadius);
        painter.setBrush(m_character.pupilColor);
        painter.drawEllipse(c, m_character.pupilRadius, m_character.pupilRadius);
        painter.setBrush(QColor(255, 255, 255, 230));  // tiny highlight = "alive" look
        painter.drawEllipse(c + QPointF(-2.6, -2.8), 2.0, 2.0);
    }
    painter.restore();
}

void PetWindow::drawSleepZs(QPainter& painter, const QRectF& target)
{
    const double sx = target.width() / m_character.viewBox.width();
    const double sy = target.height() / m_character.viewBox.height();
    const QPointF start = target.topLeft()
        + QPointF(m_character.sleepBubbleAnchor.x() * sx, m_character.sleepBubbleAnchor.y() * sy);

    // Three "z"s float up and to the right, each 1/3 of a cycle apart.
    const double t = m_animator->seconds();
    for (int i = 0; i < 3; ++i) {
        const double phase = std::fmod(t / 3.0 + i / 3.0, 1.0);  // 0..1
        const QPointF pos = start + QPointF(18 + phase * 40, -20 - phase * 70);
        QFont font = painter.font();
        font.setBold(true);
        font.setPixelSize(int(11 + phase * 12));
        painter.setFont(font);
        painter.setPen(QColor(90, 110, 170, int(255 * (1.0 - phase) * m_animator->opacity())));
        painter.drawText(pos, QStringLiteral("z"));
    }
}

// ----- Mouse handling --------------------------------------------------------

void PetWindow::mousePressEvent(QMouseEvent* event)
{
    handlePress(event);
}

void PetWindow::mouseDoubleClickEvent(QMouseEvent* event)
{
    // Qt reports the 2nd click of a quick pair as a double-click instead of a
    // press. We count clicks ourselves, so treat it as an ordinary press.
    handlePress(event);
}

void PetWindow::handlePress(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }
    m_pressed = true;
    m_dragging = false;
    m_pressGlobal = event->globalPosition().toPoint();
    m_dragOffset = m_pressGlobal - frameGeometry().topLeft();
}

void PetWindow::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_pressed) {
        return;
    }
    const QPoint global = event->globalPosition().toPoint();
    // Small jitters while clicking should not count as a drag.
    if (!m_dragging
        && (global - m_pressGlobal).manhattanLength() >= QApplication::startDragDistance()) {
        m_dragging = true;
        m_taps.reset();
        m_tapTimer.stop();
        setCursor(Qt::ClosedHandCursor);
    }
    if (m_dragging) {
        move(global - m_dragOffset);
    }
}

void PetWindow::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_pressed) {
        return;
    }
    m_pressed = false;
    if (m_dragging) {
        m_dragging = false;
        setCursor(Qt::OpenHandCursor);
        emit moved(pos());
        return;
    }
    // A click without movement is a tap.
    if (auto count = m_taps.registerTap(TapCounter::Clock::now())) {
        m_tapTimer.stop();
        emit tapped(*count);  // reached 3 taps: no need to wait
    } else {
        m_tapTimer.start(int(m_taps.window().count()) + 10);
    }
}

void PetWindow::contextMenuEvent(QContextMenuEvent* event)
{
    emit contextMenuRequested(event->globalPos());
}

}  // namespace desktoppet
