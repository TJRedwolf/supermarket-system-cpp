#ifndef PRODUCT_TYPES_H
#define PRODUCT_TYPES_H

#include "Product.h"

#include <memory>
#include <string>

namespace supermarket {

/**
 * @brief Level-2 abstract base for consumable products with a shelf life.
 */
class ConsumableProduct : public Product {
public:
    ConsumableProduct() = default;
    ConsumableProduct(int id,
                      const std::string& name,
                      double costPrice,
                      double sellPrice,
                      int stock,
                      int sold,
                      int shelfLifeDays);

    ~ConsumableProduct() override = default;

    int getShelfLifeDays() const noexcept { return shelfLifeDays_; }
    void setShelfLifeDays(int days);

private:
    int shelfLifeDays_ = 180;
};

/**
 * @brief Level-2 concrete class for daily-use non-consumable products.
 */
class DailyProduct : public Product {
public:
    DailyProduct() = default;
    DailyProduct(int id,
                 const std::string& name,
                 double costPrice,
                 double sellPrice,
                 int stock,
                 int sold = 0,
                 std::string spec = "标准");

    ~DailyProduct() override = default;

    const std::string& getSpec() const noexcept { return spec_; }
    void setSpec(const std::string& spec);

    std::string getCategory() const override { return "日用品"; }
    std::string getTypeCode() const override { return "DAILY"; }
    double calcSalePrice(int qty) const override;
    std::string getExtraInfo() const override;
    std::string serialize() const override;
    std::unique_ptr<Product> clone() const override;

private:
    std::string spec_ = "标准";
};

/**
 * @brief Level-3 concrete class for food items (auto 20% off when near expiry).
 */
class FoodProduct : public ConsumableProduct {
public:
    FoodProduct() = default;
    FoodProduct(int id,
                const std::string& name,
                double costPrice,
                double sellPrice,
                int stock,
                int sold = 0,
                int shelfLifeDays = 180,
                bool isNearExpiry = false);

    ~FoodProduct() override = default;

    bool isNearExpiry() const noexcept { return isNearExpiry_; }
    void setNearExpiry(bool nearExpiry) noexcept { isNearExpiry_ = nearExpiry; }

    std::string getCategory() const override { return "食品"; }
    std::string getTypeCode() const override { return "FOOD"; }
    double calcSalePrice(int qty) const override;
    std::string getExtraInfo() const override;
    std::string serialize() const override;
    std::unique_ptr<Product> clone() const override;

private:
    bool isNearExpiry_ = false;
};

/**
 * @brief Level-3 concrete class for beverages (10% off when buying >= 5 units).
 */
class BeverageProduct : public ConsumableProduct {
public:
    BeverageProduct() = default;
    BeverageProduct(int id,
                    const std::string& name,
                    double costPrice,
                    double sellPrice,
                    int stock,
                    int sold = 0,
                    int shelfLifeDays = 365,
                    int volumeMl = 500);

    ~BeverageProduct() override = default;

    int getVolumeMl() const noexcept { return volumeMl_; }
    void setVolumeMl(int volumeMl);

    std::string getCategory() const override { return "饮品"; }
    std::string getTypeCode() const override { return "BEV"; }
    double calcSalePrice(int qty) const override;
    std::string getExtraInfo() const override;
    std::string serialize() const override;
    std::unique_ptr<Product> clone() const override;

private:
    int volumeMl_ = 500;
};

/**
 * @brief Factory function to deserialize a product line (supports legacy 6-column format).
 */
std::unique_ptr<Product> createProductFromLine(const std::string& line);

} // namespace supermarket

#endif // PRODUCT_TYPES_H
