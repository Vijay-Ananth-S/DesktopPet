#include "Reminder.h"

#include <cctype>
#include <cstdio>

namespace desktoppet {

namespace {

bool isDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }

// Reads 1-2 digits starting at i. Returns -1 if there are none.
int readNumber(const std::string& s, std::size_t& i)
{
    int value = -1;
    int digits = 0;
    while (i < s.size() && isDigit(s[i]) && digits < 2) {
        value = (value < 0 ? 0 : value * 10) + (s[i] - '0');
        ++i;
        ++digits;
    }
    if (i < s.size() && isDigit(s[i])) {
        return -1;  // 3+ digits: not a time
    }
    return value;
}

std::optional<TimeOfDay> parseAt(const std::string& s, std::size_t i)
{
    int hour = readNumber(s, i);
    if (hour < 0) {
        return std::nullopt;
    }
    int minute = 0;
    if (i < s.size() && (s[i] == ':' || s[i] == '.')) {
        ++i;
        const std::size_t start = i;
        minute = readNumber(s, i);
        if (minute < 0 || i - start != 2) {
            return std::nullopt;  // minutes must be two digits: 9:05, not 9:5
        }
    }
    // Optional am/pm, with or without a space.
    std::size_t j = i;
    if (j < s.size() && s[j] == ' ') {
        ++j;
    }
    if (j + 1 < s.size()) {
        const char a = char(std::tolower(static_cast<unsigned char>(s[j])));
        const char m = char(std::tolower(static_cast<unsigned char>(s[j + 1])));
        const bool endsWord = j + 2 >= s.size() || !std::isalpha(static_cast<unsigned char>(s[j + 2]));
        if ((a == 'a' || a == 'p') && m == 'm' && endsWord) {
            if (hour < 1 || hour > 12) {
                return std::nullopt;
            }
            hour = hour % 12 + (a == 'p' ? 12 : 0);
            i = j + 2;
        }
    }
    // The time must end the "word": "@10:30" yes, "@10:30x" no.
    if (i < s.size() && std::isalnum(static_cast<unsigned char>(s[i]))) {
        return std::nullopt;
    }
    if (hour > 23 || minute > 59) {
        return std::nullopt;
    }
    return TimeOfDay{hour, minute};
}

}  // namespace

std::optional<TimeOfDay> ReminderParser::parse(const std::string& text)
{
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '@') {
            continue;
        }
        // "me@work.com": an @ glued to a word is an e-mail, not a reminder.
        if (i > 0 && std::isalnum(static_cast<unsigned char>(text[i - 1]))) {
            continue;
        }
        if (auto t = parseAt(text, i + 1)) {
            return t;
        }
    }
    return std::nullopt;
}

std::string ReminderParser::format(const TimeOfDay& t)
{
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02d:%02d", t.hour, t.minute);
    return buf;
}

std::vector<std::string> ReminderScheduler::firedKeys() const
{
    std::vector<std::string> keys;
    for (const auto& [day, rest] : m_fired) {
        keys.push_back(std::to_string(day) + ":" + std::to_string(rest.first) + ":"
                       + std::to_string(rest.second));
    }
    return keys;
}

void ReminderScheduler::restoreFiredKeys(const std::vector<std::string>& keys)
{
    for (const std::string& k : keys) {
        int day = 0;
        long long task = 0;
        int minute = 0;
        if (std::sscanf(k.c_str(), "%d:%lld:%d", &day, &task, &minute) == 3) {
            m_fired.insert({day, {TaskId(task), minute}});
        }
    }
}

std::vector<DueReminder> ReminderScheduler::check(const std::vector<Task>& tasks, int dayKey,
                                                  int nowMinutes, int graceMinutes)
{
    std::vector<DueReminder> due;
    for (const Task& task : tasks) {
        if (task.completed) {
            continue;
        }
        const auto time = ReminderParser::parse(task.text);
        if (!time) {
            continue;
        }
        const int at = time->minutesSinceMidnight();
        if (nowMinutes < at || nowMinutes - at > graceMinutes) {
            continue;  // not yet, or too long ago
        }
        // Drop entries from previous days so the set stays tiny.
        for (auto it = m_fired.begin(); it != m_fired.end();) {
            it = it->first < dayKey ? m_fired.erase(it) : std::next(it);
        }
        if (m_fired.insert({dayKey, {task.id, at}}).second) {  // .second = newly inserted
            due.push_back({task.id, task.text, *time});
        }
    }
    return due;
}

}  // namespace desktoppet
