#include "Inventory.h"
#include "ConsoleUI.h"
#include "Exceptions.h"
#include "ProductTypes.h"
#include "Templates.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <numeric>

namespace supermarket {

namespace {

bool hasWhitespace(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](unsigned char ch) { return std::isspace(ch) != 0; });
}

std::string inputTokenNoSpace(const std::string& prompt, const std::string& fieldName) {
    while (true) {
        std::string val = ConsoleUI::inputString(prompt, false);
        if (!hasWhitespace(val)) return val;
        ConsoleUI::printWarning(fieldName + "不能包含空白字符，请重新输入。");
    }
}

} // namespace

Inventory::Inventory(std::string filePath) : filePath_(std::move(filePath)) {}

void Inventory::load() {
    products_.clear();
    std::ifstream fin(filePath_);
    if (!fin.is_open()) return;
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
    std::vector<const Product*> matches;
    if (keyword.empty()) return matches;
    for (const auto& p : products_) {
        if (p->getName().find(keyword) != std::string::npos || p->getCategory().find(keyword) != std::string::npos)
            matches.push_back(p.get());
    }
    return matches;
}

void Inventory::listProducts(bool showCost) const {
    if (!warnIfEmpty()) printTable(collectPointers(), showCost, false);
}

void Inventory::listProducts(const std::string& category, bool showCost) const {
    if (warnIfEmpty()) return;
    std::vector<const Product*> filtered;
    for (const auto& p : products_) {
        if (p->getCategory() == category) filtered.push_back(p.get());
    }
    if (filtered.empty()) std::cout << "该类别暂无商品：" << category << '\n';
    else printTable(filtered, showCost, false);
}

std::size_t Inventory::countLowStock(int threshold) const {
    return static_cast<std::size_t>(std::count_if(
        products_.begin(), products_.end(), [threshold](const auto& p) { return p->getStock() < threshold; }));
}

std::vector<const Product*> Inventory::getLowStockProducts(int threshold) const {
    return filterItems(collectPointers(), [threshold](const Product* p) { return p != nullptr && p->getStock() < threshold; });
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

int Inventory::nextId() const noexcept {
    int maxId = 0;
    for (const auto& p : products_) {
        if (p && p->getId() > maxId) maxId = p->getId();
    }
    return maxId + 1;
}

bool Inventory::removeProductById(int id) {
    auto it = std::find_if(products_.begin(), products_.end(), [id](const auto& p) { return p->getId() == id; });
    if (it == products_.end()) return false;
    products_.erase(it);
    return true;
}

double Inventory::purchaseProduct(int id, int quantity) {
    Product* product = findProduct(id);
    if (product == nullptr) throw InvalidInputException("商品货号不存在: " + std::to_string(id));
    double total = product->calcSalePrice(quantity);
    product->deductStock(quantity);
    return total;
}

bool Inventory::warnIfEmpty() const {
    if (!products_.empty()) return false;
    std::cout << "暂无库存信息！\n";
    return true;
}

SortMode Inventory::chooseSortMode() const {
    std::cout << ">>>-------------------------------------\n"
              << "请选择排序方式：1.货号  2.售价升序  3.售价降序  4.销量降序  5.库存升序\n";
    return static_cast<SortMode>(ConsoleUI::inputInt("请选择对应数字1-5：", 1, 5));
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
    return a->getId() < b->getId();
}

std::vector<const Product*> Inventory::sortedPointers(SortMode mode) const {
    auto ptrs = collectPointers();
    std::sort(ptrs.begin(), ptrs.end(), [mode](const Product* a, const Product* b) { return compareByMode(a, b, mode); });
    return ptrs;
}

void Inventory::printTable(const std::vector<const Product*>& items, bool showCost, bool showSold) const {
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

void Inventory::interactiveAdd() {
    std::cout << "\n===== 建立库存信息（输入品名为 0 停止）=====\n";
    while (true) {
        std::string name = ConsoleUI::inputString("\n请输入品名：", false);
        if (name == "0") break;
        if (hasWhitespace(name)) {
            ConsoleUI::printWarning("品名不能包含空白字符，请重新输入。");
            continue;
        }
        std::cout << "请选择商品类别：1.食品  2.饮品  3.日用品\n";
        int cat = ConsoleUI::inputInt("请选择类别 (1-3)：", 1, 3);
        double cost = ConsoleUI::inputDouble("请输入进价：", 0.0, 1e9);
        double sell = ConsoleUI::inputDouble("请输入售价：", 0.0, 1e9);
        int stock = ConsoleUI::inputInt("请输入库存数量：", 0, 1000000);
        int id = nextId();

        if (cat == 1) {
            int days = ConsoleUI::inputInt("请输入保质期天数：", 1, 3650);
            char nearCh = ConsoleUI::inputChar("是否临期(8折)? (y/n)：", true);
            bool nearExp = (nearCh == 'y' || nearCh == 'Y');
            products_.push_back(std::make_unique<FoodProduct>(id, name, cost, sell, stock, 0, days, nearExp));
        } else if (cat == 2) {
            int days = ConsoleUI::inputInt("请输入保质期天数：", 1, 3650);
            int vol = ConsoleUI::inputInt("请输入容量(ml)：", 1, 50000);
            products_.push_back(std::make_unique<BeverageProduct>(id, name, cost, sell, stock, 0, days, vol));
        } else {
            std::string spec = inputTokenNoSpace("请输入规格/材质（不含空白字符）：", "规格/材质");
            products_.push_back(std::make_unique<DailyProduct>(id, name, cost, sell, stock, 0, spec));
        }
        ConsoleUI::printSuccess("添加成功！");
    }
}

void Inventory::displayPagedProducts(const std::vector<const Product*>& items, bool showCost, const std::string& title) const {
    constexpr std::size_t kPageSize = 8;
    if (items.size() <= kPageSize) {
        printTable(items, showCost, false);
        return;
    }
    PagedView<const Product*> pager(items, kPageSize);
    while (true) {
        std::cout << '\n' << ConsoleUI::titleText("=== " + title + " [第 " + std::to_string(pager.currentPage()) +
            "/" + std::to_string(pager.totalPages()) + " 页，共 " + std::to_string(pager.totalItems()) + " 件] ===") << '\n';
        printTable(pager.currentPageItems(), showCost, false);
        char cmd = ConsoleUI::inputChar("操作：[n]下一页 [p]上一页 [g]跳转 [q]返回（默认 q）：", true);
        if (cmd == '\0' || cmd == 'q' || cmd == 'Q') break;
        if (cmd == 'n' || cmd == 'N') {
            if (!pager.nextPage()) {
                ConsoleUI::printWarning("已经是最后一页。");
            }
        } else if (cmd == 'p' || cmd == 'P') {
            if (!pager.prevPage()) {
                ConsoleUI::printWarning("已经是第一页。");
            }
        } else if (cmd == 'g' || cmd == 'G') {
            pager.goToPage(inputNumber<std::size_t>("请输入目标页码：", 1, pager.totalPages()));
        } else {
            ConsoleUI::printWarning("无效指令，请输入 n / p / g / q。");
        }
    }
}

void Inventory::showAdminProducts(bool askSort) const {
    if (warnIfEmpty()) {
        return;
    }
    if (askSort) {
        displayPagedProducts(sortedPointers(chooseSortMode()), true, "库存商品列表");
    } else {
        printTable(collectPointers(), true, false);
    }
}

void Inventory::showUserProducts(bool askSort) const {
    if (warnIfEmpty()) {
        return;
    }
    if (askSort) {
        displayPagedProducts(sortedPointers(chooseSortMode()), false, "在售商品列表");
    } else {
        printTable(collectPointers(), false, false);
    }
}

void Inventory::interactiveQuery(bool showCost) const {
    if (warnIfEmpty()) {
        return;
    }
    std::cout << "1.按货号查询  2.按品名/关键字查询  3.按类别筛选\n";
    int choice = ConsoleUI::inputInt("请选择查询方式：", 1, 3);
    if (choice == 1) {
        const Product* item = findProduct(ConsoleUI::inputInt("请输入商品货号："));
        if (!item) {
            std::cout << "货号不存在！\n";
        } else {
            printTable({item}, showCost, false);
        }
    } else if (choice == 2) {
        auto matches = findProduct(ConsoleUI::inputString("请输入品名或关键字：", false));
        if (matches.empty()) {
            std::cout << "未找到该商品！\n";
        } else {
            printTable(matches, showCost, false);
        }
    } else {
        listProducts(ConsoleUI::inputString("请输入类别(食品/饮品/日用品)：", false), showCost);
    }
}

void Inventory::interactiveModify() {
    if (warnIfEmpty()) {
        return;
    }
    Product* item = findProduct(ConsoleUI::inputInt("请输入要修改的商品货号："));
    if (!item) {
        std::cout << "货号不存在！\n";
        return;
    }

    std::cout << "1.修改进价  2.修改售价  3.修改库存  4.修改品名  5.补货  6.修改扩展属性(" << item->getCategory() << ")\n";
    int choice = ConsoleUI::inputInt("请选择要修改的内容：", 1, 6);
    if (choice == 1) {
        item->setCostPrice(ConsoleUI::inputDouble("请输入新的进价：", 0.0, 1e9));
    } else if (choice == 2) {
        item->setSellPrice(ConsoleUI::inputDouble("请输入新的售价：", 0.0, 1e9));
    } else if (choice == 3) {
        item->setStock(ConsoleUI::inputInt("请输入新的库存：", 0, 1000000));
    } else if (choice == 4) {
        item->setName(inputTokenNoSpace("请输入新的商品品名：", "品名"));
    } else if (choice == 5) {
        item->restock(ConsoleUI::inputInt("请输入补货数量：", 1, 1000000));
    } else {
        if (auto* food = dynamic_cast<FoodProduct*>(item)) {
            food->setShelfLifeDays(ConsoleUI::inputInt("请输入新的保质期（天）：", 1, 3650));
            char nearCh = ConsoleUI::inputChar("是否设为临期8折商品？(y/n)：");
            food->setNearExpiry(nearCh == 'y' || nearCh == 'Y');
        } else if (auto* bev = dynamic_cast<BeverageProduct*>(item)) {
            bev->setShelfLifeDays(ConsoleUI::inputInt("请输入新的保质期（天）：", 1, 3650));
            bev->setVolumeMl(ConsoleUI::inputInt("请输入新的容量（ml）：", 1, 50000));
        } else if (auto* daily = dynamic_cast<DailyProduct*>(item)) {
            daily->setSpec(inputTokenNoSpace("请输入新的规格/材质：", "规格/材质"));
        }
    }
    ConsoleUI::printSuccess("修改成功！");
}

void Inventory::interactiveDelete() {
    if (warnIfEmpty()) return;
    showAdminProducts(false);
    int id = ConsoleUI::inputInt("请输入要删除的商品货号：");
    const Product* item = findProduct(id);
    if (!item) { std::cout << "货号不存在！\n"; return; }
    std::cout << "确认删除 [" << item->getName() << "] 吗？";
    char confirm = ConsoleUI::inputChar("(y/n)：", true);
    if (confirm == 'y' || confirm == 'Y') {
        removeProductById(id);
        ConsoleUI::printSuccess("删除成功！");
    } else {
        std::cout << "已取消删除。\n";
    }
}

void Inventory::showSalesReport() const {
    if (warnIfEmpty()) return;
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
