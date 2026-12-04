#include "LineTaskSync.h"

#include <algorithm>

namespace desktoppet {

namespace {

std::string trim(const std::string& s)
{
    const char* ws = " \t\r\n\f\v";
    const auto first = s.find_first_not_of(ws);
    if (first == std::string::npos) {
        return {};
    }
    const auto last = s.find_last_not_of(ws);
    return s.substr(first, last - first + 1);
}

std::vector<std::string> splitLines(const std::string& text)
{
    std::vector<std::string> lines;
    std::string current;
    for (char ch : text) {
        if (ch == '\n') {
            lines.push_back(current);
            current.clear();
        } else {
            current += ch;
        }
    }
    lines.push_back(current);
    return lines;
}

std::string joinLines(const std::vector<std::string>& lines)
{
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) {
            out += '\n';
        }
        out += lines[i];
    }
    return out;
}

// Index (into all lines) of the n-th non-empty line, or npos.
std::size_t lineIndexOfTask(const std::vector<std::string>& lines, std::size_t taskIndex)
{
    std::size_t seen = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!trim(lines[i]).empty()) {
            if (seen == taskIndex) {
                return i;
            }
            ++seen;
        }
    }
    return std::string::npos;
}

}  // namespace

std::vector<std::string> LineTaskSync::extractTasks(const std::string& text)
{
    std::vector<std::string> tasks;
    for (const std::string& line : splitLines(text)) {
        std::string t = trim(line);
        if (!t.empty()) {
            tasks.push_back(std::move(t));
        }
    }
    return tasks;
}

SyncResult LineTaskSync::sync(const std::vector<LineEntry>& previous,
                              const std::vector<std::string>& lines)
{
    const std::size_t n = previous.size();
    const std::size_t m = lines.size();

    // --- Step 1: LCS table. lcs[i][j] = LCS length of previous[i..] and lines[j..].
    // Notepads are small (tens or hundreds of lines), so O(n*m) is fine.
    std::vector<std::vector<int>> lcs(n + 1, std::vector<int>(m + 1, 0));
    for (std::size_t i = n; i-- > 0;) {
        for (std::size_t j = m; j-- > 0;) {
            lcs[i][j] = previous[i].text == lines[j]
                ? lcs[i + 1][j + 1] + 1
                : std::max(lcs[i + 1][j], lcs[i][j + 1]);
        }
    }

    // Walk the table to list matched pairs (oldIndex, newIndex).
    std::vector<std::pair<std::size_t, std::size_t>> matches;
    for (std::size_t i = 0, j = 0; i < n && j < m;) {
        if (previous[i].text == lines[j]) {
            matches.emplace_back(i, j);
            ++i;
            ++j;
        } else if (lcs[i + 1][j] >= lcs[i][j + 1]) {
            ++i;
        } else {
            ++j;
        }
    }
    matches.emplace_back(n, m);  // sentinel: closes the final gap

    // --- Step 2: resolve each gap between matches.
    SyncResult result;
    result.entries.resize(m);
    std::size_t oldPos = 0;
    std::size_t newPos = 0;
    for (const auto& [oldMatch, newMatch] : matches) {
        const std::size_t oldGap = oldMatch - oldPos;
        const std::size_t newGap = newMatch - newPos;
        const std::size_t paired = std::min(oldGap, newGap);

        for (std::size_t k = 0; k < paired; ++k) {  // edited lines
            const LineEntry& old = previous[oldPos + k];
            result.entries[newPos + k] = {lines[newPos + k], old.taskId};
            if (old.taskId != 0) {
                result.updated.emplace_back(old.taskId, lines[newPos + k]);
            } else {
                result.created.push_back(newPos + k);
            }
        }
        for (std::size_t k = paired; k < newGap; ++k) {  // inserted lines
            result.entries[newPos + k] = {lines[newPos + k], 0};
            result.created.push_back(newPos + k);
        }
        for (std::size_t k = paired; k < oldGap; ++k) {  // deleted lines
            if (previous[oldPos + k].taskId != 0) {
                result.removed.push_back(previous[oldPos + k].taskId);
            }
        }

        if (oldMatch < n && newMatch < m) {  // the unchanged line itself
            result.entries[newMatch] = previous[oldMatch];
            if (previous[oldMatch].taskId == 0) {
                result.created.push_back(newMatch);
            }
        }
        oldPos = oldMatch + 1;
        newPos = newMatch + 1;
    }
    std::sort(result.created.begin(), result.created.end());
    return result;
}

std::string LineTaskSync::replaceTaskLine(const std::string& text, std::size_t taskIndex,
                                          const std::string& newText)
{
    std::vector<std::string> lines = splitLines(text);
    const std::size_t idx = lineIndexOfTask(lines, taskIndex);
    if (idx == std::string::npos) {
        return text;
    }
    lines[idx] = newText;
    return joinLines(lines);
}

std::string LineTaskSync::removeTaskLine(const std::string& text, std::size_t taskIndex)
{
    std::vector<std::string> lines = splitLines(text);
    const std::size_t idx = lineIndexOfTask(lines, taskIndex);
    if (idx == std::string::npos) {
        return text;
    }
    lines.erase(lines.begin() + std::ptrdiff_t(idx));
    return joinLines(lines);
}

}  // namespace desktoppet
