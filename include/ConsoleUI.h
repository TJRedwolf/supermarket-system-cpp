#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief ANSI terminal color styles supported by ConsoleUI.
 */
enum class ConsoleColor {
    Default,
    Cyan,
    Green,
    Yellow,
    Red,
    Blue,
    Magenta,
    Dim,
    BoldCyan,
    Reverse
};

/**
 * @brief Cell alignment for Unicode box-drawing tables.
 */
enum class Align {
    Left,
    Right,
    Center
};

/**
 * @brief Column definition for ConsoleUI::printTable.
 */
struct TableColumn {
    std::string header;
    int width = 0;
    Align align = Align::Left;
};

/**
 * @brief Encapsulates terminal display, ANSI colors, Unicode box tables, and safe input utilities.
 *
 * All methods are stateless static utilities (zero global or static mutable state).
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

    // --- ANSI color helpers (respects NO_COLOR env var; zero mutable globals) ---
    static bool isColorEnabled();
    static std::string colorize(const std::string& text,
                                ConsoleColor color,
                                bool enabled = isColorEnabled());
    static std::string titleText(const std::string& text, bool enabled = isColorEnabled());
    static std::string successText(const std::string& text, bool enabled = isColorEnabled());
    static std::string warningText(const std::string& text, bool enabled = isColorEnabled());
    static std::string errorText(const std::string& text, bool enabled = isColorEnabled());
    static std::string highlightText(const std::string& text, bool enabled = isColorEnabled());

    static void printSuccess(const std::string& message);
    static void printWarning(const std::string& message);
    static void printError(const std::string& message);

    // --- UTF-8 display width & alignment helpers (ignores ANSI CSI sequences) ---
    static int displayWidth(const std::string& text);
    static std::string padRight(const std::string& text, int width, char fill = ' ');
    static std::string padLeft(const std::string& text, int width, char fill = ' ');
    static std::string padCenter(const std::string& text, int width, char fill = ' ');
    static std::string alignText(const std::string& text, int width, Align align, char fill = ' ');
    static void printText(const std::string& text, int width);
    static void printSeparator(int width = 40, char ch = '-');
    static void printHeader(const std::string& title, int width = 40);

    // --- Unicode box-drawing table & status banner ---
    static void printTable(const std::vector<TableColumn>& columns,
                           const std::vector<std::vector<std::string>>& rows,
                           bool useColor = isColorEnabled());
    static void printStatusBar(const std::string& systemName,
                               const std::string& roleName,
                               const std::string& username,
                               const std::string& extraInfo = "",
                               int minWidth = 64);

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
    static std::string ansiCode(ConsoleColor color);
    static std::string repeatUtf8(const std::string& glyph, int count);
};

} // namespace supermarket

#endif // CONSOLE_UI_H
