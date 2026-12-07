#include "ConsoleUI.h"
#include "Exceptions.h"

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

int ConsoleUI::displayWidth(const std::string& text) {
    int width = 0;
    std::size_t i = 0;
    const std::size_t len = text.size();

    while (i < len) {
        unsigned char c = static_cast<unsigned char>(text[i]);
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
            // 3-byte UTF-8 sequence (CJK Unified Ideographs, fullwidth punctuation)
            width += 2;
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
    std::cout << "\n===== " << title << " =====\n";
    printSeparator(width, '-');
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
        std::cout << "输入不能为空，请重新输入。\n";
    }
}

int ConsoleUI::inputInt(const std::string& prompt) {
    while (true) {
        std::string line = readLineOrThrow(prompt);
        try {
            return parseInt(line);
        } catch (const InvalidInputException&) {
            std::cout << "输入错误，请输入有效的整数。\n";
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
        std::cout << "输入超出范围 [" << minVal << ", " << maxVal << "]，请重新输入。\n";
    }
}

double ConsoleUI::inputDouble(const std::string& prompt) {
    while (true) {
        std::string line = readLineOrThrow(prompt);
        try {
            return parseDouble(line);
        } catch (const InvalidInputException&) {
            std::cout << "输入错误，请输入有效的数字。\n";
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
        std::cout << "输入超出范围 [" << minVal << ", " << maxVal << "]，请重新输入。\n";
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
        std::cout << "输入不能为空，请输入一个字符。\n";
    }
}

} // namespace supermarket
