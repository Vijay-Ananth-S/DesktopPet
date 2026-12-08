#include "PetBehaviour.h"

#include "PetAnimator.h"
#include "PetController.h"
#include "PetWindow.h"
#include "SpeechBubble.h"

#include <QCursor>
#include <QDebug>
#include <QGuiApplication>
#include <QRandomGenerator>
#include <QScreen>
#include <QTime>

#include <cmath>

namespace desktoppet {

namespace {
constexpr int kWalkSpeedPxPerSec = 45;
constexpr int kWalkFrameMs = 33;
}  // namespace

PetBehaviour::PetBehaviour(PetWindow* window, PetAnimator* animator, PetController* controller,
                           SpeechBubble* bubble, QObject* parent)
    : QObject(parent)
    , m_window(window)
    , m_animator(animator)
    , m_controller(controller)
    , m_bubble(bubble)
    , m_idle(std::chrono::minutes(10))
{
    // --- Away detection: checks the mouse position every 2 seconds. --------
    m_idleTimer.setInterval(2000);
    m_idleTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_idleTimer, &QTimer::timeout, this, &PetBehaviour::checkIdle);
    m_idleTimer.start();

    // If the user changes sleep/wake themselves, it's no longer "our" nap.
    connect(m_controller, &PetController::stateChanged, this, [this] {
        if (!m_changingState) {
            m_autoNapped = false;
        }
    });

    // --- Wandering ---------------------------------------------------------
    m_wanderTimer.setSingleShot(true);
    connect(&m_wanderTimer, &QTimer::timeout, this, &PetBehaviour::startWalk);
    m_walkTimer.setInterval(kWalkFrameMs);
    connect(&m_walkTimer, &QTimer::timeout, this, &PetBehaviour::walkStep);
    connect(m_window, &PetWindow::pressed, this, &PetBehaviour::stopWalk);  // grabbed: stop walking
    scheduleWander();

    // --- Gentle nudges about pending tasks (every 40 minutes) -------------
    m_nudgeTimer.setInterval(40 * 60 * 1000);
    m_nudgeTimer.setTimerType(Qt::VeryCoarseTimer);
    connect(&m_nudgeTimer, &QTimer::timeout, this, &PetBehaviour::nudge);
    m_nudgeTimer.start();

    connect(m_window, &PetWindow::petted, this, &PetBehaviour::onPetted);
}

void PetBehaviour::setWanderEnabled(bool enabled)
{
    m_wander = enabled;
    if (!enabled) {
        stopWalk();
    }
}

void PetBehaviour::setNapAfterMinutes(int minutes)
{
    m_idle.setIdleAfter(std::chrono::minutes(qMax(0, minutes)));
}

QString PetBehaviour::pick(const QStringList& options) const
{
    return options.at(QRandomGenerator::global()->bounded(options.size()));
}

bool PetBehaviour::isCat() const
{
    return m_window->character().species == QLatin1String("cat");
}

void PetBehaviour::say(const QString& text, int durationMs, bool important)
{
    if (!m_chatty && !important) {
        return;  // "quiet mode": only reminders get through
    }
    m_bubble->say(text, m_window->headTopGlobal(), durationMs);
}

// ----- Talking -----------------------------------------------------------------

void PetBehaviour::greet()
{
    const int hour = QTime::currentTime().hour();
    QString hello = hour < 12 ? tr("Good morning! ☀️")
                  : hour < 17 ? tr("Good afternoon! \U0001F60A")
                              : tr("Good evening! \U0001F319");
    if (m_stats) {
        const TaskStats s = m_stats();
        if (s.pending > 0) {
            hello += QLatin1Char('\n') + tr("%n task(s) waiting for you.", nullptr, s.pending);
        }
    }
    say(hello, 5000);
}

void PetBehaviour::nudge()
{
    if (!m_stats || m_controller->state() == PetState::Sleeping) {
        return;
    }
    const TaskStats s = m_stats();
    if (s.pending == 0) {
        return;
    }
    say(pick({tr("%n task(s) left. You've got this! \U0001F4AA", nullptr, s.pending),
              tr("Psst... %n thing(s) still on your list \U0001F440", nullptr, s.pending),
              tr("Time for a quick win? %n task(s) to go.", nullptr, s.pending)}),
        6000);
}

void PetBehaviour::celebrate(bool allDone)
{
    if (m_controller->state() == PetState::Sleeping) {
        m_animator->burstHearts(2);  // a sleepy little smile
        return;
    }
    m_animator->jump();
    if (allDone) {
        m_animator->burstHearts(9);
        QTimer::singleShot(650, m_animator, &PetAnimator::jump);  // double hop!
        say(pick({tr("ALL DONE! \U0001F389 Treat time?"),
                  tr("Everything finished! You're amazing ✨")}),
            5500);
    } else {
        m_animator->burstHearts(4);
        say(pick({tr("Nice work! ✨"), tr("One down! \U0001F389"), tr("Yay, done! \U0001F44F"),
                  tr("Great job! ⭐")}),
            3000);
    }
}

void PetBehaviour::remind(const QString& taskText)
{
    // Reminders are important: wake up, hop and always show the bubble.
    if (m_controller->state() == PetState::Sleeping) {
        m_changingState = true;
        m_controller->setSleeping(false);
        m_changingState = false;
    }
    m_animator->jump();
    QTimer::singleShot(650, m_animator, &PetAnimator::jump);
    say(QStringLiteral("⏰ ") + taskText, 10000, true);
}

void PetBehaviour::onPetted()
{
    if (m_controller->state() == PetState::Sleeping) {
        m_animator->burstHearts(2);
        say(isCat() ? tr("zzz... *purr*") : tr("zzz... *tail thump*"), 2500);
        return;
    }
    m_animator->burstHearts(5);
    say(isCat() ? pick({tr("Purrrr... \U0001F495"), tr("Mrrrow~ more please!"), tr("*happy purring*")})
                : pick({tr("Woof! \U0001F495"), tr("Best human ever! \U0001F43E"), tr("*wiggles happily*")}),
        2800);
}

// ----- Napping when you're away --------------------------------------------------

void PetBehaviour::checkIdle()
{
    const QPoint p = QCursor::pos();
    switch (m_idle.update(p.x(), p.y(), IdleTracker::Clock::now())) {
    case IdleTracker::Event::BecameIdle:
        if (m_controller->state() == PetState::Awake) {
            qInfo() << "User away: pet takes a nap";
            stopWalk();
            m_changingState = true;
            m_controller->setSleeping(true);
            m_changingState = false;
            m_autoNapped = true;
        }
        break;
    case IdleTracker::Event::Returned:
        if (m_autoNapped && m_controller->state() == PetState::Sleeping) {
            m_changingState = true;
            m_controller->setSleeping(false);
            m_changingState = false;
            m_autoNapped = false;
            m_animator->jump();
            say(pick({tr("Welcome back! \U0001F44B"), tr("Oh! You're back! \U0001F60A"),
                      tr("*yawns* ...hi again!")}),
                3500);
        }
        break;
    case IdleTracker::Event::None:
        break;
    }
}

// ----- Wandering ---------------------------------------------------------------

void PetBehaviour::scheduleWander()
{
    m_wanderTimer.start(QRandomGenerator::global()->bounded(35, 90) * 1000);
}

void PetBehaviour::startWalk()
{
    scheduleWander();  // always plan the next one
    if (!m_wander || m_controller->state() != PetState::Awake || m_window->isBeingDragged()
        || m_walkTimer.isActive() || !m_window->isVisible()) {
        return;
    }
    QScreen* screen = m_window->screen();
    if (!screen) {
        return;
    }
    const QRect avail = screen->availableGeometry();
    auto* rng = QRandomGenerator::global();
    int distance = rng->bounded(50, 170) * (rng->bounded(2) ? 1 : -1);
    const int x = m_window->x();
    // Turn around rather than walk off the screen.
    if (x + distance < avail.left() || x + distance + m_window->width() > avail.right()) {
        distance = -distance;
    }
    m_walkTargetX = qBound(avail.left(), x + distance, avail.right() - m_window->width());
    if (std::abs(m_walkTargetX - x) < 20) {
        return;
    }
    m_walkX = x;
    m_window->setFacingLeft(m_walkTargetX < x);
    m_animator->setWalking(true);
    m_walkTimer.start();
}

void PetBehaviour::walkStep()
{
    if (m_controller->state() != PetState::Awake) {
        stopWalk();
        return;
    }
    const double step = kWalkSpeedPxPerSec * kWalkFrameMs / 1000.0;
    const double dir = m_walkTargetX > m_walkX ? 1.0 : -1.0;
    m_walkX += dir * step;
    if ((dir > 0 && m_walkX >= m_walkTargetX) || (dir < 0 && m_walkX <= m_walkTargetX)) {
        m_walkX = m_walkTargetX;
        m_window->move(int(std::lround(m_walkX)), m_window->y());
        stopWalk();
        return;
    }
    m_window->move(int(std::lround(m_walkX)), m_window->y());
}

void PetBehaviour::stopWalk()
{
    if (!m_walkTimer.isActive()) {
        return;
    }
    m_walkTimer.stop();
    m_animator->setWalking(false);
    // Face forward again after a moment, like stopping to look around.
    QTimer::singleShot(1200, m_window, [w = m_window] { w->setFacingLeft(false); });
    emit walkFinished(m_window->pos());
}

}  // namespace desktoppet
