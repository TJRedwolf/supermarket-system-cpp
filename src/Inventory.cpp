#include "Inventory.h"
#include "ConsoleUI.h"
#include "Exceptions.h"
#include "ProductTypes.h"
#include "Templates.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>

namespace supermarket {

Inventory::Inventory(std::string filePath)
    : filePath_(std::move(filePath)) {}

void Inventory::load() {
    products_.clear();
    std::ifstream fin(filePath_);
    if (!fin.is_open()) {
        // 首次运行时文件可能不存在，保持空库存即可
        return;
    }

    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(fin, line)) {
        ++lineNumber;
        if (ConsoleUI::trim(line).empty()) {
            continue;
        }
        try {
            products_.push_back(createProductFromLine(line));
        } catch (const SupermarketException& e) {
            ConsoleUI::printWarning("库存文件第 " + std::to_string(lineNumber) +
                                    " 行格式异常，已跳过：" + e.what());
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
    if (!fout) {
        throw FileIOException("写入库存文件失败: " + filePath_);
    }
}

Product* Inventory::findById(int id) {
    // 使用 std::find_if 按货号线性查找多态商品指针
    auto it = std::find_if(products_.begin(), products_.end(),
                           [id](const std::unique_ptr<Product>& p) {
                               return p->getId() == id;
                           });
    return it != products_.end() ? it->get() : nullptr;
}

const Product* Inventory::findById(int id) const {
    auto it = std::find_if(products_.begin(), products_.end(),
                           [id](const std::unique_ptr<Product>& p) {
                               return p->getId() == id;
                           });
    return it != products_.end() ? it->get() : nullptr;
}

std::vector<const Product*> Inventory::findByName(const std::string& name) const {
    std::vector<const Product*> matches;
    for (const auto& product : products_) {
        if (product->getName() == name) {
            matches.push_back(product.get());
        }
    }
    return matches;
}

Product* Inventory::findProduct(int id) {
    return findById(id);
}

const Product* Inventory::findProduct(int id) const {
    return findById(id);
}

std::vector<const Product*> Inventory::findProduct(const std::string& keyword) const {
    std::vector<const Product*> matches;
    if (keyword.empty()) {
        return matches;
    }
    for (const auto& product : products_) {
        if (product->getName().find(keyword) != std::string::npos ||
            product->getCategory().find(keyword) != std::string::npos) {
            matches.push_back(product.get());
        }
    }
    return matches;
}

void Inventory::listProducts(bool showCost) const {
    if (warnIfEmpty()) {
        return;
    }
    printTable(collectPointers(), showCost, false);
}

void Inventory::listProducts(const std::string& category, bool showCost) const {
    if (warnIfEmpty()) {
        return;
    }
    std::vector<const Product*> filtered;
    for (const auto& product : products_) {
        if (product->getCategory() == category) {
            filtered.push_back(product.get());
        }
    }
    if (filtered.empty()) {
        std::cout << "该类别暂无商品：" << category << '\n';
        return;
    }
    printTable(filtered, showCost, false);
}

std::size_t Inventory::countLowStock(int threshold) const {
    // 使用 std::count_if 统计低于预警阈值的商品种类数
    return static_cast<std::size_t>(
        std::count_if(products_.begin(), products_.end(),
                      [threshold](const std::unique_ptr<Product>& p) {
                          return p->getStock() < threshold;
                      }));
}

std::vector<const Product*> Inventory::getLowStockProducts(int threshold) const {
    return filterItems(collectPointers(), [threshold](const Product* p) {
        return p != nullptr && p->getStock() < threshold;
    });
}

double Inventory::getTotalStockCost() const {
    // 使用 std::accumulate 累加各商品库存成本
    return std::accumulate(products_.begin(), products_.end(), 0.0,
                           [](double sum, const std::unique_ptr<Product>& p) {
                               return sum + p->getStockCost();
                           });
}

double Inventory::getTotalStockValue() const {
    return std::accumulate(products_.begin(), products_.end(), 0.0,
                           [](double sum, const std::unique_ptr<Product>& p) {
                               return sum + p->getStockValue();
                           });
}

double Inventory::getTotalSalesRevenue() const {
    return std::accumulate(products_.begin(), products_.end(), 0.0,
                           [](double sum, const std::unique_ptr<Product>& p) {
                               return sum + p->getSalesRevenue();
                           });
}

double Inventory::getTotalProfit() const {
    return std::accumulate(products_.begin(), products_.end(), 0.0,
                           [](double sum, const std::unique_ptr<Product>& p) {
                               return sum + p->getProfit();
                           });
}

int Inventory::nextId() const noexcept {
    int maxId = 0;
    for (const auto& product : products_) {
        if (product && product->getId() > maxId) {
            maxId = product->getId();
        }
    }
    return maxId + 1;
}

void Inventory::addProduct(std::unique_ptr<Product> product) {
    if (!product) {
        throw InvalidInputException("不能添加空商品对象。");
    }
    products_.push_back(std::move(product));
}

bool Inventory::removeProductById(int id) {
    auto it = std::find_if(products_.begin(), products_.end(),
                           [id](const std::unique_ptr<Product>& p) {
                               return p->getId() == id;
                           });
    if (it == products_.end()) {
        return false;
    }
    products_.erase(it);
    return true;
}

void Inventory::sort(SortMode mode) {
    // 使用 std::sort + 共享比较器 compareByMode 支持 5 种排序维度
    std::sort(products_.begin(), products_.end(),
              [mode](const std::unique_ptr<Product>& a,
                     const std::unique_ptr<Product>& b) {
                  return compareByMode(a.get(), b.get(), mode);
              });
}

double Inventory::purchaseProduct(int id, int quantity) {
    Product* product = findById(id);
    if (product == nullptr) {
        throw InvalidInputException("商品货号不存在: " + std::to_string(id));
    }
    double total = product->calcSalePrice(quantity);
    product->deductStock(quantity);
    return total;
}

bool Inventory::warnIfEmpty() const {
    if (products_.empty()) {
        std::cout << "暂无库存信息！\n";
        return true;
    }
    return false;
}

SortMode Inventory::chooseSortMode() const {
    std::cout << ">>>-------------------------------------\n";
    std::cout << "请选择排序方式：\n";
    std::cout << "1.默认(按货号)\n";
    std::cout << "2.按售价升序\n";
    std::cout << "3.按售价降序\n";
    std::cout << "4.按销量降序\n";
    std::cout << "5.按库存升序\n";
    int choice = ConsoleUI::inputInt("请选择对应数字1-5：", 1, 5);
    return static_cast<SortMode>(choice);
}

std::vector<const Product*> Inventory::collectPointers() const {
    std::vector<const Product*> ptrs;
    ptrs.reserve(products_.size());
    for (const auto& product : products_) {
        ptrs.push_back(product.get());
    }
    return ptrs;
}

bool Inventory::compareByMode(const Product* a, const Product* b, SortMode mode) {
    switch (mode) {
        case SortMode::ByPriceAsc:
            if (a->getSellPrice() != b->getSellPrice()) {
                return a->getSellPrice() < b->getSellPrice();
            }
            break;
        case SortMode::ByPriceDesc:
            if (a->getSellPrice() != b->getSellPrice()) {
                return a->getSellPrice() > b->getSellPrice();
            }
            break;
        case SortMode::BySoldDesc:
            if (a->getSold() != b->getSold()) {
                return a->getSold() > b->getSold();
            }
            break;
        case SortMode::ByStockAsc:
            if (a->getStock() != b->getStock()) {
                return a->getStock() < b->getStock();
            }
            break;
        case SortMode::ById:
        default:
            break;
    }
    return a->getId() < b->getId();
}

std::vector<const Product*> Inventory::sortedPointers(SortMode mode) const {
    std::vector<const Product*> ptrs = collectPointers();
    std::sort(ptrs.begin(), ptrs.end(), [mode](const Product* a, const Product* b) {
        return compareByMode(a, b, mode);
    });
    return ptrs;
}

void Inventory::printTable(const std::vector<const Product*>& items,
                           bool showCost,
                           bool showSold) const {
    std::vector<TableColumn> columns;
    columns.push_back({"货号", 4, Align::Right});
    columns.push_back({"品名", 12, Align::Left});
    columns.push_back({"类别", 6, Align::Center});
    if (showCost) {
        columns.push_back({"进价", 8, Align::Right});
    }
    columns.push_back({"售价", 8, Align::Right});
    columns.push_back({"库存", 6, Align::Right});
    if (showSold) {
        columns.push_back({"已售", 6, Align::Right});
    }
    columns.push_back({"特性/优惠", 28, Align::Left});

    std::vector<std::vector<std::string>> rows;
    rows.reserve(items.size());
    for (const Product* item : items) {
        std::vector<std::string> row;
        row.push_back(std::to_string(item->getId()));
        row.push_back(item->getName());
        row.push_back(item->getCategory());

        if (showCost) {
            row.push_back(ConsoleUI::formatMoney(item->getCostPrice()));
        }

        row.push_back(ConsoleUI::formatMoney(item->getSellPrice()));

        std::string stockStr = std::to_string(item->getStock());
        if (item->getStock() == 0) {
            stockStr = ConsoleUI::errorText(stockStr);
        } else if (item->getStock() < kDefaultLowStockThreshold) {
            stockStr = ConsoleUI::warningText(stockStr);
        }
        row.push_back(stockStr);

        if (showSold) {
            row.push_back(std::to_string(item->getSold()));
        }
        row.push_back(item->getExtraInfo());
        rows.push_back(std::move(row));
    }

    ConsoleUI::printTable(columns, rows);
}

void Inventory::interactiveAdd() {
    std::cout << "\n===== 建立库存信息 =====\n";
    std::cout << "输入商品名为0时停止添加。\n";
    while (true) {
        std::string name = ConsoleUI::inputString("\n请输入品名：", false);
        if (name == "0") {
            break;
        }
        const bool hasBlank = std::any_of(name.begin(), name.end(), [](unsigned char ch) {
            return std::isspace(ch) != 0;
        });
        if (hasBlank) {
            std::cout << "品名不能包含空白字符，请重新输入。\n";
            continue;
        }

        std::cout << "请选择商品类别：1.食品  2.饮品  3.日用品\n";
        int catChoice = ConsoleUI::inputInt("请选择类别 (1-3)：", 1, 3);

        double costPrice = ConsoleUI::inputDouble("请输入进价：");
        double sellPrice = ConsoleUI::inputDouble("请输入售价：");
        int stock = ConsoleUI::inputInt("请输入库存数量：");

        if (costPrice < 0.0 || sellPrice < 0.0 || stock < 0) {
            std::cout << "价格和数量不能为负，添加失败。\n";
            continue;
        }

        int id = nextId();
        if (catChoice == 1) {
            int shelfLife = ConsoleUI::inputInt("请输入保质期天数：", 1, 3650);
            char nearCh = ConsoleUI::inputChar("是否临期(8折)? (y/n)：", true);
            bool nearExpiry = (nearCh == 'y' || nearCh == 'Y');
            products_.push_back(std::make_unique<FoodProduct>(
                id, name, costPrice, sellPrice, stock, 0, shelfLife, nearExpiry));
        } else if (catChoice == 2) {
            int shelfLife = ConsoleUI::inputInt("请输入保质期天数：", 1, 3650);
            int volumeMl = ConsoleUI::inputInt("请输入容量(ml)：", 1, 50000);
            products_.push_back(std::make_unique<BeverageProduct>(
                id, name, costPrice, sellPrice, stock, 0, shelfLife, volumeMl));
        } else {
            std::string spec;
            while (true) {
                spec = ConsoleUI::inputString("请输入规格/材质（不含空白字符）：", false);
                const bool specBlank = std::any_of(spec.begin(), spec.end(), [](unsigned char ch) {
                    return std::isspace(ch) != 0;
                });
                if (!specBlank) {
                    break;
                }
                ConsoleUI::printWarning("规格/材质不能包含空白字符，请重新输入。");
            }
            products_.push_back(std::make_unique<DailyProduct>(
                id, name, costPrice, sellPrice, stock, 0, spec));
        }
        std::cout << "添加成功！\n";
    }
}

void Inventory::displayPagedProducts(const std::vector<const Product*>& items,
                                     bool showCost,
                                     const std::string& title) const {
    constexpr std::size_t kPageSize = 8;
    if (items.size() <= kPageSize) {
        printTable(items, showCost, false);
        return;
    }

    PagedView<const Product*> pager(items, kPageSize);
    while (true) {
        std::cout << '\n'
                  << ConsoleUI::titleText("=== " + title + " [第 " +
                                          std::to_string(pager.currentPage()) + "/" +
                                          std::to_string(pager.totalPages()) + " 页，共 " +
                                          std::to_string(pager.totalItems()) + " 件] ===")
                  << '\n';
        printTable(pager.currentPageItems(), showCost, false);
        std::cout << "操作：[n]下一页  [p]上一页  [g]跳转  [q]返回\n";
        char cmd = ConsoleUI::inputChar("请选择分页操作（默认 q 返回）：", true);
        if (cmd == '\0' || cmd == 'q' || cmd == 'Q') {
            break;
        }
        if (cmd == 'n' || cmd == 'N') {
            if (!pager.nextPage()) {
                ConsoleUI::printWarning("已经是最后一页。");
            }
        } else if (cmd == 'p' || cmd == 'P') {
            if (!pager.prevPage()) {
                ConsoleUI::printWarning("已经是第一页。");
            }
        } else if (cmd == 'g' || cmd == 'G') {
            std::size_t target = inputNumber<std::size_t>(
                "请输入目标页码 (1-" + std::to_string(pager.totalPages()) + ")：",
                1,
                pager.totalPages());
            pager.goToPage(target);
        } else {
            ConsoleUI::printWarning("无效分页指令，请输入 n / p / g / q。");
        }
    }
}

void Inventory::showAdminProducts(bool askSort) {
    if (warnIfEmpty()) {
        return;
    }
    if (askSort) {
        SortMode mode = chooseSortMode();
        displayPagedProducts(sortedPointers(mode), true, "库存商品列表");
        return;
    }
    printTable(collectPointers(), true, false);
}

void Inventory::showUserProducts(bool askSort) {
    if (warnIfEmpty()) {
        return;
    }
    if (askSort) {
        SortMode mode = chooseSortMode();
        displayPagedProducts(sortedPointers(mode), false, "在售商品列表");
        return;
    }
    printTable(collectPointers(), false, false);
}

void Inventory::interactiveQuery(bool showCost) const {
    if (warnIfEmpty()) {
        return;
    }
    std::cout << "1.按货号查询\n";
    std::cout << "2.按品名/关键字查询\n";
    std::cout << "3.按类别筛选\n";
    int choice = ConsoleUI::inputInt("请选择查询方式：");
    if (choice == 1) {
        int id = ConsoleUI::inputInt("请输入商品货号：");
        const Product* item = findProduct(id);
        if (item == nullptr) {
            std::cout << "货号不存在！\n";
            return;
        }
        printTable({item}, showCost, false);
    } else if (choice == 2) {
        std::string keyword = ConsoleUI::inputString("请输入品名或关键字：", false);
        auto matches = findProduct(keyword);
        if (matches.empty()) {
            std::cout << "未找到该商品！\n";
            return;
        }
        printTable(matches, showCost, false);
    } else if (choice == 3) {
        std::string category = ConsoleUI::inputString("请输入类别(食品/饮品/日用品)：", false);
        listProducts(category, showCost);
    } else {
        std::cout << "选择无效！\n";
    }
}

void Inventory::interactiveQueryAdmin() const {
    interactiveQuery(true);
}

void Inventory::interactiveQueryUser() const {
    interactiveQuery(false);
}

void Inventory::interactiveModify() {
    if (warnIfEmpty()) {
        return;
    }
    int id = ConsoleUI::inputInt("请输入要修改的商品货号：");
    Product* item = findById(id);
    if (item == nullptr) {
        std::cout << "货号不存在！\n";
        return;
    }

    std::cout << "1.修改进价\n";
    std::cout << "2.修改售价\n";
    std::cout << "3.修改库存\n";
    std::cout << "4.修改品名\n";
    std::cout << "5.补货\n";
    std::cout << "6.修改分类扩展属性（" << item->getCategory() << "）\n";
    int choice = ConsoleUI::inputInt("请选择要修改的内容：");

    if (choice == 1) {
        double cost = ConsoleUI::inputDouble("请输入新的进价：");
        if (cost < 0.0) {
            std::cout << "进价不能为负！\n";
            return;
        }
        item->setCostPrice(cost);
    } else if (choice == 2) {
        double price = ConsoleUI::inputDouble("请输入新的售价：");
        if (price < 0.0) {
            std::cout << "售价不能为负！\n";
            return;
        }
        item->setSellPrice(price);
    } else if (choice == 3) {
        int stock = ConsoleUI::inputInt("请输入新的库存：");
        if (stock < 0) {
            std::cout << "库存不能为负！\n";
            return;
        }
        item->setStock(stock);
    } else if (choice == 4) {
        std::string name = ConsoleUI::inputString("请输入新的商品品名：", true);
        if (name.empty()) {
            std::cout << "商品名不能为空！\n";
            return;
        }
        if (name.find(' ') != std::string::npos) {
            std::cout << "品名不能包含空格！\n";
            return;
        }
        item->setName(name);
    } else if (choice == 5) {
        int addNum = ConsoleUI::inputInt("请输入补货数量：");
        if (addNum <= 0) {
            std::cout << "补货数量必须大于0！\n";
            return;
        }
        item->restock(addNum);
    } else if (choice == 6) {
        if (auto* food = dynamic_cast<FoodProduct*>(item)) {
            int shelfLife = ConsoleUI::inputInt("请输入新的保质期（天）：", 1, 3650);
            char nearCh = ConsoleUI::inputChar("是否设为临期8折商品？(y/n)：");
            food->setShelfLifeDays(shelfLife);
            food->setNearExpiry(nearCh == 'y' || nearCh == 'Y');
        } else if (auto* bev = dynamic_cast<BeverageProduct*>(item)) {
            int shelfLife = ConsoleUI::inputInt("请输入新的保质期（天）：", 1, 3650);
            int volume = ConsoleUI::inputInt("请输入新的容量（ml）：", 1, 50000);
            bev->setShelfLifeDays(shelfLife);
            bev->setVolumeMl(volume);
        } else if (auto* daily = dynamic_cast<DailyProduct*>(item)) {
            std::string spec = ConsoleUI::inputString("请输入新的规格/材质（不含空格）：");
            if (spec.find(' ') != std::string::npos) {
                std::cout << "规格/材质不能包含空格！\n";
                return;
            }
            daily->setSpec(spec);
        } else {
            std::cout << "当前商品无可扩展的分类属性！\n";
            return;
        }
    } else {
        std::cout << "选择无效！\n";
        return;
    }
    std::cout << "修改成功！\n";
}

void Inventory::interactiveDelete() {
    if (warnIfEmpty()) {
        return;
    }
    showAdminProducts(false);
    int id = ConsoleUI::inputInt("请输入要删除的商品货号：");
    const Product* item = findById(id);
    if (item == nullptr) {
        std::cout << "货号不存在！\n";
        return;
    }
    std::cout << "确认删除 [" << item->getName() << "] 吗？";
    char confirm = ConsoleUI::inputChar("(y/n)：", true);
    if (confirm != 'y' && confirm != 'Y') {
        std::cout << "已取消删除。\n";
        return;
    }
    removeProductById(id);
    std::cout << "删除成功！\n";
}

void Inventory::showSalesReport() const {
    if (warnIfEmpty()) {
        return;
    }
    const double stockCost = getTotalStockCost();
    const double stockValue = getTotalStockValue();
    const double salesMoney = getTotalSalesRevenue();
    const double profit = getTotalProfit();
    const std::size_t lowStockCount = countLowStock(kDefaultLowStockThreshold);

    std::cout << '\n' << ConsoleUI::titleText("========== 销售统计（按现行标价估算） ==========") << '\n';
    printTable(collectPointers(), true, true);

    std::cout << "库存总成本：" << ConsoleUI::formatMoney(stockCost) << " 元\n";
    std::cout << "库存总价值：" << ConsoleUI::formatMoney(stockValue) << " 元\n";
    std::cout << "按现价估算销售额：" << ConsoleUI::successText(ConsoleUI::formatMoney(salesMoney) + " 元") << '\n';
    std::cout << "按现价估算毛利润：" << ConsoleUI::successText(ConsoleUI::formatMoney(profit) + " 元") << '\n';
    std::cout << ConsoleUI::colorize("注：未计入临期/满件/VIP 折扣，实际成交额请以“订单流水与分类营收统计”为准。",
                                     ConsoleColor::Dim) << '\n';
    if (lowStockCount > 0) {
        std::cout << ConsoleUI::warningText(
            "低库存预警(<" + std::to_string(kDefaultLowStockThreshold) + "件)：" +
            std::to_string(lowStockCount) + " 种商品，请及时补货！")
                  << '\n';
    }
}

} // namespace supermarket
