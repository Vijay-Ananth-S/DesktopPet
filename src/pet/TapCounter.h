#pragma once

// TapCounter.h
// ------------
// Turns individual clicks into "1 tap", "2 taps" or "3 taps" gestures.
//
// Why not use Qt's double-click event? Because we need THREE gestures, and a
// double-click must not fire as soon as the second click lands - the user may
// still be about to click a third time. So we count clicks and only decide
// once the user pauses for `window` milliseconds (or reaches the maximum).
//
//   click .. click .. (pause)          -> 2 taps  (sleep / wake)
//   click .. click .. click            -> 3 taps  (quit app, resolved at once)
//
// Pure C++ with injected time, so tests can drive it precisely.

#include <chrono>
#include <optional>

namespace desktoppet {

class TapCounter {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = std::chrono::milliseconds;

    explicit TapCounter(Duration window = Duration(380), int maxTaps = 3)
        : m_window(window), m_maxTaps(maxTaps) {}

    // Record a click. Returns the final count immediately if maxTaps reached.
    std::optional<int> registerTap(TimePoint now)
    {
        if (m_count > 0 && now - m_lastTap > m_window) {
            m_count = 0;  // too slow: this click starts a new gesture
        }
        ++m_count;
        m_lastTap = now;
        if (m_count >= m_maxTaps) {
            return take();
        }
        return std::nullopt;
    }

    // Call after `window()` has passed since the last tap. Returns the count
    // if the gesture is complete, otherwise std::nullopt.
    std::optional<int> poll(TimePoint now)
    {
        if (m_count > 0 && now - m_lastTap >= m_window) {
            return take();
        }
        return std::nullopt;
    }

    void reset() { m_count = 0; }
    Duration window() const { return m_window; }
    int pending() const { return m_count; }

private:
    int take()
    {
        const int result = m_count;
        m_count = 0;
        return result;
    }

    Duration m_window;
    int m_maxTaps;
    int m_count = 0;
    TimePoint m_lastTap{};
};

}  // namespace desktoppet
