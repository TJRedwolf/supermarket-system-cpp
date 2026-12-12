#include "Inventory.h"
#include "ConsoleUI.h"
#include "Exceptions.h"
#include "ProductTypes.h"
#include "Templates.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <numeric>

namespace supermarket {

Inventory::Inventory(std::string filePath) : filePath_(std::move(filePath)) {}

void Inventory::load() {
    products_.clear();
    std::ifstream fin(filePath_);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(fin, line)) {
        ++lineNumber;
        if (ConsoleUI::trim(line).empty()) continue;
        try {
            products_.push_back(createProductFromLine(line));
        } catch (const SupermarketException& e) {
            ConsoleUI::printWarning("库存文件第 " + std::to_string(lineNumber) + " 行格式异常，已跳过：" + e.what());
        }
    }
}

void Inventory::save() const {
    std::ofstream fout(filePath_, std::ios::trunc);
    if (!fout.is_open()) {
        throw FileIOException("无法打开库存文件进行保存: " + filePath_);
    }
    for (const auto& product : products_) {
        fout << product->serialize() << '\n';
    }
}

Product* Inventory::findProduct(int id) {
    auto it = std::find_if(products_.begin(), products_.end(),
                           [id](const auto& p) { return p->getId() == id; });
    return it != products_.end() ? it->get() : nullptr;
}

const Product* Inventory::findProduct(int id) const {
    auto it = std::find_if(products_.begin(), products_.end(),
                           [id](const auto& p) { return p->getId() == id; });
    return it != products_.end() ? it->get() : nullptr;
}

std::vector<const Product*> Inventory::findProduct(const std::string& keyword) const {
    return filterItems(collectPointers(), [&keyword](const Product* p) {
        return p->getName().find(keyword) != std::string::npos ||
               p->getCategory().find(keyword) != std::string::npos;
    });
}

int Inventory::nextId() const noexcept {
    int maxId = 0;
    for (const auto& p : products_) {
        maxId = std::max(maxId, p->getId());
    }
    return maxId + 1;
}

void Inventory::addProduct(std::unique_ptr<Product> product) {
    products_.push_back(std::move(product));
}

bool Inventory::removeProductById(int id) {
    auto it = std::find_if(products_.begin(), products_.end(), [id](const auto& p) { return p->getId() == id; });
    if (it == products_.end()) return false;
    products_.erase(it);
    return true;
}

void Inventory::purchaseProduct(int id, int quantity) {
    Product* product = findProduct(id);
    if (product == nullptr) throw InvalidInputException("商品货号不存在: " + std::to_string(id));
    product->deductStock(quantity);
}

std::vector<const Product*> Inventory::collectPointers() const {
    std::vector<const Product*> ptrs;
    ptrs.reserve(products_.size());
    for (const auto& p : products_) ptrs.push_back(p.get());
    return ptrs;
}

bool Inventory::compareByMode(const Product* a, const Product* b, SortMode mode) {
    if (mode == SortMode::ByPriceAsc && a->getSellPrice() != b->getSellPrice()) {
        return a->getSellPrice() < b->getSellPrice();
    }
    if (mode == SortMode::ByPriceDesc && a->getSellPrice() != b->getSellPrice()) {
        return a->getSellPrice() > b->getSellPrice();
    }
    if (mode == SortMode::BySoldDesc && a->getSold() != b->getSold()) {
        return a->getSold() > b->getSold();
    }
    if (mode == SortMode::ByStockAsc && a->getStock() != b->getStock()) {
        return a->getStock() < b->getStock();
    }
    return *a < *b;  // 其余情况按货号升序（Product::operator<）
}

std::vector<const Product*> Inventory::sortedProducts(SortMode mode) const {
    auto ptrs = collectPointers();
    std::sort(ptrs.begin(), ptrs.end(), [mode](const Product* a, const Product* b) { return compareByMode(a, b, mode); });
    return ptrs;
}

std::size_t Inventory::countLowStock(int threshold) const {
    return static_cast<std::size_t>(std::count_if(
        products_.begin(), products_.end(), [threshold](const auto& p) { return p->getStock() < threshold; }));
}

std::vector<const Product*> Inventory::getLowStockProducts(int threshold) const {
    return filterItems(collectPointers(), [threshold](const Product* p) { return p->getStock() < threshold; });
}

double Inventory::getTotalStockCost() const {
    return std::accumulate(products_.begin(), products_.end(), 0.0, [](double s, const auto& p) { return s + p->getStockCost(); });
}

double Inventory::getTotalStockValue() const {
    return std::accumulate(products_.begin(), products_.end(), 0.0, [](double s, const auto& p) { return s + p->getStockValue(); });
}

double Inventory::getTotalSalesRevenue() const {
    return std::accumulate(products_.begin(), products_.end(), 0.0, [](double s, const auto& p) { return s + p->getSalesRevenue(); });
}

double Inventory::getTotalProfit() const {
    return std::accumulate(products_.begin(), products_.end(), 0.0, [](double s, const auto& p) { return s + p->getProfit(); });
}

void Inventory::listProducts(bool showCost) const {
    printTable(collectPointers(), showCost);
}

void Inventory::listProducts(const std::string& category, bool showCost) const {
    auto filtered = filterItems(collectPointers(), [&category](const Product* p) { return p->getCategory() == category; });
    if (filtered.empty()) {
        ConsoleUI::printWarning("该类别暂无商品：" + category);
    } else {
        printTable(filtered, showCost);
    }
}

void Inventory::printTable(const std::vector<const Product*>& items, bool showCost, bool showSold) {
    std::vector<TableColumn> cols = {{"货号", 4, Align::Right}, {"品名", 12, Align::Left}, {"类别", 6, Align::Center}};
    if (showCost) cols.push_back({"进价", 8, Align::Right});
    cols.push_back({"售价", 8, Align::Right});
    cols.push_back({"库存", 6, Align::Right});
    if (showSold) cols.push_back({"已售", 6, Align::Right});
    cols.push_back({"特性/优惠", 28, Align::Left});

    std::vector<std::vector<std::string>> rows;
    rows.reserve(items.size());
    for (const Product* item : items) {
        std::vector<std::string> row = {std::to_string(item->getId()), item->getName(), item->getCategory()};
        if (showCost) row.push_back(ConsoleUI::formatMoney(item->getCostPrice()));
        row.push_back(ConsoleUI::formatMoney(item->getSellPrice()));
        std::string stockStr = std::to_string(item->getStock());
        if (item->getStock() == 0) stockStr = ConsoleUI::errorText(stockStr);
        else if (item->getStock() < kDefaultLowStockThreshold) stockStr = ConsoleUI::warningText(stockStr);
        row.push_back(stockStr);
        if (showSold) row.push_back(std::to_string(item->getSold()));
        row.push_back(item->getExtraInfo());
        rows.push_back(std::move(row));
    }
    ConsoleUI::printTable(cols, rows);
}

void Inventory::showSalesReport() const {
    std::cout << '\n' << ConsoleUI::titleText("========== 销售统计（按现行标价估算） ==========") << '\n';
    printTable(collectPointers(), true, true);
    std::cout << "库存总成本：" << ConsoleUI::formatMoney(getTotalStockCost()) << " 元\n"
              << "库存总价值：" << ConsoleUI::formatMoney(getTotalStockValue()) << " 元\n"
              << "按现价估算销售额：" << ConsoleUI::successText(ConsoleUI::formatMoney(getTotalSalesRevenue()) + " 元") << '\n'
              << "按现价估算毛利润：" << ConsoleUI::successText(ConsoleUI::formatMoney(getTotalProfit()) + " 元") << '\n'
              << ConsoleUI::colorize("注：未计入临期/满件/VIP 折扣，实际成交额请以“订单流水与分类营收统计”为准。", ConsoleColor::Dim) << '\n';
    std::size_t low = countLowStock();
    if (low > 0) {
        ConsoleUI::printWarning("低库存预警(<" + std::to_string(kDefaultLowStockThreshold) + "件)：" +
                                std::to_string(low) + " 种商品，请及时补货！");
    }
}

} // namespace supermarket
