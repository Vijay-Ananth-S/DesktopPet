#pragma once

// PetBehaviour.h
// --------------
// The pet's "personality": everything it does on its own initiative.
//
//   * Talks in speech bubbles: greetings, nudges about pending tasks,
//     reactions when you complete tasks or pet it, reminder alerts.
//   * Celebrates when you tick a task (jump + hearts), parties when all done.
//   * Reacts to petting (rubbing the mouse over it).
//   * Takes a nap when you've been away (mouse still for N minutes) and wakes
//     up to greet you when you return.
//   * Wanders: now and then takes a short walk along the screen.
//
// PetController stays in charge of state and characters; this class only
// asks it to do things, so behaviours can be added or removed independently.

#include "IdleTracker.h"
#include "todo/Task.h"

#include <QObject>
#include <QPoint>
#include <QStringList>
#include <QTimer>

#include <functional>

namespace desktoppet {

class PetAnimator;
class PetController;
class PetWindow;
class SpeechBubble;

class PetBehaviour : public QObject {
    Q_OBJECT
public:
    PetBehaviour(PetWindow* window, PetAnimator* animator, PetController* controller,
                 SpeechBubble* bubble, QObject* parent = nullptr);

    void setStatsProvider(std::function<TaskStats()> provider) { m_stats = std::move(provider); }
    void setWanderEnabled(bool enabled);
    void setChatty(bool chatty) { m_chatty = chatty; }
    void setNapAfterMinutes(int minutes);

public slots:
    void greet();
    void celebrate(bool allDone);
    void remind(const QString& taskText);
    void onPetted();
    void say(const QString& text, int durationMs = 4500, bool important = false);

signals:
    void walkFinished(const QPoint& topLeft);

private:
    void checkIdle();
    void scheduleWander();
    void startWalk();
    void walkStep();
    void stopWalk();
    void nudge();
    QString pick(const QStringList& options) const;
    bool isCat() const;

    PetWindow* m_window;
    PetAnimator* m_animator;
    PetController* m_controller;
    SpeechBubble* m_bubble;
    std::function<TaskStats()> m_stats;

    bool m_chatty = true;
    bool m_wander = true;

    IdleTracker m_idle;
    QTimer m_idleTimer;
    bool m_autoNapped = false;
    bool m_changingState = false;

    QTimer m_wanderTimer;
    QTimer m_walkTimer;
    int m_walkTargetX = 0;
    double m_walkX = 0.0;

    QTimer m_nudgeTimer;
};

}  // namespace desktoppet
