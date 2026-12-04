#include "PetController.h"

#include "PetAnimator.h"
#include "PetWindow.h"
#include "common/AppConfig.h"

#include <QDebug>

namespace desktoppet {

namespace {
CharacterManager::TimePoint now()
{
    return CharacterManager::Clock::now();
}
}  // namespace

PetController::PetController(QVector<CharacterAsset> characters, PetWindow* window,
                             PetAnimator* animator, std::chrono::milliseconds rotationInterval,
                             QObject* parent)
    : QObject(parent)
    , m_characters(std::move(characters))
    , m_window(window)
    , m_animator(animator)
    , m_manager(std::size_t(m_characters.size()), rotationInterval)
{
    // A cheap 1-second "heartbeat". The real decision (has 5 minutes passed?)
    // lives in CharacterManager, which compares steady-clock timestamps, so
    // timer jitter never accumulates into drift.
    m_rotationTimer.setInterval(int(config::kRotationCheckPeriod.count()));
    m_rotationTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_rotationTimer, &QTimer::timeout, this, [this] {
        if (auto next = m_manager.update(now())) {
            qInfo() << "Auto-rotating to" << m_characters[int(*next)].name;
            beginTransitionTo(*next);
        }
    });

    connect(m_animator, &PetAnimator::transitionMidpoint, this, &PetController::onTransitionMidpoint);
    connect(m_window, &PetWindow::tapped, this, &PetController::onTapped);
}

void PetController::start(int initialIndex, bool autoRotate, PetState initialState)
{
    if (initialIndex < 0 || initialIndex >= m_characters.size()) {
        initialIndex = 0;
    }
    m_manager.start(now());
    m_manager.select(std::size_t(initialIndex), now());
    m_manager.setAutoRotate(autoRotate, now());
    m_window->setCharacter(m_characters[initialIndex]);
    m_animator->setState(initialState);
    m_rotationTimer.start();
}

PetState PetController::state() const
{
    return m_animator->state();
}

int PetController::indexOf(const QString& characterId) const
{
    for (int i = 0; i < m_characters.size(); ++i) {
        if (m_characters[i].id == characterId) {
            return i;
        }
    }
    return -1;
}

void PetController::selectCharacter(int index)
{
    if (index < 0 || index >= m_characters.size() || index == currentIndex()) {
        return;
    }
    m_manager.select(std::size_t(index), now());  // also restarts the 5-minute countdown
    beginTransitionTo(std::size_t(index));
}

void PetController::nextCharacter()
{
    beginTransitionTo(m_manager.selectNext(now()));
}

void PetController::setAutoRotate(bool enabled)
{
    if (enabled == m_manager.autoRotate()) {
        return;
    }
    m_manager.setAutoRotate(enabled, now());
    emit autoRotateChanged(enabled);
}

void PetController::setSleeping(bool sleeping)
{
    const PetState target = sleeping ? PetState::Sleeping : PetState::Awake;
    if (target == m_animator->state()) {
        return;
    }
    // Only the animation changes. Rotation, notes and tasks keep running, and
    // Windows power state is never touched.
    m_animator->setState(target);
    emit stateChanged(target);
}

void PetController::toggleSleep()
{
    setSleeping(m_animator->state() == PetState::Awake);
}

void PetController::onTapped(int count)
{
    switch (count) {
    case 1: emit notepadRequested(); break;
    case 2: toggleSleep(); break;
    default: emit quitRequested(); break;
    }
}

void PetController::beginTransitionTo(std::size_t index)
{
    m_pendingIndex = int(index);
    m_animator->startCharacterTransition();
}

void PetController::onTransitionMidpoint()
{
    // The pet is fully transparent now: swap the artwork. The animator keeps
    // its state, so a sleeping pet wakes up as a *different* sleeping pet.
    if (m_pendingIndex < 0) {
        return;
    }
    m_window->setCharacter(m_characters[m_pendingIndex]);
    emit characterChanged(m_pendingIndex);
    m_pendingIndex = -1;
}

}  // namespace desktoppet
