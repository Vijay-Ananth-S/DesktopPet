#include "PetWindow.h"

#include "common/AppConfig.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QCursor>
#include <QDateTime>
#include <QFont>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>

#include <algorithm>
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
    setMouseTracking(true);  // needed to notice "petting" (moving over the pet without clicking)
    setFixedSize(config::kPetWidth, config::kPetHeight);
    setCursor(Qt::OpenHandCursor);
    setToolTip(tr("Tap: notes  |  2 taps: sleep/wake  |  3 taps: quit  |  Rub: pet me!  |  Right-click: menu"));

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

void PetWindow::setFacingLeft(bool left)
{
    if (left != m_facingLeft) {
        m_facingLeft = left;
        update();
    }
}

QPoint PetWindow::headTopGlobal() const
{
    const QRectF base = characterRect();
    return mapToGlobal(QPoint(int(base.center().x()), int(base.top() + base.height() * 0.12)));
}

void PetWindow::moveEvent(QMoveEvent* event)
{
    QWidget::moveEvent(event);
    emit positionChanged();
}

void PetWindow::leaveEvent(QEvent* event)
{
    QWidget::leaveEvent(event);
    m_rubDistance = 0.0;
    m_lastHover = {};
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
    // Layers rotate and scale a little every frame, so render them at 1.5x
    // the screen resolution to keep edges crisp after transformation.
    const qreal scale = dpr * 1.5;
    const QSize logical = characterRect().size().toSize();
    auto render = [&](const QString& path) {
        QPixmap pm(logical * scale);
        pm.setDevicePixelRatio(scale);
        pm.fill(Qt::transparent);
        QSvgRenderer svg(path);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        svg.render(&p, QRectF(QPointF(0, 0), QSizeF(logical)));
        return pm;
    };
    m_tail = render(m_character.tailSvg);
    m_body = render(m_character.bodySvg);
    m_head = render(m_character.headSvg);
    m_headBlink = render(m_character.headBlinkSvg);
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

    // Hearts are drawn last, outside the mirrored / hopping transform.
    struct HeartsLast {
        PetWindow* w;
        QPainter& p;
        ~HeartsLast() { p.resetTransform(); w->drawHearts(p); }
    } heartsLast{this, painter};

    const QRectF base = characterRect();
    // Walking direction: mirror around the vertical centre line.
    if (m_facingLeft) {
        painter.translate(width(), 0);
        painter.scale(-1, 1);
    }
    painter.translate(0, -m_animator->hopOffset());
    if (m_animator->state() == PetState::Sleeping) {
        // Breathing: scale around the bottom-centre so the pet stays on the "floor".
        const double s = m_animator->breathScale();
        const QPointF anchor(base.center().x(), base.bottom());
        painter.translate(anchor);
        painter.scale(2.0 - s, s);
        painter.translate(-anchor);
        painter.drawPixmap(base, m_sleep, QRectF(m_sleep.rect()));
        painter.resetTransform();
        if (m_facingLeft) {  // keep the "z"s on the same side as the head
            painter.translate(width(), 0);
            painter.scale(-1, 1);
        }
        drawSleepZs(painter, base);
        return;
    }
    paintAwake(painter);
}

void PetWindow::paintAwake(QPainter& painter)
{
    // From here on we work in the SVG's own coordinates (0..200), so pivots
    // from character.json can be used directly.
    const QRectF base = characterRect();
    const QSizeF vb = m_character.viewBox;
    const QRectF full(QPointF(0, 0), vb);
    painter.translate(base.topLeft());
    painter.scale(base.width() / vb.width(), base.height() / vb.height());

    const double t = m_animator->seconds();
    const double breath = m_animator->breathScale();
    constexpr double kTwoPi = 6.28318530717958647692;

    // Where is the cursor relative to the pet? Used for the tail and head.
    const QPointF centreGlobal = mapToGlobal(base.center().toPoint());
    const QPointF toCursor = QCursor::pos() - centreGlobal;
    const bool cursorNear = std::hypot(toCursor.x(), toCursor.y()) < 220.0;

    // 1. Tail: a sine-wave wag around its base. Wags faster when you come close
    //    or while walking.
    const double wagHz = m_character.tailWagHz
        * (m_animator->isWalking() ? 2.4 : cursorNear ? 1.8 : 1.0);
    const double tailAngle = m_character.tailWagDegrees * std::sin(kTwoPi * wagHz * t);
    painter.save();
    painter.translate(m_character.tailPivot);
    painter.rotate(tailAngle);
    painter.translate(-m_character.tailPivot);
    painter.drawPixmap(full, m_tail, QRectF(m_tail.rect()));
    painter.restore();

    // 2. Body: breathing (a little taller and narrower, anchored at the floor).
    const QPointF floor(vb.width() / 2, vb.height() * 0.96);
    painter.save();
    painter.translate(floor);
    painter.scale(2.0 - breath, breath);
    painter.translate(-floor);
    painter.drawPixmap(full, m_body, QRectF(m_body.rect()));
    painter.restore();

    // 3. Head: rides up and down with the breath, sways gently, and leans
    //    towards the cursor. The lean is smoothed so it never snaps.
    const double lookDir = m_facingLeft ? -toCursor.x() : toCursor.x();  // mirrored when facing left
    const double lookTarget = std::clamp(lookDir / 400.0, -1.0, 1.0) * m_character.headTiltDegrees;
    m_headLook += (lookTarget - m_headLook) * 0.12;
    const double sway = 0.5 * m_character.headTiltDegrees * std::sin(kTwoPi * t / 6.0);
    painter.save();
    painter.translate(0, -(breath - 1.0) * 120.0);
    painter.translate(m_character.headPivot);
    painter.rotate(m_headLook + sway);
    painter.translate(-m_character.headPivot);
    if (m_animator->isBlinking()) {
        painter.drawPixmap(full, m_headBlink, QRectF(m_headBlink.rect()));
    } else {
        painter.drawPixmap(full, m_head, QRectF(m_head.rect()));
        drawEyes(painter);
    }
    painter.restore();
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

void PetWindow::drawEyes(QPainter& painter)
{
    const double rx = m_character.eyeWhiteRadii.width();
    const double ry = m_character.eyeWhiteRadii.height();
    const double ir = m_character.irisRadius;
    const QColor iris = m_character.irisColor;

    painter.setPen(Qt::NoPen);
    for (const QPointF& eye : m_character.eyeCenters) {
        // The painter already contains the head's movement, so mapping the
        // eye through it gives its true on-screen position.
        const QPointF eyeWidget = painter.transform().map(eye);
        const QPointF c = eye + pupilOffset(eyeWidget);

        painter.save();
        // Clip to the eye white so the iris slides "under" the eyelids.
        QPainterPath white;
        white.addEllipse(eye, rx - 1.1, ry - 1.1);
        painter.setClipPath(white);

        // Iris: darker rim, lighter towards the bottom - like light passing through.
        QRadialGradient irisGrad(c + QPointF(0, ir * 0.35), ir * 1.1);
        irisGrad.setColorAt(0.0, iris.lighter(160));
        irisGrad.setColorAt(0.55, iris);
        irisGrad.setColorAt(1.0, iris.darker(170));
        painter.setBrush(irisGrad);
        painter.drawEllipse(c, ir, ir);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(iris.darker(220), 1.1));
        painter.drawEllipse(c, ir, ir);
        painter.setPen(Qt::NoPen);

        // Pupil.
        painter.setBrush(m_character.pupilColor);
        painter.drawEllipse(c, m_character.pupilRadius, m_character.pupilRadius);

        // Upper-lid shadow gives the eye depth.
        QLinearGradient lid(eye - QPointF(0, ry), eye);
        lid.setColorAt(0.0, QColor(20, 20, 40, 90));
        lid.setColorAt(1.0, QColor(20, 20, 40, 0));
        painter.setBrush(lid);
        painter.drawEllipse(eye, rx, ry);

        // Catch-lights: one big, one small. These make eyes look "alive".
        painter.setBrush(QColor(255, 255, 255, 240));
        painter.drawEllipse(c + QPointF(-ir * 0.38, -ir * 0.42), ir * 0.34, ir * 0.30);
        painter.setBrush(QColor(255, 255, 255, 200));
        painter.drawEllipse(c + QPointF(ir * 0.40, ir * 0.38), ir * 0.14, ir * 0.14);
        painter.restore();
    }
}

void PetWindow::drawHearts(QPainter& painter)
{
    const auto hearts = m_animator->hearts();
    if (hearts.isEmpty()) {
        return;
    }
    const QRectF base = characterRect();
    const QPointF origin(base.center().x(), base.top() + base.height() * 0.38 - m_animator->hopOffset());
    painter.setPen(Qt::NoPen);
    for (const PetAnimator::Heart& h : hearts) {
        // A heart = two circles + a triangle, drawn as one path.
        const double s = 9.0 * h.scale;
        const QPointF c = origin + h.pos;
        QPainterPath path;
        path.moveTo(c + QPointF(0, s * 0.9));
        path.cubicTo(c + QPointF(-s * 1.3, -s * 0.1), c + QPointF(-s * 0.7, -s * 1.1), c + QPointF(0, -s * 0.35));
        path.cubicTo(c + QPointF(s * 0.7, -s * 1.1), c + QPointF(s * 1.3, -s * 0.1), c + QPointF(0, s * 0.9));
        QLinearGradient g(c - QPointF(0, s), c + QPointF(0, s));
        g.setColorAt(0, QColor(255, 120, 160));
        g.setColorAt(1, QColor(235, 60, 110));
        painter.setOpacity(h.alpha * m_animator->opacity());
        painter.setBrush(g);
        painter.drawPath(path);
    }
    painter.setOpacity(1.0);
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
    emit pressed();
    m_pressGlobal = event->globalPosition().toPoint();
    m_dragOffset = m_pressGlobal - frameGeometry().topLeft();
}

void PetWindow::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_pressed) {
        // Petting: moving the mouse back and forth over the pet without
        // clicking. Once enough "rubbing" distance adds up, the pet reacts.
        const QPoint p = event->position().toPoint();
        if (!m_lastHover.isNull()) {
            m_rubDistance += (p - m_lastHover).manhattanLength();
        }
        m_lastHover = p;
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        if (m_rubDistance > 650 && nowMs - m_lastPetMs > 2500) {
            m_rubDistance = 0;
            m_lastPetMs = nowMs;
            emit petted();
        }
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
