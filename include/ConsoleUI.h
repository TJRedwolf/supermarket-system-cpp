#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief ANSI 终端颜色与样式枚举。
 */
enum class ConsoleColor {
    Default,
    Cyan,
    Green,
    Yellow,
    Red,
    Dim,
    BoldCyan,
    Reverse
};

/**
 * @brief Unicode 盒线表格单元格对齐方式。
 */
enum class Align { Left, Right, Center };

/**
 * @brief ConsoleUI::printTable 的列定义（表头、最小宽度、对齐方式）。
 */
struct TableColumn {
    std::string header;
    int width = 0;
    Align align = Align::Left;
};

/**
 * @brief 终端界面工具类：封装跨平台编码初始化、ANSI 彩色输出、Unicode 表格与安全输入（全静态无状态）。
 */
class ConsoleUI {
public:
    ConsoleUI() = delete;

    // --- 终端控制与格式化 ---
    static void initConsole();
    static void clear();
    static void pause(const std::string& prompt = "按回车键继续...");
    static void loading(const std::string& label = "--- 加载中",
                        int dots = 6,
                        unsigned int intervalMs = 75);
    static std::string formatMoney(double value);

    // --- ANSI 彩色输出（遵循 NO_COLOR / TERM=dumb） ---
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

    // --- UTF-8 宽度计算、表格与状态栏 ---
    static int displayWidth(const std::string& text);
    static std::string alignText(const std::string& text, int width, Align align, char fill = ' ');
    static void printSeparator(int width = 40, char ch = '-');
    static void printHeader(const std::string& title, int width = 40);
    static void printTable(const std::vector<TableColumn>& columns,
                           const std::vector<std::vector<std::string>>& rows,
                           bool useColor = isColorEnabled());
    static void printStatusBar(const std::string& systemName,
                               const std::string& roleName,
                               const std::string& username,
                               const std::string& extraInfo = "",
                               int minWidth = 64);

    // --- 字符串裁剪、解析与安全输入 ---
    static std::string trim(const std::string& text);
    static int parseInt(const std::string& raw);
    static double parseDouble(const std::string& raw);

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
