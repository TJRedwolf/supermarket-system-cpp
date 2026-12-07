#include "ConsoleUI.h"
#include "Exceptions.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <thread>

namespace supermarket {

void ConsoleUI::clear() {
#ifdef _WIN32
    int rc = std::system("cls");
#else
    int rc = std::system("clear");
#endif
    (void)rc;
}

void ConsoleUI::pause(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string dummy;
    std::getline(std::cin, dummy);
}

void ConsoleUI::sleepMs(unsigned int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void ConsoleUI::loading(const std::string& label, int dots, unsigned int intervalMs) {
    std::cout << label << std::flush;
    for (int i = 0; i < dots; ++i) {
        std::cout << '.' << std::flush;
        sleepMs(intervalMs);
    }
    std::cout << '\n';
}

bool ConsoleUI::isColorEnabled() {
    const char* noColor = std::getenv("NO_COLOR");
    if (noColor != nullptr && noColor[0] != '\0') {
        return false;
    }
    const char* term = std::getenv("TERM");
    if (term != nullptr && std::string(term) == "dumb") {
        return false;
    }
    return true;
}

std::string ConsoleUI::ansiCode(ConsoleColor color) {
    switch (color) {
        case ConsoleColor::Cyan:     return "\033[36m";
        case ConsoleColor::Green:    return "\033[32m";
        case ConsoleColor::Yellow:   return "\033[33m";
        case ConsoleColor::Red:      return "\033[31m";
        case ConsoleColor::Blue:     return "\033[34m";
        case ConsoleColor::Magenta:  return "\033[35m";
        case ConsoleColor::Dim:      return "\033[2m";
        case ConsoleColor::BoldCyan: return "\033[1;36m";
        case ConsoleColor::Reverse:  return "\033[7m";
        case ConsoleColor::Default:
        default:                     return "";
    }
}

std::string ConsoleUI::colorize(const std::string& text, ConsoleColor color, bool enabled) {
    if (!enabled || color == ConsoleColor::Default) {
        return text;
    }
    std::string code = ansiCode(color);
    if (code.empty()) {
        return text;
    }
    return code + text + "\033[0m";
}

std::string ConsoleUI::titleText(const std::string& text, bool enabled) {
    return colorize(text, ConsoleColor::BoldCyan, enabled);
}

std::string ConsoleUI::successText(const std::string& text, bool enabled) {
    return colorize(text, ConsoleColor::Green, enabled);
}

std::string ConsoleUI::warningText(const std::string& text, bool enabled) {
    return colorize(text, ConsoleColor::Yellow, enabled);
}

std::string ConsoleUI::errorText(const std::string& text, bool enabled) {
    return colorize(text, ConsoleColor::Red, enabled);
}

std::string ConsoleUI::highlightText(const std::string& text, bool enabled) {
    return colorize(text, ConsoleColor::Reverse, enabled);
}

void ConsoleUI::printSuccess(const std::string& message) {
    std::cout << successText(message) << '\n';
}

void ConsoleUI::printWarning(const std::string& message) {
    std::cout << warningText(message) << '\n';
}

void ConsoleUI::printError(const std::string& message) {
    std::cout << errorText(message) << '\n';
}

int ConsoleUI::displayWidth(const std::string& text) {
    int width = 0;
    std::size_t i = 0;
    const std::size_t len = text.size();

    while (i < len) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        // Skip ANSI CSI escape sequences (\033[...m) so colored cells align accurately.
        if (c == 0x1B && i + 1 < len && text[i + 1] == '[') {
            i += 2;
            while (i < len) {
                unsigned char seq = static_cast<unsigned char>(text[i]);
                ++i;
                if (seq >= 0x40 && seq <= 0x7E) {
                    break;
                }
            }
            continue;
        }
        if (c < 0x80) {
            // ASCII: printable characters take 1 column; control chars take 0.
            if (c >= 0x20 && c != 0x7F) {
                width += 1;
            }
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < len) {
            // 2-byte UTF-8 sequence (Latin, Greek, Cyrillic, etc.)
            width += 1;
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < len) {
            // 3-byte UTF-8 sequence (CJK Unified Ideographs, box-drawing, fullwidth)
            // Box-drawing characters U+2500..U+257F (E2 94 80 .. E2 95 BF) are 1 column wide.
            if (c == 0xE2 &&
                (static_cast<unsigned char>(text[i + 1]) == 0x94 ||
                 static_cast<unsigned char>(text[i + 1]) == 0x95)) {
                width += 1;
            } else {
                width += 2;
            }
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < len) {
            // 4-byte UTF-8 sequence (Supplementary planes, emojis)
            width += 2;
            i += 4;
        } else {
            // Malformed or truncated UTF-8 byte: advance safely by 1.
            width += 1;
            i += 1;
        }
    }
    return width;
}

std::string ConsoleUI::padRight(const std::string& text, int width, char fill) {
    int used = displayWidth(text);
    if (used >= width) {
        return text;
    }
    return text + std::string(static_cast<std::size_t>(width - used), fill);
}

std::string ConsoleUI::padLeft(const std::string& text, int width, char fill) {
    int used = displayWidth(text);
    if (used >= width) {
        return text;
    }
    return std::string(static_cast<std::size_t>(width - used), fill) + text;
}

std::string ConsoleUI::padCenter(const std::string& text, int width, char fill) {
    int used = displayWidth(text);
    if (used >= width) {
        return text;
    }
    int totalPad = width - used;
    int leftPad = totalPad / 2;
    int rightPad = totalPad - leftPad;
    return std::string(static_cast<std::size_t>(leftPad), fill) +
           text +
           std::string(static_cast<std::size_t>(rightPad), fill);
}

std::string ConsoleUI::alignText(const std::string& text, int width, Align align, char fill) {
    switch (align) {
        case Align::Right:  return padLeft(text, width, fill);
        case Align::Center: return padCenter(text, width, fill);
        case Align::Left:
        default:            return padRight(text, width, fill);
    }
}

void ConsoleUI::printText(const std::string& text, int width) {
    std::cout << padRight(text, width);
}

void ConsoleUI::printSeparator(int width, char ch) {
    if (width > 0) {
        std::cout << std::string(static_cast<std::size_t>(width), ch) << '\n';
    } else {
        std::cout << '\n';
    }
}

void ConsoleUI::printHeader(const std::string& title, int width) {
    std::cout << '\n' << titleText("===== " + title + " =====") << '\n';
    printSeparator(width, '-');
}

std::string ConsoleUI::repeatUtf8(const std::string& glyph, int count) {
    std::string out;
    if (count <= 0) {
        return out;
    }
    out.reserve(glyph.size() * static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        out += glyph;
    }
    return out;
}

void ConsoleUI::printTable(const std::vector<TableColumn>& columns,
                           const std::vector<std::vector<std::string>>& rows,
                           bool useColor) {
    if (columns.empty()) {
        return;
    }

    const std::size_t colCount = columns.size();
    std::vector<int> widths(colCount, 0);
    for (std::size_t c = 0; c < colCount; ++c) {
        widths[c] = std::max(columns[c].width, displayWidth(columns[c].header));
    }
    for (const auto& row : rows) {
        const std::size_t limit = std::min(colCount, row.size());
        for (std::size_t c = 0; c < limit; ++c) {
            widths[c] = std::max(widths[c], displayWidth(row[c]));
        }
    }

    auto makeBorder = [&](const std::string& left,
                          const std::string& mid,
                          const std::string& right) {
        std::string line = left;
        for (std::size_t c = 0; c < colCount; ++c) {
            line += repeatUtf8("─", widths[c] + 2);
            line += (c + 1 < colCount) ? mid : right;
        }
        return line;
    };

    const std::string topBorder = makeBorder("┌", "┬", "┐");
    const std::string midBorder = makeBorder("├", "┼", "┤");
    const std::string botBorder = makeBorder("└", "┴", "┘");

    std::cout << colorize(topBorder, ConsoleColor::Dim, useColor) << '\n';

    // Header row
    std::cout << colorize("│", ConsoleColor::Dim, useColor);
    for (std::size_t c = 0; c < colCount; ++c) {
        std::string cell = alignText(columns[c].header, widths[c], columns[c].align);
        std::cout << ' ' << titleText(cell, useColor) << ' '
                  << colorize("│", ConsoleColor::Dim, useColor);
    }
    std::cout << '\n';

    std::cout << colorize(midBorder, ConsoleColor::Dim, useColor) << '\n';

    // Data rows
    for (const auto& row : rows) {
        std::cout << colorize("│", ConsoleColor::Dim, useColor);
        for (std::size_t c = 0; c < colCount; ++c) {
            std::string raw = (c < row.size()) ? row[c] : "";
            std::cout << ' ' << alignText(raw, widths[c], columns[c].align) << ' '
                      << colorize("│", ConsoleColor::Dim, useColor);
        }
        std::cout << '\n';
    }

    std::cout << colorize(botBorder, ConsoleColor::Dim, useColor) << '\n';
}

void ConsoleUI::printStatusBar(const std::string& systemName,
                               const std::string& roleName,
                               const std::string& username,
                               const std::string& extraInfo,
                               int minWidth) {
    const bool useColor = isColorEnabled();
    std::string content = titleText(systemName, useColor) +
                          " | 角色: " + highlightText(" " + roleName + " ", useColor) +
                          " | 用户: " + successText(username.empty() ? "未登录" : username, useColor);
    if (!extraInfo.empty()) {
        content += " | " + warningText(extraInfo, useColor);
    }

    int contentWidth = displayWidth(content);
    int innerWidth = std::max(minWidth - 2, contentWidth + 2);
    std::string borderLine = repeatUtf8("─", innerWidth);

    std::cout << colorize("┌" + borderLine + "┐", ConsoleColor::Cyan, useColor) << '\n';
    std::cout << colorize("│", ConsoleColor::Cyan, useColor) << ' '
              << padRight(content, innerWidth - 2) << ' '
              << colorize("│", ConsoleColor::Cyan, useColor) << '\n';
    std::cout << colorize("└" + borderLine + "┘", ConsoleColor::Cyan, useColor) << '\n';
}

std::string ConsoleUI::trim(const std::string& text) {
    const char* ws = " \t\r\n";
    std::size_t start = text.find_first_not_of(ws);
    if (start == std::string::npos) {
        return "";
    }
    std::size_t end = text.find_last_not_of(ws);
    return text.substr(start, end - start + 1);
}

int ConsoleUI::parseInt(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) {
        throw InvalidInputException("整数输入不能为空");
    }
    std::size_t pos = 0;
    long long val = 0;
    try {
        val = std::stoll(s, &pos, 10);
    } catch (const std::exception&) {
        throw InvalidInputException("无效的整数格式: " + s);
    }
    if (pos != s.size()) {
        throw InvalidInputException("整数包含非法字符: " + s);
    }
    if (val < std::numeric_limits<int>::min() || val > std::numeric_limits<int>::max()) {
        throw InvalidInputException("整数超出有效范围: " + s);
    }
    return static_cast<int>(val);
}

double ConsoleUI::parseDouble(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) {
        throw InvalidInputException("浮点数输入不能为空");
    }
    std::size_t pos = 0;
    double val = 0.0;
    try {
        val = std::stod(s, &pos);
    } catch (const std::exception&) {
        throw InvalidInputException("无效的数值格式: " + s);
    }
    if (pos != s.size() || !std::isfinite(val)) {
        throw InvalidInputException("数值包含非法字符或无效值: " + s);
    }
    return val;
}

std::string ConsoleUI::readLineOrThrow(const std::string& prompt) {
    if (!prompt.empty()) {
        std::cout << prompt << std::flush;
    }
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw InvalidInputException("输入流已结束 (EOF)");
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

std::string ConsoleUI::inputString(const std::string& prompt, bool allowEmpty) {
    while (true) {
        std::string line = readLineOrThrow(prompt);
        if (allowEmpty || !trim(line).empty()) {
            return line;
        }
        printWarning("输入不能为空，请重新输入。");
    }
}

int ConsoleUI::inputInt(const std::string& prompt) {
    while (true) {
        std::string line = readLineOrThrow(prompt);
        try {
            return parseInt(line);
        } catch (const InvalidInputException&) {
            printWarning("输入错误，请输入有效的整数。");
        }
    }
}

int ConsoleUI::inputInt(const std::string& prompt, int minVal, int maxVal) {
    if (minVal > maxVal) {
        throw InvalidInputException("无效的整数范围设置");
    }
    while (true) {
        int val = inputInt(prompt);
        if (val >= minVal && val <= maxVal) {
            return val;
        }
        printWarning("输入超出范围 [" + std::to_string(minVal) + ", " +
                     std::to_string(maxVal) + "]，请重新输入。");
    }
}

double ConsoleUI::inputDouble(const std::string& prompt) {
    while (true) {
        std::string line = readLineOrThrow(prompt);
        try {
            return parseDouble(line);
        } catch (const InvalidInputException&) {
            printWarning("输入错误，请输入有效的数字。");
        }
    }
}

double ConsoleUI::inputDouble(const std::string& prompt, double minVal, double maxVal) {
    if (minVal > maxVal) {
        throw InvalidInputException("无效的浮点数范围设置");
    }
    while (true) {
        double val = inputDouble(prompt);
        if (val >= minVal && val <= maxVal) {
            return val;
        }
        printWarning("输入超出范围 [" + std::to_string(minVal) + ", " +
                     std::to_string(maxVal) + "]，请重新输入。");
    }
}

char ConsoleUI::inputChar(const std::string& prompt, bool allowEmpty) {
    while (true) {
        std::string line = readLineOrThrow(prompt);
        std::string trimmed = trim(line);
        if (!trimmed.empty()) {
            return trimmed[0];
        }
        if (allowEmpty) {
            return '\0';
        }
        printWarning("输入不能为空，请输入一个字符。");
    }
}

} // namespace supermarket
