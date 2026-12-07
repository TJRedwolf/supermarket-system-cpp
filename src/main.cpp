#include "Exceptions.h"
#include "SupermarketApp.h"

#include <exception>
#include <iostream>

// 程序入口：构造 SupermarketApp 并执行顶层异常兜底，确保异常安全退出
int main() {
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
