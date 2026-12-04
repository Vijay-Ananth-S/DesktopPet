#pragma once

// CharacterManager.h
// ------------------
// Decides WHICH character is shown and WHEN it changes. It knows nothing
// about Qt, windows, SVG files or timers: callers pass in the current time.
// That makes the five-minute rotation fully unit-testable without waiting
// five real minutes (see tests/CharacterManagerTest.cpp).
//
// Timer policy (the rules the rest of the app relies on):
//   * When auto-rotation is on, the next change is due `interval` after the
//     last change (or after start()).
//   * Manual selection shows the chosen character immediately and restarts
//     the countdown: the next automatic change is one full interval later,
//     continuing from the chosen character (A -> pick D -> D, E, A, B ...).
//   * Turning auto-rotation off freezes the current character. Turning it on
//     again starts a fresh full interval.
//   * If the PC was suspended and many intervals passed, the pet advances
//     only ONE character (no rapid catch-up), then waits a full interval.

#include <chrono>
#include <cstddef>
#include <optional>

namespace desktoppet {

class CharacterManager {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = std::chrono::milliseconds;

    explicit CharacterManager(std::size_t characterCount, Duration interval);

    // Begin counting from `now`. Call once when the pet appears.
    void start(TimePoint now);

    // Call periodically (e.g. once per second). Returns the new index when a
    // rotation happened, otherwise std::nullopt.
    std::optional<std::size_t> update(TimePoint now);

    // Manual choice from the menu. Returns false for an invalid index.
    bool select(std::size_t index, TimePoint now);

    // Convenience for a "Next character" menu item; follows the manual policy.
    std::size_t selectNext(TimePoint now);

    void setAutoRotate(bool enabled, TimePoint now);
    bool autoRotate() const { return m_autoRotate; }

    void setInterval(Duration interval, TimePoint now);
    Duration interval() const { return m_interval; }

    std::size_t currentIndex() const { return m_current; }
    std::size_t characterCount() const { return m_count; }

    // Time left until the next automatic change (zero if disabled/not started).
    Duration timeUntilNextRotation(TimePoint now) const;

private:
    void restartCountdown(TimePoint now);

    std::size_t m_count = 0;
    std::size_t m_current = 0;
    Duration m_interval;
    bool m_autoRotate = true;
    bool m_started = false;
    TimePoint m_nextRotation{};
};

}  // namespace desktoppet
