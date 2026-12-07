#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

namespace supermarket {

/**
 * @brief Base exception class for all supermarket system errors.
 */
class SupermarketException : public std::runtime_error {
public:
    explicit SupermarketException(const std::string& message)
        : std::runtime_error(message) {}

    ~SupermarketException() noexcept override = default;
};

/**
 * @brief Thrown when reading from or writing to a data file fails.
 */
class FileIOException : public SupermarketException {
public:
    explicit FileIOException(const std::string& message)
        : SupermarketException(message) {}

    ~FileIOException() noexcept override = default;
};

/**
 * @brief Thrown when user input or parsed data is invalid or out of range.
 */
class InvalidInputException : public SupermarketException {
public:
    explicit InvalidInputException(const std::string& message)
        : SupermarketException(message) {}

    ~InvalidInputException() noexcept override = default;
};

/**
 * @brief Thrown when requested purchase quantity exceeds available stock.
 */
class InsufficientStockException : public SupermarketException {
public:
    explicit InsufficientStockException(const std::string& message)
        : SupermarketException(message) {}

    ~InsufficientStockException() noexcept override = default;
};

} // namespace supermarket

#endif // EXCEPTIONS_H
