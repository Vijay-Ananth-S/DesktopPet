#include "PetAnimator.h"

#include "common/AppConfig.h"

#include <QRandomGenerator>

#include <algorithm>
#include <cmath>

namespace desktoppet {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

PetAnimator::PetAnimator(QObject* parent)
    : QObject(parent)
{
    m_clock.start();
    // PreciseTimer is unnecessary here; CoarseTimer lets Windows batch wakeups,
    // which saves power.
    m_timer.setTimerType(Qt::CoarseTimer);
    connect(&m_timer, &QTimer::timeout, this, &PetAnimator::onTick);
    scheduleNextBlink();
    updateTimerRate();
    m_timer.start();
}

void PetAnimator::setState(PetState state)
{
    if (state == m_state) {
        return;
    }
    m_state = state;
    m_blinking = false;
    scheduleNextBlink();
    updateTimerRate();
    emit frameChanged();
}

void PetAnimator::startCharacterTransition()
{
    if (m_fade == Fade::Out) {
        return;  // already fading out; the midpoint will pick up the newest character
    }
    // If we are fading in, restart the fade-out from the current opacity so it
    // looks continuous.
    const double startOpacity = m_opacity;
    m_fade = Fade::Out;
    m_fadeStartMs = m_clock.elapsed()
        - static_cast<qint64>((1.0 - startOpacity) * config::kFadeOutDuration.count());
    updateTimerRate();
}

double PetAnimator::breathScale() const
{
    // Sleeping breaths are slower and deeper than awake ones.
    const double period = m_state == PetState::Sleeping ? 3.6 : 2.4;
    const double depth = m_state == PetState::Sleeping ? 0.025 : 0.012;
    return 1.0 + depth * std::sin(2.0 * kPi * seconds() / period);
}

double PetAnimator::seconds() const
{
    return static_cast<double>(m_clock.elapsed()) / 1000.0;
}

void PetAnimator::onTick()
{
    const qint64 now = m_clock.elapsed();

    if (m_fade == Fade::Out) {
        const double t = double(now - m_fadeStartMs) / double(config::kFadeOutDuration.count());
        m_opacity = std::clamp(1.0 - t, 0.0, 1.0);
        if (t >= 1.0) {
            m_opacity = 0.0;
            emit transitionMidpoint();  // controller swaps the character now
            m_fade = Fade::In;
            m_fadeStartMs = now;
        }
    } else if (m_fade == Fade::In) {
        const double t = double(now - m_fadeStartMs) / double(config::kFadeInDuration.count());
        m_opacity = std::clamp(t, 0.0, 1.0);
        if (t >= 1.0) {
            m_opacity = 1.0;
            m_fade = Fade::None;
            updateTimerRate();
            emit transitionFinished();
        }
    }

    if (m_state == PetState::Awake) {
        if (m_blinking && now >= m_blinkEndMs) {
            m_blinking = false;
            scheduleNextBlink();
        } else if (!m_blinking && now >= m_nextBlinkMs) {
            m_blinking = true;
            m_blinkEndMs = now + 140;
        }
    }

    // Forget hearts that have finished floating away.
    m_hearts.erase(std::remove_if(m_hearts.begin(), m_hearts.end(),
                                  [now](const HeartSeed& h) { return now - h.bornMs > 1800; }),
                   m_hearts.end());
    updateTimerRate();

    emit frameChanged();
}

void PetAnimator::jump()
{
    m_jumpStartMs = m_clock.elapsed();
    updateTimerRate();
}

void PetAnimator::burstHearts(int count)
{
    auto* rng = QRandomGenerator::global();
    const qint64 now = m_clock.elapsed();
    for (int i = 0; i < count; ++i) {
        // Alternate left/right of the head so hearts don't hide behind a speech bubble.
        const double side = (i % 2 == 0 ? -1.0 : 1.0) * (38 + rng->bounded(0, 22));
        m_hearts.push_back({now + i * 120, side, side * 0.25, 0.7 + rng->bounded(60) / 100.0});
    }
    updateTimerRate();
}

void PetAnimator::setWalking(bool walking)
{
    m_walking = walking;
    updateTimerRate();
}

bool PetAnimator::effectsActive() const
{
    return m_walking || !m_hearts.isEmpty() || m_clock.elapsed() - m_jumpStartMs < 700;
}

double PetAnimator::hopOffset() const
{
    double lift = 0.0;
    const double t = double(m_clock.elapsed() - m_jumpStartMs) / 600.0;  // 0..1 over the jump
    if (t >= 0.0 && t < 1.0) {
        lift = 26.0 * 4.0 * t * (1.0 - t);  // a parabola: up and back down
    }
    if (m_walking) {
        lift += 5.0 * std::abs(std::sin(seconds() * kPi * 3.2));  // little steps
    }
    return lift;
}

QVector<PetAnimator::Heart> PetAnimator::hearts() const
{
    QVector<Heart> out;
    const qint64 now = m_clock.elapsed();
    for (const HeartSeed& h : m_hearts) {
        const double t = double(now - h.bornMs) / 1800.0;
        if (t < 0.0 || t > 1.0) {
            continue;
        }
        const double grow = std::min(1.0, t * 5.0);
        out.push_back({QPointF(h.dx + h.drift * t + 6.0 * std::sin(t * 9.0), -t * 55.0),
                       h.size * grow, 1.0 - t * t});
    }
    return out;
}

void PetAnimator::updateTimerRate()
{
    int fps = m_state == PetState::Sleeping ? config::kSleepFps : config::kAwakeFps;
    if (m_fade != Fade::None || effectsActive()) {
        fps = config::kFadeFps;  // smooth motion only while something is moving fast
    }
    if (m_timer.interval() != 1000 / fps) {
        m_timer.setInterval(1000 / fps);
    }
}

void PetAnimator::scheduleNextBlink()
{
    m_nextBlinkMs = m_clock.elapsed() + QRandomGenerator::global()->bounded(2500, 6000);
}

}  // namespace desktoppet
