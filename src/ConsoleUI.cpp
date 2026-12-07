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
        if (GetConsoleMode(hOut, &mode)) {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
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

std::string ConsoleUI::formatMoney(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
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
        // 跳过 ANSI CSI 转义序列（\033[...m），确保带颜色单元格的显示宽度计算准确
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
            // ASCII 字符：可打印字符占 1 列，控制字符占 0 列
            if (c >= 0x20 && c != 0x7F) {
                width += 1;
            }
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < len) {
            // 2 字节 UTF-8 序列（拉丁、希腊、西里尔字母等），按 1 列计
            width += 1;
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < len) {
            // 3 字节 UTF-8 序列：制表符 U+2500..U+257F (E2 94/95 xx) 占 1 列，其余汉字/全角字符占 2 列
            if (c == 0xE2 &&
                (static_cast<unsigned char>(text[i + 1]) == 0x94 ||
                 static_cast<unsigned char>(text[i + 1]) == 0x95)) {
                width += 1;
            } else {
                width += 2;
            }
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < len) {
            // 4 字节 UTF-8 序列（辅助平面字符、Emoji 等），按 2 列计
            width += 2;
            i += 4;
        } else {
            // 非法或截断的 UTF-8 字节：安全前移 1 字节避免越界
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

    // 计算每列最终宽度：取列定义最小宽度、表头宽度与所有单元格宽度的最大值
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

    // 渲染表头行
    std::cout << colorize("│", ConsoleColor::Dim, useColor);
    for (std::size_t c = 0; c < colCount; ++c) {
        std::string cell = alignText(columns[c].header, widths[c], columns[c].align);
        std::cout << ' ' << titleText(cell, useColor) << ' '
                  << colorize("│", ConsoleColor::Dim, useColor);
    }
    std::cout << '\n';

    std::cout << colorize(midBorder, ConsoleColor::Dim, useColor) << '\n';

    // 渲染数据行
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
        std::ostringstream oss;
        oss << "输入超出范围 [" << minVal << ", " << maxVal << "]，请重新输入。";
        printWarning(oss.str());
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
        std::ostringstream oss;
        oss << "输入超出范围 [" << minVal << ", " << maxVal << "]，请重新输入。";
        printWarning(oss.str());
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
