#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>

namespace supermarket {

/// 超市管理系统异常基类
class SupermarketException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/// 文件读写异常
class FileIOException : public SupermarketException {
public:
    using SupermarketException::SupermarketException;
};

/// 非法输入或业务规则校验异常
class InvalidInputException : public SupermarketException {
public:
    using SupermarketException::SupermarketException;
};

/// 商品库存不足异常
class InsufficientStockException : public SupermarketException {
public:
    using SupermarketException::SupermarketException;
};

} // namespace supermarket

#endif // EXCEPTIONS_H
