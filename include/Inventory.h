#ifndef INVENTORY_H
#define INVENTORY_H

#include "Product.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief Sorting modes supported when listing inventory products.
 */
enum class SortMode {
    ById = 1,
    ByPriceAsc = 2,
    ByPriceDesc = 3,
    BySoldDesc = 4,
    ByStockAsc = 5
};

/**
 * @brief Manages the collection of polymorphic products and persistence to inventory.txt.
 */
class Inventory {
public:
    explicit Inventory(std::string filePath = "inventory.txt");

    // Persistence (backward-compatible with legacy inventory.txt)
    void load();
    void save() const;

    const std::string& getFilePath() const noexcept { return filePath_; }
    void setFilePath(std::string filePath) { filePath_ = std::move(filePath); }

    // Core data access & mutations
    bool empty() const noexcept { return products_.empty(); }
    std::size_t size() const noexcept { return products_.size(); }
    const std::vector<std::unique_ptr<Product>>& getAll() const noexcept { return products_; }

    Product* findById(int id);
    const Product* findById(int id) const;
    std::vector<const Product*> findByName(const std::string& name) const;

    // Function overloads (Wave 3)
    Product* findProduct(int id);
    const Product* findProduct(int id) const;
    std::vector<const Product*> findProduct(const std::string& keyword) const;

    void listProducts(bool showCost = false) const;
    void listProducts(const std::string& category, bool showCost = false) const;

    // STL statistics & low-stock helpers (Wave 3)
    std::size_t countLowStock(int threshold = 10) const;
    std::vector<const Product*> getLowStockProducts(int threshold = 10) const;
    double getTotalStockCost() const;
    double getTotalStockValue() const;
    double getTotalSalesRevenue() const;
    double getTotalProfit() const;

    int nextId() const noexcept;
    void addProduct(std::unique_ptr<Product> product);
    bool removeProductById(int id);
    void sort(SortMode mode);

    /**
     * @brief Deducts stock and returns the polymorphic sale price for the given quantity.
     */
    double purchaseProduct(int id, int quantity);

    // Interactive console workflows
    void interactiveAdd();
    void showAdminProducts(bool askSort = true);
    void showUserProducts(bool askSort = true);
    void interactiveQueryAdmin() const;
    void interactiveQueryUser() const;
    void interactiveModify();
    void interactiveDelete();
    void showSalesReport() const;

private:
    std::vector<std::unique_ptr<Product>> products_;
    std::string filePath_;

    bool warnIfEmpty() const;
    SortMode chooseSortMode() const;
    void resetIds();
    std::vector<const Product*> collectPointers() const;
    void printTable(const std::vector<const Product*>& items,
                    bool showCost,
                    bool showSold) const;
    void interactiveQuery(bool showCost) const;
};

} // namespace supermarket

#endif // INVENTORY_H
