#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <string>

namespace supermarket {

/**
 * @brief Encapsulates terminal display, UTF-8 alignment, and safe input utilities.
 *
 * All methods are stateless static utilities (no global mutable state).
 */
class ConsoleUI {
public:
    ConsoleUI() = delete;

    // --- Terminal & timing utilities ---
    static void clear();
    static void pause(const std::string& prompt = "按回车键继续...");
    static void sleepMs(unsigned int ms);
    static void loading(const std::string& label = "--- 加载中",
                        int dots = 6,
                        unsigned int intervalMs = 75);

    // --- UTF-8 display width & alignment helpers ---
    static int displayWidth(const std::string& text);
    static std::string padRight(const std::string& text, int width, char fill = ' ');
    static std::string padLeft(const std::string& text, int width, char fill = ' ');
    static void printText(const std::string& text, int width);
    static void printSeparator(int width = 40, char ch = '-');
    static void printHeader(const std::string& title, int width = 40);

    // --- String trimming & strict parsing (throws InvalidInputException) ---
    static std::string trim(const std::string& text);
    static int parseInt(const std::string& raw);
    static double parseDouble(const std::string& raw);

    // --- Safe std::cin input helpers ---
    // Note: If stdin reaches EOF before a value is read, throws InvalidInputException.
    static std::string inputString(const std::string& prompt, bool allowEmpty = false);
    static int inputInt(const std::string& prompt);
    static int inputInt(const std::string& prompt, int minVal, int maxVal);
    static double inputDouble(const std::string& prompt);
    static double inputDouble(const std::string& prompt, double minVal, double maxVal);
    static char inputChar(const std::string& prompt, bool allowEmpty = false);

private:
    static std::string readLineOrThrow(const std::string& prompt);
};

} // namespace supermarket

#endif // CONSOLE_UI_H
