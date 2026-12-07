#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief ConsoleUI 支持的 ANSI 终端颜色与样式枚举。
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
 * @brief Unicode 盒线表格单元格对齐方式。
 */
enum class Align {
    Left,
    Right,
    Center
};

/**
 * @brief ConsoleUI::printTable 的列定义（表头、最小宽度、对齐方式）。
 */
struct TableColumn {
    std::string header;
    int width = 0;
    Align align = Align::Left;
};

/**
 * @brief 终端界面工具类：封装清屏/暂停、ANSI 彩色输出、Unicode 盒线表格与安全输入。
 *
 * 全部方法均为无状态静态工具函数（零全局或静态可变状态）。
 */
class ConsoleUI {
public:
    ConsoleUI() = delete;

    // --- 终端控制与延时工具 ---
    static void initConsole();
    static void clear();
    static void pause(const std::string& prompt = "按回车键继续...");
    static void sleepMs(unsigned int ms);
    static void loading(const std::string& label = "--- 加载中",
                        int dots = 6,
                        unsigned int intervalMs = 75);
    static std::string formatMoney(double value);

    // --- ANSI 彩色输出辅助（遵循 NO_COLOR / TERM=dumb，无全局可变状态） ---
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

    // --- UTF-8 显示宽度计算与对齐辅助（自动跳过 ANSI CSI 转义序列） ---
    static int displayWidth(const std::string& text);
    static std::string padRight(const std::string& text, int width, char fill = ' ');
    static std::string padLeft(const std::string& text, int width, char fill = ' ');
    static std::string padCenter(const std::string& text, int width, char fill = ' ');
    static std::string alignText(const std::string& text, int width, Align align, char fill = ' ');
    static void printText(const std::string& text, int width);
    static void printSeparator(int width = 40, char ch = '-');
    static void printHeader(const std::string& title, int width = 40);

    // --- Unicode 盒线表格与顶部状态栏横幅 ---
    static void printTable(const std::vector<TableColumn>& columns,
                           const std::vector<std::vector<std::string>>& rows,
                           bool useColor = isColorEnabled());
    static void printStatusBar(const std::string& systemName,
                               const std::string& roleName,
                               const std::string& username,
                               const std::string& extraInfo = "",
                               int minWidth = 64);

    // --- 字符串空白裁剪与严格数值解析（失败抛出 InvalidInputException） ---
    static std::string trim(const std::string& text);
    static int parseInt(const std::string& raw);
    static double parseDouble(const std::string& raw);

    // --- 安全 std::cin 输入辅助（非法输入自动提示重试，遇到 EOF 抛出 InvalidInputException） ---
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
