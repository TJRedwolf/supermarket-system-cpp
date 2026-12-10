#include "ConsoleUI.h"
#include "Exceptions.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#endif

namespace supermarket {

void ConsoleUI::initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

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

void ConsoleUI::loading(const std::string& label, int dots, unsigned int intervalMs) {
    std::cout << label << std::flush;
    for (int i = 0; i < dots; ++i) {
        std::cout << '.' << std::flush;
        if (intervalMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
    }
    std::cout << '\n';
}

std::string ConsoleUI::formatMoney(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
}

bool ConsoleUI::isColorEnabled() {
    const char* noColor = std::getenv("NO_COLOR");
    if (noColor != nullptr && noColor[0] != '\0') return false;
    const char* term = std::getenv("TERM");
    return !(term != nullptr && std::string(term) == "dumb");
}

std::string ConsoleUI::ansiCode(ConsoleColor color) {
    switch (color) {
        case ConsoleColor::Cyan:     return "\033[36m";
        case ConsoleColor::Green:    return "\033[32m";
        case ConsoleColor::Yellow:   return "\033[33m";
        case ConsoleColor::Red:      return "\033[31m";
        case ConsoleColor::Dim:      return "\033[2m";
        case ConsoleColor::BoldCyan: return "\033[1;36m";
        case ConsoleColor::Reverse:  return "\033[7m";
        default:                     return "";
    }
}

std::string ConsoleUI::colorize(const std::string& text, ConsoleColor color, bool enabled) {
    if (!enabled || color == ConsoleColor::Default) return text;
    std::string code = ansiCode(color);
    return code.empty() ? text : code + text + "\033[0m";
}

std::string ConsoleUI::titleText(const std::string& text, bool enabled) { return colorize(text, ConsoleColor::BoldCyan, enabled); }
std::string ConsoleUI::successText(const std::string& text, bool enabled) { return colorize(text, ConsoleColor::Green, enabled); }
std::string ConsoleUI::warningText(const std::string& text, bool enabled) { return colorize(text, ConsoleColor::Yellow, enabled); }
std::string ConsoleUI::errorText(const std::string& text, bool enabled) { return colorize(text, ConsoleColor::Red, enabled); }
std::string ConsoleUI::highlightText(const std::string& text, bool enabled) { return colorize(text, ConsoleColor::Reverse, enabled); }
void ConsoleUI::printSuccess(const std::string& message) { std::cout << successText(message) << '\n'; }
void ConsoleUI::printWarning(const std::string& message) { std::cout << warningText(message) << '\n'; }
void ConsoleUI::printError(const std::string& message) { std::cout << errorText(message) << '\n'; }

int ConsoleUI::displayWidth(const std::string& text) {
    int width = 0;
    const std::size_t len = text.size();
    for (std::size_t i = 0; i < len;) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        // 跳过 ANSI CSI 转义序列（\033[...m）
        if (c == 0x1B && i + 1 < len && text[i + 1] == '[') {
            i += 2;
            while (i < len) {
                unsigned char seq = static_cast<unsigned char>(text[i++]);
                if (seq >= 0x40 && seq <= 0x7E) break;
            }
            continue;
        }
        if (c < 0x80) {
            if (c >= 0x20 && c != 0x7F) width += 1;
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < len) {
            width += 1;
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < len) {
            // 制表符 U+2500..U+257F 占 1 列，其余汉字/全角字符占 2 列
            unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
            width += (c == 0xE2 && (b1 == 0x94 || b1 == 0x95)) ? 1 : 2;
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < len) {
            width += 2;
            i += 4;
        } else {
            width += 1;
            i += 1;
        }
    }
    return width;
}

std::string ConsoleUI::alignText(const std::string& text, int width, Align align, char fill) {
    int gap = width - displayWidth(text);
    if (gap <= 0) return text;
    if (align == Align::Right) return std::string(static_cast<std::size_t>(gap), fill) + text;
    if (align == Align::Center) {
        int left = gap / 2;
        return std::string(static_cast<std::size_t>(left), fill) + text +
               std::string(static_cast<std::size_t>(gap - left), fill);
    }
    return text + std::string(static_cast<std::size_t>(gap), fill);
}

void ConsoleUI::printSeparator(int width, char ch) {
    std::cout << (width > 0 ? std::string(static_cast<std::size_t>(width), ch) : "") << '\n';
}

void ConsoleUI::printHeader(const std::string& title, int width) {
    std::cout << '\n' << titleText("===== " + title + " =====") << '\n';
    printSeparator(width, '-');
}

std::string ConsoleUI::repeatUtf8(const std::string& glyph, int count) {
    std::string out;
    for (int i = 0; i < count; ++i) out += glyph;
    return out;
}

void ConsoleUI::printTable(const std::vector<TableColumn>& columns,
                           const std::vector<std::vector<std::string>>& rows,
                           bool useColor) {
    if (columns.empty()) return;
    const std::size_t cols = columns.size();
    std::vector<int> widths(cols, 0);
    for (std::size_t c = 0; c < cols; ++c) widths[c] = std::max(columns[c].width, displayWidth(columns[c].header));
    for (const auto& row : rows) {
        for (std::size_t c = 0; c < std::min(cols, row.size()); ++c)
            widths[c] = std::max(widths[c], displayWidth(row[c]));
    }

    auto makeBorder = [&](const std::string& l, const std::string& m, const std::string& r) {
        std::string line = l;
        for (std::size_t c = 0; c < cols; ++c)
            line += repeatUtf8("─", widths[c] + 2) + (c + 1 < cols ? m : r);
        return colorize(line, ConsoleColor::Dim, useColor);
    };
    const std::string sep = colorize("│", ConsoleColor::Dim, useColor);

    std::cout << makeBorder("┌", "┬", "┐") << '\n' << sep;
    for (std::size_t c = 0; c < cols; ++c)
        std::cout << ' ' << titleText(alignText(columns[c].header, widths[c], columns[c].align), useColor) << ' ' << sep;
    std::cout << '\n' << makeBorder("├", "┼", "┤") << '\n';
    for (const auto& row : rows) {
        std::cout << sep;
        for (std::size_t c = 0; c < cols; ++c) {
            std::string raw = (c < row.size()) ? row[c] : "";
            std::cout << ' ' << alignText(raw, widths[c], columns[c].align) << ' ' << sep;
        }
        std::cout << '\n';
    }
    std::cout << makeBorder("└", "┴", "┘") << '\n';
}

void ConsoleUI::printStatusBar(const std::string& systemName, const std::string& roleName,
                               const std::string& username, const std::string& extraInfo, int minWidth) {
    const bool useColor = isColorEnabled();
    std::string content = titleText(systemName, useColor) +
                          " | 角色: " + highlightText(" " + roleName + " ", useColor) +
                          " | 用户: " + successText(username.empty() ? "未登录" : username, useColor);
    if (!extraInfo.empty()) content += " | " + warningText(extraInfo, useColor);

    int innerWidth = std::max(minWidth - 2, displayWidth(content) + 2);
    std::string borderLine = repeatUtf8("─", innerWidth);
    std::cout << colorize("┌" + borderLine + "┐", ConsoleColor::Cyan, useColor) << '\n'
              << colorize("│", ConsoleColor::Cyan, useColor) << ' '
              << alignText(content, innerWidth - 2, Align::Left) << ' '
              << colorize("│", ConsoleColor::Cyan, useColor) << '\n'
              << colorize("└" + borderLine + "┘", ConsoleColor::Cyan, useColor) << '\n';
}

std::string ConsoleUI::trim(const std::string& text) {
    const char* ws = " \t\r\n";
    std::size_t start = text.find_first_not_of(ws);
    return start == std::string::npos ? "" : text.substr(start, text.find_last_not_of(ws) - start + 1);
}

int ConsoleUI::parseInt(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) throw InvalidInputException("整数输入不能为空");
    std::size_t pos = 0;
    long long val = 0;
    try {
        val = std::stoll(s, &pos, 10);
    } catch (const std::exception&) {
        throw InvalidInputException("无效的整数格式: " + s);
    }
    if (pos != s.size() || val < std::numeric_limits<int>::min() || val > std::numeric_limits<int>::max()) {
        throw InvalidInputException("整数非法或超出范围: " + s);
    }
    return static_cast<int>(val);
}

double ConsoleUI::parseDouble(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) throw InvalidInputException("浮点数输入不能为空");
    std::size_t pos = 0;
    double val = 0.0;
    try {
        val = std::stod(s, &pos);
    } catch (const std::exception&) {
        throw InvalidInputException("无效的数值格式: " + s);
    }
    if (pos != s.size() || !std::isfinite(val)) throw InvalidInputException("数值非法: " + s);
    return val;
}

std::string ConsoleUI::readLineOrThrow(const std::string& prompt) {
    if (!prompt.empty()) std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InvalidInputException("输入流已结束 (EOF)");
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

std::string ConsoleUI::inputString(const std::string& prompt, bool allowEmpty) {
    while (true) {
        std::string line = readLineOrThrow(prompt);
        if (allowEmpty || !trim(line).empty()) return line;
        printWarning("输入不能为空，请重新输入。");
    }
}

int ConsoleUI::inputInt(const std::string& prompt) {
    while (true) {
        try {
            return parseInt(readLineOrThrow(prompt));
        } catch (const InvalidInputException&) {
            printWarning("输入错误，请输入有效的整数。");
        }
    }
}

int ConsoleUI::inputInt(const std::string& prompt, int minVal, int maxVal) {
    if (minVal > maxVal) throw InvalidInputException("无效的整数范围设置");
    while (true) {
        int val = inputInt(prompt);
        if (val >= minVal && val <= maxVal) return val;
        std::ostringstream oss;
        oss << "输入超出范围 [" << minVal << ", " << maxVal << "]，请重新输入。";
        printWarning(oss.str());
    }
}

double ConsoleUI::inputDouble(const std::string& prompt) {
    while (true) {
        try {
            return parseDouble(readLineOrThrow(prompt));
        } catch (const InvalidInputException&) {
            printWarning("输入错误，请输入有效的数字。");
        }
    }
}

double ConsoleUI::inputDouble(const std::string& prompt, double minVal, double maxVal) {
    if (minVal > maxVal) throw InvalidInputException("无效的浮点数范围设置");
    while (true) {
        double val = inputDouble(prompt);
        if (val >= minVal && val <= maxVal) return val;
        std::ostringstream oss;
        oss << "输入超出范围 [" << minVal << ", " << maxVal << "]，请重新输入。";
        printWarning(oss.str());
    }
}

char ConsoleUI::inputChar(const std::string& prompt, bool allowEmpty) {
    while (true) {
        std::string trimmed = trim(readLineOrThrow(prompt));
        if (!trimmed.empty()) return trimmed[0];
        if (allowEmpty) return '\0';
        printWarning("输入不能为空，请输入一个字符。");
    }
}

} // namespace supermarket
