#pragma once

// PetAnimator.h
// -------------
// Owns the "moving parts" of the pet that change over time:
//   * the behavioural state (awake / sleeping)
//   * breathing (a gentle scale wobble)
//   * random blinking while awake
//   * the fade-out / fade-in used when the character changes
//   * the phase of the floating "z" letters while sleeping
//   * one-off effects: a happy jump, floating hearts, the walking hop
//
// It does no drawing itself. PetWindow asks the animator for the current
// values in paintEvent(). The animator emits frameChanged() whenever the
// window should repaint, and adapts its timer rate to stay cheap on CPU.

#include "common/PetState.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVector>

namespace desktoppet {

class PetAnimator : public QObject {
    Q_OBJECT
public:
    explicit PetAnimator(QObject* parent = nullptr);

    PetState state() const { return m_state; }
    void setState(PetState state);

    // Starts fade-out; emits transitionMidpoint() when fully transparent, then
    // fades back in. Calling again during a fade simply continues the fade.
    void startCharacterTransition();
    bool isTransitioning() const { return m_fade != Fade::None; }

    double opacity() const { return m_opacity; }   // 0..1
    double breathScale() const;                    // ~1.0 +- 2%
    bool isBlinking() const { return m_blinking; }
    double seconds() const;                        // time since start, for "z" drift

    // Effects -----------------------------------------------------------------
    struct Heart {
        QPointF pos;     // offset from the pet's head, in pixels
        double scale;    // 0..1
        double alpha;    // 0..1
    };
    void jump();                          // one happy hop (~0.6 s)
    void burstHearts(int count = 5);      // hearts float up and fade
    void setWalking(bool walking);
    bool isWalking() const { return m_walking; }
    double hopOffset() const;             // pixels to lift the pet right now
    QVector<Heart> hearts() const;

signals:
    void frameChanged();
    void transitionMidpoint();
    void transitionFinished();

private:
    enum class Fade { None, Out, In };
    void onTick();
    void updateTimerRate();
    void scheduleNextBlink();

    PetState m_state = PetState::Awake;
    QTimer m_timer;
    QElapsedTimer m_clock;

    Fade m_fade = Fade::None;
    qint64 m_fadeStartMs = 0;
    double m_opacity = 1.0;

    bool effectsActive() const;

    struct HeartSeed { qint64 bornMs; double dx; double drift; double size; };
    QVector<HeartSeed> m_hearts;
    qint64 m_jumpStartMs = -100000;
    bool m_walking = false;

    bool m_blinking = false;
    qint64 m_nextBlinkMs = 0;
    qint64 m_blinkEndMs = 0;
};

}  // namespace desktoppet
