#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

namespace supermarket {

/**
 * @brief 超市管理系统自定义异常基类，继承自 std::runtime_error。
 */
class SupermarketException : public std::runtime_error {
public:
    explicit SupermarketException(const std::string& message)
        : std::runtime_error(message) {}

    ~SupermarketException() noexcept override = default;
};

/**
 * @brief 文件读写异常：打开、读取或保存数据文件失败时抛出。
 */
class FileIOException : public SupermarketException {
public:
    explicit FileIOException(const std::string& message)
        : SupermarketException(message) {}

    ~FileIOException() noexcept override = default;
};

/**
 * @brief 非法输入异常：用户输入格式错误、越界、参数无效或输入流结束时抛出。
 */
class InvalidInputException : public SupermarketException {
public:
    explicit InvalidInputException(const std::string& message)
        : SupermarketException(message) {}

    ~InvalidInputException() noexcept override = default;
};

/**
 * @brief 库存不足异常：购买或扣减数量超过当前商品库存时抛出。
 */
class InsufficientStockException : public SupermarketException {
public:
    explicit InsufficientStockException(const std::string& message)
        : SupermarketException(message) {}

    ~InsufficientStockException() noexcept override = default;
};

} // namespace supermarket

#endif // EXCEPTIONS_H
