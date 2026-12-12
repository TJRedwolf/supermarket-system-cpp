#ifndef PRODUCT_TYPES_H
#define PRODUCT_TYPES_H

#include "Product.h"

#include <memory>
#include <string>

namespace supermarket {

/// 第 2 层抽象基类：易耗品，增加保质期天数属性
class ConsumableProduct : public Product {
public:
    ConsumableProduct() = default;
    ConsumableProduct(int id, const std::string& name, double costPrice, double sellPrice,
                      int stock, int sold, int shelfLifeDays);
    ~ConsumableProduct() override = default;

    int getShelfLifeDays() const noexcept { return shelfLifeDays_; }
    void setShelfLifeDays(int days);

private:
    int shelfLifeDays_ = 180;
};

/// 第 2 层具体类：日用品，增加规格/材质属性
class DailyProduct : public Product {
public:
    DailyProduct() = default;
    DailyProduct(int id, const std::string& name, double costPrice, double sellPrice,
                 int stock, int sold = 0, std::string spec = "标准");
    ~DailyProduct() override = default;

    const std::string& getSpec() const noexcept { return spec_; }
    void setSpec(const std::string& spec);

    std::string getCategory() const override { return "日用品"; }
    std::string getTypeCode() const override { return "DAILY"; }
    double calcSalePrice(int qty) const override;
    std::string getExtraInfo() const override { return "规格:" + spec_; }
    std::string serialize() const override { return serializeBase() + " " + spec_; }
    std::unique_ptr<Product> clone() const override { return std::make_unique<DailyProduct>(*this); }

private:
    std::string spec_ = "标准";
};

/// 第 3 层具体类：食品（继承自 ConsumableProduct），临期自动 8 折
class FoodProduct : public ConsumableProduct {
public:
    FoodProduct() = default;
    FoodProduct(int id, const std::string& name, double costPrice, double sellPrice,
                int stock, int sold = 0, int shelfLifeDays = 180, bool isNearExpiry = false);
    ~FoodProduct() override = default;

    bool isNearExpiry() const noexcept { return isNearExpiry_; }
    void setNearExpiry(bool nearExpiry) noexcept { isNearExpiry_ = nearExpiry; }

    std::string getCategory() const override { return "食品"; }
    std::string getTypeCode() const override { return "FOOD"; }
    double calcSalePrice(int qty) const override;
    std::string getExtraInfo() const override;
    std::string serialize() const override;
    std::unique_ptr<Product> clone() const override { return std::make_unique<FoodProduct>(*this); }

private:
    bool isNearExpiry_ = false;
};

/// 第 3 层具体类：饮品（继承自 ConsumableProduct），满 5 件 9 折
class BeverageProduct : public ConsumableProduct {
public:
    BeverageProduct() = default;
    BeverageProduct(int id, const std::string& name, double costPrice, double sellPrice,
                    int stock, int sold = 0, int shelfLifeDays = 365, int volumeMl = 500);
    ~BeverageProduct() override = default;

    int getVolumeMl() const noexcept { return volumeMl_; }
    void setVolumeMl(int volumeMl);

    std::string getCategory() const override { return "饮品"; }
    std::string getTypeCode() const override { return "BEV"; }
    double calcSalePrice(int qty) const override;
    std::string getExtraInfo() const override;
    std::string serialize() const override;
    std::unique_ptr<Product> clone() const override { return std::make_unique<BeverageProduct>(*this); }

private:
    int volumeMl_ = 500;
};

/// 工厂反序列化函数：按 inventory.txt 一行中的类型标识（FOOD / BEV / DAILY）创建对应子类对象
std::unique_ptr<Product> createProductFromLine(const std::string& line);

} // namespace supermarket

#endif // PRODUCT_TYPES_H
