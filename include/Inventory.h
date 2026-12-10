#ifndef INVENTORY_H
#define INVENTORY_H

#include "Product.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief 库存商品排序维度枚举（配合 std::sort 使用）。
 */
enum class SortMode {
    ById = 1,        // 按货号升序（默认）
    ByPriceAsc = 2,  // 按售价升序
    ByPriceDesc = 3, // 按售价降序
    BySoldDesc = 4,  // 按销量降序
    ByStockAsc = 5   // 按库存升序
};

/**
 * @brief 库存管理类：基于 std::vector<std::unique_ptr<Product>> 管理多态商品与文件持久化。
 */
class Inventory {
public:
    static constexpr int kDefaultLowStockThreshold = 15;

    explicit Inventory(std::string filePath = "inventory.txt");

    void load();
    void save() const;

    bool empty() const noexcept { return products_.empty(); }
    std::size_t size() const noexcept { return products_.size(); }

    // --- 函数重载（按货号/关键字查找；全部/按类别展示） ---
    Product* findProduct(int id);
    const Product* findProduct(int id) const;
    std::vector<const Product*> findProduct(const std::string& keyword) const;

    void listProducts(bool showCost = false) const;
    void listProducts(const std::string& category, bool showCost = false) const;

    // --- STL 算法统计与低库存预警（count_if / filterItems / accumulate） ---
    std::size_t countLowStock(int threshold = kDefaultLowStockThreshold) const;
    std::vector<const Product*> getLowStockProducts(int threshold = kDefaultLowStockThreshold) const;
    double getTotalStockCost() const;
    double getTotalStockValue() const;
    double getTotalSalesRevenue() const;
    double getTotalProfit() const;

    int nextId() const noexcept;
    bool removeProductById(int id);
    double purchaseProduct(int id, int quantity);

    // --- 交互式终端管理流程 ---
    void interactiveAdd();
    void showAdminProducts(bool askSort = true) const;
    void showUserProducts(bool askSort = true) const;
    void interactiveQuery(bool showCost) const;
    void interactiveModify();
    void interactiveDelete();
    void showSalesReport() const;

private:
    std::vector<std::unique_ptr<Product>> products_;
    std::string filePath_;

    bool warnIfEmpty() const;
    SortMode chooseSortMode() const;
    static bool compareByMode(const Product* a, const Product* b, SortMode mode);
    std::vector<const Product*> collectPointers() const;
    std::vector<const Product*> sortedPointers(SortMode mode) const;
    void printTable(const std::vector<const Product*>& items, bool showCost, bool showSold) const;
    void displayPagedProducts(const std::vector<const Product*>& items,
                              bool showCost,
                              const std::string& title) const;
};

} // namespace supermarket

#endif // INVENTORY_H
