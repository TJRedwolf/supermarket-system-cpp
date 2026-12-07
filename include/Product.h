#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>

namespace supermarket {

/**
 * @brief Represents a product item in the supermarket inventory.
 */
class Product {
public:
    Product() = default;
    Product(int id,
            const std::string& name,
            double costPrice,
            double sellPrice,
            int stock,
            int sold = 0);

    virtual ~Product() = default;

    // Getters
    int getId() const noexcept { return id_; }
    const std::string& getName() const noexcept { return name_; }
    double getCostPrice() const noexcept { return costPrice_; }
    double getSellPrice() const noexcept { return sellPrice_; }
    int getStock() const noexcept { return stock_; }
    int getSold() const noexcept { return sold_; }

    // Setters with validation (throw InvalidInputException on invalid values)
    void setId(int id);
    void setName(const std::string& name);
    void setCostPrice(double costPrice);
    void setSellPrice(double sellPrice);
    void setStock(int stock);
    void setSold(int sold);

    // Inventory operations
    void restock(int amount);
    void deductStock(int amount);
    void restoreStock(int amount);

    // Financial calculations
    double getStockCost() const noexcept;
    double getStockValue() const noexcept;
    double getSalesRevenue() const noexcept;
    double getProfit() const noexcept;

    // Persistence helpers (compatible with legacy inventory.txt format)
    std::string serialize() const;
    static Product deserialize(const std::string& line);

private:
    int id_ = 0;
    std::string name_;
    double costPrice_ = 0.0;
    double sellPrice_ = 0.0;
    int stock_ = 0;
    int sold_ = 0;
};

} // namespace supermarket

#endif // PRODUCT_H
