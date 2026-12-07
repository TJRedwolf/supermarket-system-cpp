#include "Inventory.h"
#include "ConsoleUI.h"
#include "Exceptions.h"
#include "ProductTypes.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace supermarket {

Inventory::Inventory(std::string filePath)
    : filePath_(std::move(filePath)) {}

void Inventory::load() {
    products_.clear();
    std::ifstream fin(filePath_);
    if (!fin.is_open()) {
        // File may not exist on first run; start with empty inventory.
        return;
    }

    std::string line;
    while (std::getline(fin, line)) {
        if (ConsoleUI::trim(line).empty()) {
            continue;
        }
        products_.push_back(createProductFromLine(line));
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
    for (const auto& product : products_) {
        if (product->getId() == id) {
            return product.get();
        }
    }
    return nullptr;
}

const Product* Inventory::findById(int id) const {
    for (const auto& product : products_) {
        if (product->getId() == id) {
            return product.get();
        }
    }
    return nullptr;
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

int Inventory::nextId() const noexcept {
    return static_cast<int>(products_.size()) + 1;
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
    resetIds();
    return true;
}

void Inventory::sort(SortMode mode) {
    std::sort(products_.begin(), products_.end(),
              [mode](const std::unique_ptr<Product>& a,
                     const std::unique_ptr<Product>& b) {
                  if (mode == SortMode::ByPriceAsc) {
                      if (a->getSellPrice() != b->getSellPrice()) {
                          return a->getSellPrice() < b->getSellPrice();
                      }
                  }
                  return a->getId() < b->getId();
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
    int choice = ConsoleUI::inputInt("请选择对应数字1-2：", 1, 2);
    return choice == 2 ? SortMode::ByPriceAsc : SortMode::ById;
}

void Inventory::resetIds() {
    for (std::size_t i = 0; i < products_.size(); ++i) {
        products_[i]->setId(static_cast<int>(i) + 1);
    }
}

std::vector<const Product*> Inventory::collectPointers() const {
    std::vector<const Product*> ptrs;
    ptrs.reserve(products_.size());
    for (const auto& product : products_) {
        ptrs.push_back(product.get());
    }
    return ptrs;
}

void Inventory::printTable(const std::vector<const Product*>& items,
                           bool showCost,
                           bool showSold) const {
    std::string border = "+------+--------------+--------+";
    if (showCost) {
        border += "----------+";
    }
    border += "----------+--------+";
    if (showSold) {
        border += "--------+";
    }
    border += "------------------------------+";

    std::cout << border << '\n';
    std::cout << "| 货号 | ";
    ConsoleUI::printText("品名", 12);
    std::cout << " | ";
    ConsoleUI::printText("类别", 6);
    if (showCost) {
        std::cout << " | 进价    ";
    }
    std::cout << " | 售价     | 库存   |";
    if (showSold) {
        std::cout << " 已售   |";
    }
    std::cout << ' ';
    ConsoleUI::printText("特性/优惠", 28);
    std::cout << " |\n" << border << '\n';

    std::cout << std::fixed << std::setprecision(2);
    for (const Product* item : items) {
        std::cout << "| " << std::left << std::setw(4) << item->getId() << " | ";
        ConsoleUI::printText(item->getName(), 12);
        std::cout << " | ";
        ConsoleUI::printText(item->getCategory(), 6);
        if (showCost) {
            std::cout << " | " << std::left << std::setw(8) << item->getCostPrice();
        }
        std::cout << " | " << std::left << std::setw(8) << item->getSellPrice()
                  << " | " << std::left << std::setw(6) << item->getStock() << " |";
        if (showSold) {
            std::cout << ' ' << std::left << std::setw(6) << item->getSold() << " |";
        }
        std::cout << ' ';
        ConsoleUI::printText(item->getExtraInfo(), 28);
        std::cout << " |\n";
    }
    std::cout << border << '\n';
    std::cout << std::right;
}

void Inventory::interactiveAdd() {
    std::cout << "\n===== 建立库存信息 =====\n";
    std::cout << "输入商品名为0时停止添加。\n";
    while (true) {
        std::string name = ConsoleUI::inputString("\n请输入品名：", false);
        if (name == "0") {
            break;
        }
        if (name.find(' ') != std::string::npos) {
            std::cout << "品名不能包含空格，请重新输入。\n";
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
            int shelfLife = ConsoleUI::inputInt("请输入保质期天数：", 1, 36500);
            char nearCh = ConsoleUI::inputChar("是否临期(8折)? (y/n)：", true);
            bool nearExpiry = (nearCh == 'y' || nearCh == 'Y');
            products_.push_back(std::make_unique<FoodProduct>(
                id, name, costPrice, sellPrice, stock, 0, shelfLife, nearExpiry));
        } else if (catChoice == 2) {
            int shelfLife = ConsoleUI::inputInt("请输入保质期天数：", 1, 36500);
            int volumeMl = ConsoleUI::inputInt("请输入容量(ml)：", 1, 100000);
            products_.push_back(std::make_unique<BeverageProduct>(
                id, name, costPrice, sellPrice, stock, 0, shelfLife, volumeMl));
        } else {
            std::string spec = ConsoleUI::inputString("请输入规格/材质：", false);
            if (spec.find(' ') != std::string::npos) {
                spec = "标准";
            }
            products_.push_back(std::make_unique<DailyProduct>(
                id, name, costPrice, sellPrice, stock, 0, spec));
        }
        std::cout << "添加成功！\n";
    }
}

void Inventory::showAdminProducts(bool askSort) {
    if (warnIfEmpty()) {
        return;
    }
    if (askSort) {
        sort(chooseSortMode());
    }
    printTable(collectPointers(), true, false);
}

void Inventory::showUserProducts(bool askSort) {
    if (warnIfEmpty()) {
        return;
    }
    if (askSort) {
        sort(chooseSortMode());
    }
    printTable(collectPointers(), false, false);
}

void Inventory::interactiveQuery(bool showCost) const {
    if (warnIfEmpty()) {
        return;
    }
    std::cout << "1.按货号查询\n";
    std::cout << "2.按品名查询\n";
    int choice = ConsoleUI::inputInt("请选择查询方式：");
    if (choice == 1) {
        int id = ConsoleUI::inputInt("请输入商品货号：");
        const Product* item = findById(id);
        if (item == nullptr) {
            std::cout << "货号不存在！\n";
            return;
        }
        printTable({item}, showCost, false);
    } else if (choice == 2) {
        std::string name = ConsoleUI::inputString("请输入商品品名：", false);
        auto matches = findByName(name);
        if (matches.empty()) {
            std::cout << "未找到该商品！\n";
            return;
        }
        printTable(matches, showCost, false);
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
    double stockCost = 0.0;
    double stockValue = 0.0;
    double salesMoney = 0.0;
    double profit = 0.0;

    std::cout << "\n========== 销售统计 ==========\n";
    printTable(collectPointers(), true, true);

    for (const auto& item : products_) {
        stockCost += item->getStockCost();
        stockValue += item->getStockValue();
        salesMoney += item->getSalesRevenue();
        profit += item->getProfit();
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "库存总成本：" << stockCost << " 元\n";
    std::cout << "库存总价值：" << stockValue << " 元\n";
    std::cout << "已实现销售额：" << salesMoney << " 元\n";
    std::cout << "已实现利润：" << profit << " 元\n";
}

} // namespace supermarket
