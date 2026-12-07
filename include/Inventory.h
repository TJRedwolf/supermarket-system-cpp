#ifndef INVENTORY_H
#define INVENTORY_H

#include "Product.h"

#include <cstddef>
#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief Sorting modes supported when listing inventory products.
 */
enum class SortMode {
    ById = 1,
    ByPriceAsc = 2
};

/**
 * @brief Manages the collection of products and persistence to inventory.txt.
 */
class Inventory {
public:
    explicit Inventory(std::string filePath = "inventory.txt");

    // Persistence (backward-compatible with inventory.txt)
    void load();
    void save() const;

    const std::string& getFilePath() const noexcept { return filePath_; }
    void setFilePath(std::string filePath) { filePath_ = std::move(filePath); }

    // Core data access & mutations
    bool empty() const noexcept { return products_.empty(); }
    std::size_t size() const noexcept { return products_.size(); }
    const std::vector<Product>& getAll() const noexcept { return products_; }

    Product* findById(int id);
    const Product* findById(int id) const;
    std::vector<const Product*> findByName(const std::string& name) const;

    int nextId() const noexcept;
    void addProduct(const Product& product);
    bool removeProductById(int id);
    void sort(SortMode mode);
    void purchaseProduct(int id, int quantity);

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
    std::vector<Product> products_;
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
