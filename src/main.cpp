#include "ConsoleUI.h"
#include "Exceptions.h"
#include "SupermarketApp.h"

#include <exception>
#include <iostream>

// 程序入口：初始化终端编码并构造 SupermarketApp 执行顶层异常兜底
int main() {
    supermarket::ConsoleUI::initConsole();
    try {
        supermarket::SupermarketApp app;
        app.run();
        return 0;
    } catch (const supermarket::SupermarketException& e) {
        std::cerr << "系统错误：" << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "未预期的异常：" << e.what() << "\n";
        return 1;
    }
}
