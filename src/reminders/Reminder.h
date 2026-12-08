#pragma once

// Reminder.h
// ----------
// Reminders written inside a task line, pure C++ (no Qt, fully unit-tested).
//
//   "Call mum @18:30"        -> reminder at 18:30 today
//   "Stand-up @9:15"         -> 09:15
//   "Pay rent @7pm"          -> 19:00
//   "Coffee @10.30am"        -> 10:30
//
// The text stays in the notepad exactly as typed; the time is just read from
// it. ReminderScheduler decides when a reminder is due and makes sure each
// one fires only once per day.

#include "todo/Task.h"

#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace desktoppet {

struct TimeOfDay {
    int hour = 0;    // 0..23
    int minute = 0;  // 0..59
    int minutesSinceMidnight() const { return hour * 60 + minute; }
    bool operator==(const TimeOfDay& o) const { return hour == o.hour && minute == o.minute; }
};

class ReminderParser {
public:
    // Finds the first "@time" in the text. Returns nullopt if there is none or
    // it isn't a valid time (e.g. "@25:00", "email me@work").
    static std::optional<TimeOfDay> parse(const std::string& text);
    static std::string format(const TimeOfDay& t);  // "18:30"
};

struct DueReminder {
    TaskId taskId = 0;
    std::string text;
    TimeOfDay time;
};

class ReminderScheduler {
public:
    // Call about every 15-30 s with the local date (any unique number per
    // day, e.g. 20261208) and local time in minutes since midnight.
    //
    // A reminder fires when its time has arrived but is at most `graceMinutes`
    // old - so starting the app at 15:00 doesn't fire all of the morning's
    // reminders at once. Completed tasks never fire.
    std::vector<DueReminder> check(const std::vector<Task>& tasks, int dayKey, int nowMinutes,
                                   int graceMinutes = 2);

    // Already-shown reminders as "day:task:minute" strings, so they survive an
    // app restart (stored in settings.json). Only today's entries matter.
    std::vector<std::string> firedKeys() const;
    void restoreFiredKeys(const std::vector<std::string>& keys);

private:
    // (day, task id, minute) triples already shown. Editing the time of a
    // task makes it a new reminder; the same reminder never repeats.
    std::set<std::pair<int, std::pair<TaskId, int>>> m_fired;
};

}  // namespace desktoppet
