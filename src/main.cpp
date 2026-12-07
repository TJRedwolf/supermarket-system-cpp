#include "Exceptions.h"
#include "SupermarketApp.h"

#include <exception>
#include <iostream>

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
