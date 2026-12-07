#ifndef PRODUCT_TYPES_H
#define PRODUCT_TYPES_H

#include "Product.h"

#include <memory>
#include <string>

namespace supermarket {

/**
 * @brief 第 2 层抽象基类：易耗品/快消品，增加保质期天数属性。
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
 * @brief 第 2 层具体类：日用品，增加规格/材质属性，按原价计费。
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
 * @brief 第 3 层具体类：食品类（继承自 ConsumableProduct），临期商品自动享 8 折优惠。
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
 * @brief 第 3 层具体类：饮品类（继承自 ConsumableProduct），单次购买满 5 件享 9 折优惠。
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
 * @brief 工厂反序列化函数：根据数据行构建对应商品子类实例。
 *
 * 向后兼容旧版 6 列格式的 inventory.txt（无类型标识时按商品名推断合理子类）。
 */
std::unique_ptr<Product> createProductFromLine(const std::string& line);

} // namespace supermarket

#endif // PRODUCT_TYPES_H
