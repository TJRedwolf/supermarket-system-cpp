#include "Product.h"
#include "Exceptions.h"

#include <cctype>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace supermarket {

Product::Product(int id,
                 const std::string& name,
                 double costPrice,
                 double sellPrice,
                 int stock,
                 int sold) {
    setId(id);
    setName(name);
    setCostPrice(costPrice);
    setSellPrice(sellPrice);
    setStock(stock);
    setSold(sold);
}

void Product::setId(int id) {
    if (id < 0) {
        throw InvalidInputException("商品货号不能为负数。");
    }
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
    if (sold < 0) {
        throw InvalidInputException("商品已售数量不能为负数。");
    }
    sold_ = sold;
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
        throw InsufficientStockException(
            "商品 [" + name_ + "] 库存不足，当前库存: " + std::to_string(stock_) +
            "，请求数量: " + std::to_string(amount));
    }
    stock_ -= amount;
    sold_ += amount;
}

void Product::restoreStock(int amount) {
    if (amount <= 0) {
        throw InvalidInputException("恢复库存数量必须大于0。");
    }
    stock_ += amount;
    if (sold_ >= amount) {
        sold_ -= amount;
    } else {
        sold_ = 0;
    }
}

double Product::getStockCost() const noexcept {
    return costPrice_ * static_cast<double>(stock_);
}

double Product::getStockValue() const noexcept {
    return sellPrice_ * static_cast<double>(stock_);
}

double Product::getSalesRevenue() const noexcept {
    return sellPrice_ * static_cast<double>(sold_);
}

double Product::getProfit() const noexcept {
    return (sellPrice_ - costPrice_) * static_cast<double>(sold_);
}

bool Product::operator==(const Product& other) const noexcept {
    return id_ == other.id_;
}

bool Product::operator<(const Product& other) const noexcept {
    return id_ < other.id_;
}

std::ostream& operator<<(std::ostream& os, const Product& product) {
    // 保存并恢复流格式标志，避免 fixed/setprecision 污染后续输出
    std::ios_base::fmtflags oldFlags = os.flags();
    std::streamsize oldPrec = os.precision();
    os << "[#" << product.id_ << "] " << product.name_
       << " (" << product.getCategory() << ") 售价:"
       << std::fixed << std::setprecision(2) << product.sellPrice_
       << " 库存:" << product.stock_
       << " 已售:" << product.sold_;
    os.flags(oldFlags);
    os.precision(oldPrec);
    return os;
}

std::string Product::serializeBase() const {
    std::ostringstream oss;
    oss << name_ << ' '
        << id_ << ' '
        << std::fixed << std::setprecision(2) << costPrice_ << ' '
        << std::fixed << std::setprecision(2) << sellPrice_ << ' '
        << stock_ << ' '
        << sold_;
    return oss.str();
}

} // namespace supermarket
