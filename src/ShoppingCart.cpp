#include "ShoppingCart.h"
#include "ConsoleUI.h"
#include "Exceptions.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <vector>

namespace supermarket {

ShoppingCart::ShoppingCart(std::string filePath)
    : filePath_(std::move(filePath)) {}

void ShoppingCart::setOwner(const std::string& username) {
    ownerUsername_ = username;
}

void ShoppingCart::load(const std::string& username) {
    ownerUsername_ = username;
    items_.clear();
    if (ownerUsername_.empty()) {
        return;
    }

    std::ifstream ifs(filePath_);
    if (!ifs.is_open()) {
        return;
    }

    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(ifs, line)) {
        ++lineNumber;
        if (ConsoleUI::trim(line).empty()) {
            continue;
        }
        std::istringstream iss(line);
        std::string fileUser;
        int productId = 0;
        std::string productName;
        double price = 0.0;
        int quantity = 0;
        if (!(iss >> fileUser >> productId >> productName >> price >> quantity)) {
            ConsoleUI::printWarning("购物车文件第 " + std::to_string(lineNumber) +
                                    " 行格式异常，已跳过。");
            continue;
        }
        if (fileUser != ownerUsername_ || quantity <= 0) {
            continue;
        }
        auto it = findByProductId(productId);
        if (it != items_.end()) {
            it->addQuantity(quantity);
        } else {
            items_.emplace_back(productId, productName, price, quantity);
        }
    }
}

void ShoppingCart::save() const {
    if (ownerUsername_.empty()) {
        return;
    }

    // 先读取其他用户的购物车记录，再重写文件以保留多用户数据
    struct RawCartRecord {
        std::string user;
        int id;
        std::string name;
        double price;
        int quantity;
    };

    std::vector<RawCartRecord> otherRecords;
    std::ifstream ifs(filePath_);
    if (ifs.is_open()) {
        std::string line;
        std::size_t lineNumber = 0;
        while (std::getline(ifs, line)) {
            ++lineNumber;
            if (ConsoleUI::trim(line).empty()) {
                continue;
            }
            std::istringstream iss(line);
            RawCartRecord rec{};
            if (!(iss >> rec.user >> rec.id >> rec.name >> rec.price >> rec.quantity)) {
                ConsoleUI::printWarning("购物车文件第 " + std::to_string(lineNumber) +
                                        " 行格式异常，已跳过。");
                continue;
            }
            if (rec.user != ownerUsername_) {
                otherRecords.push_back(std::move(rec));
            }
        }
        ifs.close();
    }

    std::ofstream ofs(filePath_, std::ios::trunc);
    if (!ofs.is_open()) {
        throw FileIOException("无法打开购物车文件进行写入: " + filePath_);
    }

    ofs << std::fixed << std::setprecision(2);
    for (const auto& rec : otherRecords) {
        ofs << rec.user << ' ' << rec.id << ' ' << rec.name << ' '
            << rec.price << ' ' << rec.quantity << '\n';
    }
    for (const auto& item : items_) {
        ofs << ownerUsername_ << ' ' << item.getProductId() << ' '
            << item.getProductName() << ' ' << item.getUnitPrice() << ' '
            << item.getQuantity() << '\n';
    }

    if (!ofs.good()) {
        throw FileIOException("写入购物车文件失败: " + filePath_);
    }
}

void ShoppingCart::addItem(int productId,
                           const std::string& productName,
                           double unitPrice,
                           int quantity,
                           int availableStock) {
    if (productName.empty()) {
        throw InvalidInputException("商品名称不能为空！");
    }
    if (unitPrice < 0.0) {
        throw InvalidInputException("商品单价不能为负数！");
    }
    if (quantity <= 0) {
        throw InvalidInputException("购买数量必须大于 0！");
    }

    const int currentQty = getItemQuantity(productId);
    if (availableStock >= 0 && (currentQty + quantity) > availableStock) {
        std::ostringstream oss;
        oss << "库存不足！当前最多可购买 "
            << (availableStock > currentQty ? availableStock - currentQty : 0)
            << " 件。";
        throw InsufficientStockException(oss.str());
    }

    *this += CartItem(productId, productName, unitPrice, quantity);
}

ShoppingCart& ShoppingCart::operator+=(const CartItem& item) {
    if (item.getProductName().empty()) {
        throw InvalidInputException("商品名称不能为空！");
    }
    if (item.getUnitPrice() < 0.0) {
        throw InvalidInputException("商品单价不能为负数！");
    }
    if (item.getQuantity() <= 0) {
        throw InvalidInputException("购买数量必须大于 0！");
    }

    auto it = std::find(items_.begin(), items_.end(), item);
    if (it != items_.end()) {
        it->setProductName(item.getProductName());
        it->setUnitPrice(item.getUnitPrice());
        it->addQuantity(item.getQuantity());
    } else {
        items_.push_back(item);
    }
    return *this;
}

ShoppingCart& ShoppingCart::operator-=(const CartItem& item) {
    auto it = std::find(items_.begin(), items_.end(), item);
    if (it == items_.end()) {
        return *this;
    }
    if (item.getQuantity() <= 0 || item.getQuantity() >= it->getQuantity()) {
        items_.erase(it);
    } else {
        it->setQuantity(it->getQuantity() - item.getQuantity());
    }
    return *this;
}

ShoppingCart& ShoppingCart::operator-=(int productId) {
    auto it = findByProductId(productId);
    if (it != items_.end()) {
        items_.erase(it);
    }
    return *this;
}

bool ShoppingCart::removeItemByProductId(int productId) {
    const std::size_t before = items_.size();
    *this -= productId;
    return items_.size() < before;
}

void ShoppingCart::removeItemByIndex(std::size_t oneBasedIndex) {
    auto it = findByIndex(oneBasedIndex);
    items_.erase(it);
}

void ShoppingCart::updateQuantityByIndex(std::size_t oneBasedIndex,
                                         int newQuantity,
                                         int availableStock) {
    if (newQuantity <= 0) {
        throw InvalidInputException("购买数量必须大于 0！");
    }
    if (availableStock >= 0 && newQuantity > availableStock) {
        throw InsufficientStockException("购买数量超过当前库存！");
    }
    auto it = findByIndex(oneBasedIndex);
    it->setQuantity(newQuantity);
}

bool ShoppingCart::updateQuantityByProductId(int productId,
                                             int newQuantity,
                                             int availableStock) {
    if (newQuantity <= 0) {
        throw InvalidInputException("购买数量必须大于 0！");
    }
    if (availableStock >= 0 && newQuantity > availableStock) {
        throw InsufficientStockException("购买数量超过当前库存！");
    }
    auto it = findByProductId(productId);
    if (it == items_.end()) {
        return false;
    }
    it->setQuantity(newQuantity);
    return true;
}

bool ShoppingCart::syncItemInfo(int productId,
                                const std::string& productName,
                                double unitPrice) {
    auto it = findByProductId(productId);
    if (it == items_.end()) {
        return false;
    }
    bool changed = false;
    if (!productName.empty() && it->getProductName() != productName) {
        it->setProductName(productName);
        changed = true;
    }
    if (unitPrice >= 0.0 && std::abs(it->getUnitPrice() - unitPrice) > 1e-9) {
        it->setUnitPrice(unitPrice);
        changed = true;
    }
    return changed;
}

void ShoppingCart::clear() {
    items_.clear();
}

int ShoppingCart::getItemQuantity(int productId) const {
    auto it = findByProductId(productId);
    return it == items_.end() ? 0 : it->getQuantity();
}

int ShoppingCart::getTotalQuantity() const {
    return std::accumulate(items_.begin(), items_.end(), 0,
        [](int acc, const CartItem& item) { return acc + item.getQuantity(); });
}

double ShoppingCart::getTotalAmount() const {
    return std::accumulate(items_.begin(), items_.end(), 0.0,
        [](double acc, const CartItem& item) { return acc + item.getSubtotal(); });
}

const CartItem& ShoppingCart::getItemAt(std::size_t oneBasedIndex) const {
    return *findByIndex(oneBasedIndex);
}

void ShoppingCart::display(const std::string& title) const {
    if (items_.empty()) {
        ConsoleUI::printWarning("购物车为空！");
        return;
    }

    auto formatMoney = [](double value) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << value;
        return oss.str();
    };

    std::cout << '\n' << ConsoleUI::titleText("========== " + title + " ==========") << '\n';
    const std::vector<TableColumn> columns = {
        {"序号", 6, Align::Right},
        {"货号", 6, Align::Right},
        {"品名", 14, Align::Left},
        {"单价", 10, Align::Right},
        {"数量", 8, Align::Right},
        {"小计", 10, Align::Right}
    };

    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    std::size_t index = 1;
    for (const auto& item : items_) {
        rows.push_back({
            std::to_string(index),
            std::to_string(item.getProductId()),
            item.getProductName(),
            formatMoney(item.getUnitPrice()),
            std::to_string(item.getQuantity()),
            ConsoleUI::successText(formatMoney(item.getSubtotal()))
        });
        ++index;
    }
    ConsoleUI::printTable(columns, rows);
}

std::list<CartItem>::iterator ShoppingCart::findByProductId(int productId) {
    for (auto it = items_.begin(); it != items_.end(); ++it) {
        if (it->getProductId() == productId) {
            return it;
        }
    }
    return items_.end();
}

std::list<CartItem>::const_iterator ShoppingCart::findByProductId(int productId) const {
    for (auto it = items_.begin(); it != items_.end(); ++it) {
        if (it->getProductId() == productId) {
            return it;
        }
    }
    return items_.end();
}

std::list<CartItem>::iterator ShoppingCart::findByIndex(std::size_t oneBasedIndex) {
    if (oneBasedIndex == 0 || oneBasedIndex > items_.size()) {
        throw InvalidInputException("商品序号无效！");
    }
    auto it = items_.begin();
    std::advance(it, static_cast<std::ptrdiff_t>(oneBasedIndex - 1));
    return it;
}

std::list<CartItem>::const_iterator ShoppingCart::findByIndex(std::size_t oneBasedIndex) const {
    if (oneBasedIndex == 0 || oneBasedIndex > items_.size()) {
        throw InvalidInputException("商品序号无效！");
    }
    auto it = items_.begin();
    std::advance(it, static_cast<std::ptrdiff_t>(oneBasedIndex - 1));
    return it;
}

} // namespace supermarket
