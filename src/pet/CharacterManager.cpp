#include "CharacterManager.h"

#include <algorithm>
#include <stdexcept>

namespace desktoppet {

CharacterManager::CharacterManager(std::size_t characterCount, Duration interval)
    : m_count(characterCount)
    , m_interval(interval)
{
    if (m_count == 0) {
        throw std::invalid_argument("CharacterManager needs at least one character");
    }
    if (m_interval <= Duration::zero()) {
        throw std::invalid_argument("Rotation interval must be positive");
    }
}

void CharacterManager::start(TimePoint now)
{
    m_started = true;
    restartCountdown(now);
}

std::optional<std::size_t> CharacterManager::update(TimePoint now)
{
    if (!m_started || !m_autoRotate || m_count < 2) {
        return std::nullopt;
    }
    if (now < m_nextRotation) {
        return std::nullopt;
    }
    // Modulo arithmetic gives the wrap-around: after the last character we
    // return to index 0.
    m_current = (m_current + 1) % m_count;
    restartCountdown(now);  // measured from *now*, so no catch-up bursts
    return m_current;
}

bool CharacterManager::select(std::size_t index, TimePoint now)
{
    if (index >= m_count) {
        return false;
    }
    m_current = index;
    restartCountdown(now);
    return true;
}

std::size_t CharacterManager::selectNext(TimePoint now)
{
    select((m_current + 1) % m_count, now);
    return m_current;
}

void CharacterManager::setAutoRotate(bool enabled, TimePoint now)
{
    if (enabled && !m_autoRotate) {
        restartCountdown(now);
    }
    m_autoRotate = enabled;
}

void CharacterManager::setInterval(Duration interval, TimePoint now)
{
    if (interval <= Duration::zero()) {
        return;
    }
    m_interval = interval;
    restartCountdown(now);
}

CharacterManager::Duration CharacterManager::timeUntilNextRotation(TimePoint now) const
{
    if (!m_started || !m_autoRotate) {
        return Duration::zero();
    }
    auto left = std::chrono::duration_cast<Duration>(m_nextRotation - now);
    return std::max(left, Duration::zero());
}

void CharacterManager::restartCountdown(TimePoint now)
{
    m_nextRotation = now + m_interval;
}

}  // namespace desktoppet
