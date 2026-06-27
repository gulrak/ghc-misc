//---------------------------------------------------------------------------------------
// cprint.cpp
//---------------------------------------------------------------------------------------
//
// Copyright (c) 2025, Steffen Schümann <s.schuemann@pobox.com>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//---------------------------------------------------------------------------------------

#include <ghc/cprint.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>

#if defined(_WIN32)
  #define WIN32_LEAN_AND_MEAN
  #define NOMINMAX
  #include <windows.h>
#else
  #include <sys/ioctl.h>
  #include <unistd.h>
#endif

namespace ghc {
namespace {

// Map Color to ANSI SGR codes (as string views to avoid allocations)
constexpr std::string_view ansiCodeFor(Color c) {
    switch (c) {
        case Color::RED:     return "\x1b[31m";
        case Color::GREEN:   return "\x1b[32m";
        case Color::YELLOW:  return "\x1b[33m";
        case Color::BLUE:    return "\x1b[34m";
        case Color::MAGENTA: return "\x1b[35m";
        case Color::CYAN:    return "\x1b[36m";
        case Color::BOLD:    return "\x1b[1m";
        case Color::DEFAULT: return "\x1b[0m";
    }
    return "";
}

constexpr std::string_view ansiReset() { return "\x1b[0m"; }

#if defined(_WIN32)
HANDLE handleForStream(std::ostream& os) {
    if (&os == &std::cerr || &os == &std::clog) {
        return GetStdHandle(STD_ERROR_HANDLE);
    }
    return GetStdHandle(STD_OUTPUT_HANDLE);
}

// Enable Windows 10+ virtual terminal processing once.
// If enabling VT fails, we’ll fall back to SetConsoleTextAttribute.
bool enableVtOnce(std::ostream& os) {
    static std::once_flag outOnce;
    static std::once_flag errOnce;
    static bool outVtOk = false;
    static bool errVtOk = false;
    const bool errorStream = &os == &std::cerr || &os == &std::clog;
    auto& once = errorStream ? errOnce : outOnce;
    auto& vtOk = errorStream ? errVtOk : outVtOk;
    HANDLE hOut = handleForStream(os);
    std::call_once(once, [hOut, &vtOk] {
        if (!hOut || hOut == INVALID_HANDLE_VALUE) { vtOk = false; return; }

        DWORD mode = 0;
        if (!GetConsoleMode(hOut, &mode)) { vtOk = false; return; }

        DWORD desired = mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        if (!SetConsoleMode(hOut, desired)) {
            // Some terminals (e.g., old cmd) refuse VT. That’s fine; we’ll fallback.
            vtOk = false;
            return;
        }
        vtOk = true;
    });
    return vtOk;
}

WORD winColorAttrFor(Color c, WORD original) {
    switch (c) {
        case Color::RED:     return FOREGROUND_RED   | FOREGROUND_INTENSITY;
        case Color::GREEN:   return FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case Color::YELLOW:  return FOREGROUND_RED   | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case Color::BLUE:    return FOREGROUND_BLUE  | FOREGROUND_INTENSITY;
        case Color::MAGENTA: return FOREGROUND_RED   | FOREGROUND_BLUE  | FOREGROUND_INTENSITY;
        case Color::CYAN:    return FOREGROUND_GREEN | FOREGROUND_BLUE  | FOREGROUND_INTENSITY;
        case Color::BOLD:    return original | FOREGROUND_INTENSITY;
        case Color::DEFAULT: return 0; // We'll restore saved attributes.
    }
    return 0;
}
#endif

// Serialize writes so multi-threaded calls don’t interleave.
std::mutex& outMutex() {
    static std::mutex m;
    return m;
}

void emitColoredUnlocked(std::ostream& os, Color color, std::string_view text) {
#if defined(_WIN32)
    // Try VT first for consistent ANSI handling.
    if (enableVtOnce(os)) {
        const auto pre = ansiCodeFor(color);
        if (!pre.empty()) os << pre;
        os << text;
        if (!pre.empty()) os << ansiReset();
        return;
    }

    HANDLE hOut = handleForStream(os);
    if (hOut && hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        WORD original = 0;
        if (GetConsoleScreenBufferInfo(hOut, &info)) {
            original = info.wAttributes;
        }

        WORD apply = winColorAttrFor(color, original);
        if (apply != original) {
            SetConsoleTextAttribute(hOut, apply);
            os << text;
            SetConsoleTextAttribute(hOut, original);
        } else {
            os << text;
        }
        return;
    }

    // If all else fails, just print plain text.
    os << text;
#else
    // POSIX: ANSI sequences are widely supported.
    const auto pre = ansiCodeFor(color);
    if (!pre.empty()) os << pre;
    os << text;
    if (!pre.empty()) os << ansiReset();
#endif
}

int terminalWidth(std::ostream& os) {
#if defined(_WIN32)
    HANDLE hOut = handleForStream(os);
    if (hOut && hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (GetConsoleScreenBufferInfo(hOut, &info)) {
            return info.srWindow.Right - info.srWindow.Left + 1;
        }
    }
#else
    winsize size{};
    int fd = (&os == &std::cerr || &os == &std::clog) ? STDERR_FILENO : STDOUT_FILENO;
    if (ioctl(fd, TIOCGWINSZ, &size) == 0 && size.ws_col > 0) {
        return size.ws_col;
    }
#endif
    if (const char* columns = std::getenv("COLUMNS")) {
        int parsed = std::atoi(columns);
        if (parsed > 0) {
            return parsed;
        }
    }
    return 80;
}

std::string elapsedString(std::chrono::milliseconds elapsed) {
    using namespace std::chrono;
    auto seconds = duration_cast<std::chrono::seconds>(elapsed);
    auto millis = elapsed - seconds;
    return fmt::format("[{:02}.{:03}]", seconds.count(), millis.count());
}

struct DiffRange {
    std::size_t begin{};
    std::size_t end{};
};

DiffRange differingRange(std::string_view lhs, std::string_view rhs) {
    std::size_t prefix = 0;
    const auto commonSize = std::min(lhs.size(), rhs.size());
    while (prefix < commonSize && lhs[prefix] == rhs[prefix]) {
        ++prefix;
    }

    std::size_t suffix = 0;
    while (suffix < lhs.size() - prefix && suffix < rhs.size() - prefix && lhs[lhs.size() - 1 - suffix] == rhs[rhs.size() - 1 - suffix]) {
        ++suffix;
    }

    return {prefix, lhs.size() - suffix};
}

void appendColored(std::string& out, Color color, std::string_view text) {
    if (text.empty()) {
        return;
    }

    const auto pre = ansiCodeFor(color);
    if (!pre.empty()) {
        out.append(pre);
    }
    out.append(text);
    if (!pre.empty()) {
        out.append(ansiReset());
    }
}

void appendDiffLine(std::string& out, std::string_view prefix, std::string_view text, DiffRange range) {
    appendColored(out, Color::DEFAULT, prefix);
    out.append(text.substr(0, range.begin));
    appendColored(out, Color::RED, text.substr(range.begin, range.end - range.begin));
    out.append(text.substr(range.end));
    out.push_back('\n');
}

void appendAlignedDiffLine(std::string& out, std::string_view prefix, std::string_view text, std::string_view other) {
    appendColored(out, Color::DEFAULT, prefix);
    std::size_t pos = 0;
    while (pos < text.size()) {
        const bool differs = text[pos] != other[pos];
        std::size_t end = pos + 1;
        while (end < text.size() && (text[end] != other[end]) == differs) {
            ++end;
        }
        const auto span = text.substr(pos, end - pos);
        if (differs) {
            appendColored(out, Color::RED, span);
        }
        else {
            out.append(span);
        }
        pos = end;
    }

    out.push_back('\n');
}

} // namespace

void detail::emitColored(std::ostream& os, Color color, std::string_view text) {
    std::lock_guard<std::mutex> lock(outMutex());
    emitColoredUnlocked(os, color, text);
}

std::string formatDiff(std::string_view expected, std::string_view actual)
{
    std::string result;
    result.reserve(expected.size() + actual.size() + 64);

    if (expected.size() == actual.size()) {
        appendAlignedDiffLine(result, "expected: ", expected, actual);
        appendAlignedDiffLine(result, "actual:   ", actual, expected);
    }
    else {
        const auto expectedRange = differingRange(expected, actual);
        const auto actualRange = differingRange(actual, expected);
        appendDiffLine(result, "expected: ", expected, expectedRange);
        appendDiffLine(result, "actual:   ", actual, actualRange);
    }

    return result;
}

void showDiff(std::string_view expected, std::string_view actual, std::ostream& os)
{
    const auto diff = formatDiff(expected, actual);
    std::lock_guard<std::mutex> lock(outMutex());
    os << diff;
    os << std::flush;
}

ProgressBar::ProgressBar(std::ostream& os)
    : _os(os)
    , _start(std::chrono::steady_clock::now())
{
}

ProgressBar::~ProgressBar()
{
    if (!_finished) {
        finish(false);
    }
}

void ProgressBar::update(double percent, Color barColor, std::string_view text) {
    if (_textSize == std::string::npos) {
        _textSize = text.size();
    } else if (text.size() != _textSize) {
        throw std::invalid_argument("ProgressBar text must keep the same size for each update");
    }

    constexpr std::array<std::string_view, 8> activity = {
        "⣾", "⣷", "⣯", "⣟", "⡿","⢿", "⣻", "⣽"
    };

    constexpr auto activityStep = std::chrono::milliseconds(200);
    const auto elapsedDuration = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - _start);
    const auto activityIndex = static_cast<std::size_t>(elapsedDuration / activityStep) % activity.size();
    _percent = percent;
    _barColor = barColor;
    _text = text;

    render(activity[activityIndex], Color::CYAN);
}

void ProgressBar::finish(bool success) {
    const auto resultColor = success ? Color::GREEN : Color::RED;
    const auto previousBarColor = _barColor;
    _barColor = resultColor;
    render(success ? "✓" : "✗", resultColor);
    _barColor = previousBarColor;
    std::lock_guard<std::mutex> lock(outMutex());
    _os << '\n' << std::flush;
    _finished = true;
}

void ProgressBar::render(std::string_view indicator, Color indicatorColor) {
    const auto clamped = std::isfinite(_percent) ? std::clamp(_percent, 0.0, 100.0) : 0.0;
    const auto rounded = static_cast<int>(std::lround(clamped));
    const auto pct = fmt::format("{:3d}%", rounded);
    const auto elapsedDuration = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - _start);
    const auto elapsed = elapsedString(elapsedDuration);

    // Visible fixed width: activity + spaces + elapsed + bar brackets + percent + optional text.
    const std::size_t textPadding = _text.empty() ? 0 : 1;
    const std::size_t fixedWidth = 1 + 1 + elapsed.size() + 1 + 2 + 1 + pct.size() + textPadding + _text.size();
    const auto termWidth = static_cast<std::size_t>(std::max(terminalWidth(_os), 0));
    const std::size_t barWidth = std::max<std::size_t>(10, termWidth > fixedWidth ? termWidth - fixedWidth : 10);
    const auto filled = static_cast<std::size_t>(std::lround((clamped / 100.0) * static_cast<double>(barWidth)));
    const std::string fill(std::min(filled, barWidth), '#');
    const std::string empty(barWidth - fill.size(), '-');

    std::lock_guard<std::mutex> lock(outMutex());
    _os << '\r';
    emitColoredUnlocked(_os, indicatorColor, indicator);
    _os << ' ' << elapsed << " [";
    emitColoredUnlocked(_os, _barColor, fill);
    _os << empty << "] " << pct;
    if (!_text.empty()) {
        _os << ' ' << _text;
    }
    const auto visibleSize = fixedWidth + barWidth;
    if (_lastVisibleSize > visibleSize) {
        _os << std::string(_lastVisibleSize - visibleSize, ' ');
        _os << '\r';
        emitColoredUnlocked(_os, indicatorColor, indicator);
        _os << ' ' << elapsed << " [";
        emitColoredUnlocked(_os, _barColor, fill);
        _os << empty << "] " << pct;
        if (!_text.empty()) {
            _os << ' ' << _text;
        }
    }
    _os << std::flush;

    _lastVisibleSize = visibleSize;
}

} // namespace ghc
