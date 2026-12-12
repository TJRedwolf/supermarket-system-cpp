#ifndef INVENTORY_H
#define INVENTORY_H

#include "Product.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace supermarket {

enum class SortMode { ById = 1, ByPriceAsc = 2, ByPriceDesc = 3, BySoldDesc = 4, ByStockAsc = 5 };

/// 库存管理类：基于 std::vector<std::unique_ptr<Product>> 管理多态商品与 inventory.txt 持久化。
/// 只负责数据的增删改查、统计与表格输出，不读取键盘输入（交互流程在 SupermarketApp 中）。
class Inventory {
public:
    static constexpr int kDefaultLowStockThreshold = 15;

    explicit Inventory(std::string filePath = "inventory.txt");

    void load();
    void save() const;
    bool empty() const noexcept { return products_.empty(); }
    std::size_t size() const noexcept { return products_.size(); }

    // 函数重载：按货号 / 关键字查找
    Product* findProduct(int id);
    const Product* findProduct(int id) const;
    std::vector<const Product*> findProduct(const std::string& keyword) const;

    // 增删与购买
    int nextId() const noexcept;
    void addProduct(std::unique_ptr<Product> product);
    bool removeProductById(int id);
    void purchaseProduct(int id, int quantity);

    // STL 算法排序、统计与低库存预警
    std::vector<const Product*> sortedProducts(SortMode mode) const;
    std::size_t countLowStock(int threshold = kDefaultLowStockThreshold) const;
    std::vector<const Product*> getLowStockProducts(int threshold = kDefaultLowStockThreshold) const;
    double getTotalStockCost() const;
    double getTotalStockValue() const;
    double getTotalSalesRevenue() const;
    double getTotalProfit() const;

    // 表格输出（函数重载：全部商品 / 指定类别）
    void listProducts(bool showCost) const;
    void listProducts(const std::string& category, bool showCost) const;
    static void printTable(const std::vector<const Product*>& items, bool showCost, bool showSold = false);
    void showSalesReport() const;

private:
    std::vector<const Product*> collectPointers() const;
    static bool compareByMode(const Product* a, const Product* b, SortMode mode);

    std::vector<std::unique_ptr<Product>> products_;
    std::string filePath_;
};

} // namespace supermarket

#endif // INVENTORY_H
