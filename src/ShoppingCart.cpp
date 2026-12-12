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

namespace {

/// cart.txt 中的一行：用户名 货号 品名 单价 数量
struct CartRecord {
    std::string user;
    int id = 0;
    std::string name;
    double price = 0.0;
    int quantity = 0;
};

/// 读取 cart.txt 全部有效行（load 与 save 共用），损坏行给出提示并跳过
std::vector<CartRecord> readCartFile(const std::string& filePath) {
    std::vector<CartRecord> records;
    std::ifstream ifs(filePath);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(ifs, line)) {
        ++lineNumber;
        if (ConsoleUI::trim(line).empty()) continue;
        std::istringstream iss(line);
        CartRecord rec;
        if (!(iss >> rec.user >> rec.id >> rec.name >> rec.price >> rec.quantity)) {
            ConsoleUI::printWarning("购物车文件第 " + std::to_string(lineNumber) + " 行格式异常，已跳过。");
            continue;
        }
        records.push_back(std::move(rec));
    }
    return records;
}

} // namespace

ShoppingCart::ShoppingCart(std::string filePath) : filePath_(std::move(filePath)) {}

void ShoppingCart::load(const std::string& username) {
    ownerUsername_ = username;
    items_.clear();
    for (const auto& rec : readCartFile(filePath_)) {
        if (rec.user == ownerUsername_ && rec.quantity > 0) {
            *this += CartItem(rec.id, rec.name, rec.price, rec.quantity);
        }
    }
}

void ShoppingCart::save() const {
    if (ownerUsername_.empty()) return;
    // 先保留其他用户的记录，再写入当前用户的购物车
    std::vector<CartRecord> records = readCartFile(filePath_);
    std::ofstream ofs(filePath_, std::ios::trunc);
    if (!ofs.is_open()) {
        throw FileIOException("无法打开购物车文件进行写入: " + filePath_);
    }
    ofs << std::fixed << std::setprecision(2);
    for (const auto& rec : records) {
        if (rec.user != ownerUsername_) {
            ofs << rec.user << ' ' << rec.id << ' ' << rec.name << ' ' << rec.price << ' ' << rec.quantity << '\n';
        }
    }
    for (const auto& item : items_) {
        ofs << ownerUsername_ << ' ' << item.getProductId() << ' ' << item.getProductName() << ' '
            << item.getUnitPrice() << ' ' << item.getQuantity() << '\n';
    }
}

ShoppingCart& ShoppingCart::operator+=(const CartItem& item) {
    if (item.getQuantity() <= 0) throw InvalidInputException("购买数量必须大于 0！");
    auto it = std::find(items_.begin(), items_.end(), item);  // 使用 CartItem::operator==
    if (it != items_.end()) {
        it->setProductName(item.getProductName());
        it->setUnitPrice(item.getUnitPrice());
        it->addQuantity(item.getQuantity());
    } else {
        items_.push_back(item);
    }
    return *this;
}

ShoppingCart& ShoppingCart::operator-=(int productId) {
    auto it = findByProductId(productId);
    if (it != items_.end()) items_.erase(it);
    return *this;
}

void ShoppingCart::removeItemByIndex(std::size_t oneBasedIndex) {
    *this -= findByIndex(oneBasedIndex)->getProductId();
}

void ShoppingCart::updateQuantityByIndex(std::size_t oneBasedIndex, int newQuantity) {
    if (newQuantity <= 0) throw InvalidInputException("购买数量必须大于 0！");
    findByIndex(oneBasedIndex)->setQuantity(newQuantity);
}

/// 结算前把购物车里的品名、单价同步为库存中的最新值，返回是否发生了变化
bool ShoppingCart::syncItemInfo(int productId, const std::string& productName, double unitPrice) {
    auto it = findByProductId(productId);
    if (it == items_.end()) return false;
    bool changed = false;
    if (it->getProductName() != productName) {
        it->setProductName(productName);
        changed = true;
    }
    if (std::abs(it->getUnitPrice() - unitPrice) > 1e-9) {
        it->setUnitPrice(unitPrice);
        changed = true;
    }
    return changed;
}

int ShoppingCart::getItemQuantity(int productId) const {
    auto it = findByProductId(productId);
    return it == items_.end() ? 0 : it->getQuantity();
}

double ShoppingCart::getTotalAmount() const {
    return std::accumulate(items_.begin(), items_.end(), 0.0,
        [](double acc, const CartItem& item) { return acc + item.getSubtotal(); });
}

void ShoppingCart::display(const std::string& title) const {
    if (items_.empty()) { ConsoleUI::printWarning("购物车为空！"); return; }
    std::cout << '\n' << ConsoleUI::titleText("========== " + title + " ==========") << '\n';
    const std::vector<TableColumn> columns = {
        {"序号", 6, Align::Right}, {"货号", 6, Align::Right}, {"品名", 14, Align::Left},
        {"单价", 10, Align::Right}, {"数量", 8, Align::Right}, {"小计", 10, Align::Right}
    };
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    std::size_t index = 1;
    for (const auto& item : items_) {
        rows.push_back({
            std::to_string(index++), std::to_string(item.getProductId()), item.getProductName(),
            ConsoleUI::formatMoney(item.getUnitPrice()), std::to_string(item.getQuantity()),
            ConsoleUI::successText(ConsoleUI::formatMoney(item.getSubtotal()))
        });
    }
    ConsoleUI::printTable(columns, rows);
}

std::list<CartItem>::iterator ShoppingCart::findByProductId(int productId) {
    return std::find_if(items_.begin(), items_.end(), [productId](const CartItem& c) { return c.getProductId() == productId; });
}

std::list<CartItem>::const_iterator ShoppingCart::findByProductId(int productId) const {
    return std::find_if(items_.begin(), items_.end(), [productId](const CartItem& c) { return c.getProductId() == productId; });
}

std::list<CartItem>::iterator ShoppingCart::findByIndex(std::size_t oneBasedIndex) {
    if (oneBasedIndex == 0 || oneBasedIndex > items_.size()) throw InvalidInputException("商品序号无效！");
    auto it = items_.begin();
    std::advance(it, static_cast<std::ptrdiff_t>(oneBasedIndex - 1));
    return it;
}

std::list<CartItem>::const_iterator ShoppingCart::findByIndex(std::size_t oneBasedIndex) const {
    if (oneBasedIndex == 0 || oneBasedIndex > items_.size()) throw InvalidInputException("商品序号无效！");
    auto it = items_.begin();
    std::advance(it, static_cast<std::ptrdiff_t>(oneBasedIndex - 1));
    return it;
}

} // namespace supermarket
