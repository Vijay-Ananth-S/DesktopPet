#pragma once

// IdleTracker.h
// -------------
// Decides when the user seems to be away (the mouse hasn't moved for a while)
// so the pet can take a nap by itself, and when they're back so it can wake.
// It only looks at the mouse position the pet already reads for eye
// tracking - never at the keyboard or other applications.
//
// Pure C++ with injected time: see tests/IdleTrackerTest.cpp.

#include <chrono>
#include <cstdlib>

namespace desktoppet {

class IdleTracker {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    enum class Event { None, BecameIdle, Returned };

    explicit IdleTracker(std::chrono::milliseconds idleAfter) : m_idleAfter(idleAfter) {}

    void setIdleAfter(std::chrono::milliseconds d) { m_idleAfter = d; }
    bool isIdle() const { return m_idle; }

    Event update(int x, int y, TimePoint now)
    {
        const bool moved = !m_started || std::abs(x - m_x) + std::abs(y - m_y) > 3;
        m_started = true;
        if (moved) {
            m_x = x;
            m_y = y;
            m_lastMove = now;
            if (m_idle) {
                m_idle = false;
                return Event::Returned;
            }
            return Event::None;
        }
        if (!m_idle && m_idleAfter.count() > 0 && now - m_lastMove >= m_idleAfter) {
            m_idle = true;
            return Event::BecameIdle;
        }
        return Event::None;
    }

private:
    std::chrono::milliseconds m_idleAfter;
    bool m_started = false;
    bool m_idle = false;
    int m_x = 0;
    int m_y = 0;
    TimePoint m_lastMove{};
};

}  // namespace desktoppet
