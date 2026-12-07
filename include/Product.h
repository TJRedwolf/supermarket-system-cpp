#ifndef PRODUCT_H
#define PRODUCT_H

#include <iosfwd>
#include <memory>
#include <string>

namespace supermarket {

/**
 * @brief Abstract base class representing a product in the supermarket inventory.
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

    // Pure virtual polymorphic interface (Wave 2)
    virtual std::string getCategory() const = 0;
    virtual std::string getTypeCode() const = 0;
    virtual double calcSalePrice(int qty) const = 0;
    virtual std::string getExtraInfo() const = 0;
    virtual std::string serialize() const = 0;
    virtual std::unique_ptr<Product> clone() const = 0;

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

    // Operator overloads (Wave 3)
    bool operator==(const Product& other) const noexcept;
    bool operator<(const Product& other) const noexcept;
    friend std::ostream& operator<<(std::ostream& os, const Product& product);

protected:
    std::string serializeBase() const;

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
