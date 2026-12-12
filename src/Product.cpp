#include "Product.h"
#include "Exceptions.h"

#include <cctype>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace supermarket {

Product::Product(int id, const std::string& name, double costPrice, double sellPrice, int stock, int sold) {
    setId(id);
    setName(name);
    setCostPrice(costPrice);
    setSellPrice(sellPrice);
    setStock(stock);
    setSold(sold);
}

void Product::setId(int id) {
    id_ = id;
}

void Product::setName(const std::string& name) {
    if (name.empty()) {
        throw InvalidInputException("商品品名不能为空。");
    }
    for (unsigned char ch : name) {
        if (std::isspace(ch)) {
            throw InvalidInputException("商品品名不能包含空白字符。");
        }
    }
    name_ = name;
}

void Product::setCostPrice(double costPrice) {
    if (costPrice < 0.0) {
        throw InvalidInputException("商品进价不能为负数。");
    }
    costPrice_ = costPrice;
}

void Product::setSellPrice(double sellPrice) {
    if (sellPrice < 0.0) {
        throw InvalidInputException("商品售价不能为负数。");
    }
    sellPrice_ = sellPrice;
}

void Product::setStock(int stock) {
    if (stock < 0) {
        throw InvalidInputException("商品库存不能为负数。");
    }
    stock_ = stock;
}

void Product::setSold(int sold) {
    sold_ = (sold < 0) ? 0 : sold;
}

void Product::restock(int amount) {
    if (amount <= 0) {
        throw InvalidInputException("补货数量必须大于0。");
    }
    stock_ += amount;
}

void Product::deductStock(int amount) {
    if (amount <= 0) {
        throw InvalidInputException("购买数量必须大于0。");
    }
    if (amount > stock_) {
        throw InsufficientStockException("商品库存不足: " + name_);
    }
    stock_ -= amount;
    sold_ += amount;
}

std::string Product::serializeBase() const {
    std::ostringstream oss;
    oss << name_ << ' ' << id_ << ' ' << std::fixed << std::setprecision(2)
        << costPrice_ << ' ' << sellPrice_ << ' ' << stock_ << ' ' << sold_ << ' ' << getTypeCode();
    return oss.str();
}

std::ostream& operator<<(std::ostream& os, const Product& product) {
    os << "[" << product.getId() << "] " << product.getName()
       << " (" << product.getCategory() << ") 售价:" << product.getSellPrice()
       << " 库存:" << product.getStock();
    return os;
}

} // namespace supermarket
