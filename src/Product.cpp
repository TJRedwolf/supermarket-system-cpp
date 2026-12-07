#include "Product.h"
#include "Exceptions.h"

#include <iomanip>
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

std::string Product::serialize() const {
    std::ostringstream oss;
    oss << name_ << ' '
        << id_ << ' '
        << std::fixed << std::setprecision(2) << costPrice_ << ' '
        << std::fixed << std::setprecision(2) << sellPrice_ << ' '
        << stock_ << ' '
        << sold_;
    return oss.str();
}

Product Product::deserialize(const std::string& line) {
    std::istringstream iss(line);
    std::string name;
    int id = 0;
    double costPrice = 0.0;
    double sellPrice = 0.0;
    int stock = 0;
    int sold = 0;

    if (!(iss >> name >> id >> costPrice >> sellPrice >> stock >> sold)) {
        throw InvalidInputException("库存数据行格式无效: " + line);
    }

    return Product(id, name, costPrice, sellPrice, stock, sold);
}

} // namespace supermarket
