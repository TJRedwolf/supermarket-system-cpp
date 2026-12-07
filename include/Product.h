#ifndef PRODUCT_H
#define PRODUCT_H

#include <iosfwd>
#include <memory>
#include <string>

namespace supermarket {

/**
 * @brief 商品抽象基类（三层继承体系第 1 层）。
 *
 * 封装所有商品的通用属性（货号、品名、进价、售价、库存、已售）与基础财务计算，
 * 并通过纯虚函数为不同品类提供多态的分类标识、计价策略与持久化接口。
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

    // --- 纯虚多态接口（由派生类实现差异化逻辑） ---
    virtual std::string getCategory() const = 0;       // 商品类别中文名
    virtual std::string getTypeCode() const = 0;       // 持久化类型标识（FOOD/BEV/DAILY）
    virtual double calcSalePrice(int qty) const = 0;   // 多态计价：按数量计算折后总价
    virtual std::string getExtraInfo() const = 0;      // 格式化输出品类特性与优惠说明
    virtual std::string serialize() const = 0;         // 序列化为单行文本用于落盘
    virtual std::unique_ptr<Product> clone() const = 0;// 多态深拷贝

    // --- 基础属性访问器 ---
    int getId() const noexcept { return id_; }
    const std::string& getName() const noexcept { return name_; }
    double getCostPrice() const noexcept { return costPrice_; }
    double getSellPrice() const noexcept { return sellPrice_; }
    int getStock() const noexcept { return stock_; }
    int getSold() const noexcept { return sold_; }

    // --- 属性修改器（内置合法性校验，非法值抛出 InvalidInputException） ---
    void setId(int id);
    void setName(const std::string& name);
    void setCostPrice(double costPrice);
    void setSellPrice(double sellPrice);
    void setStock(int stock);
    void setSold(int sold);

    // --- 库存变更操作（补货、扣减与回滚） ---
    void restock(int amount);
    void deductStock(int amount);
    void restoreStock(int amount);

    // --- 财务统计计算 ---
    double getStockCost() const noexcept;
    double getStockValue() const noexcept;
    double getSalesRevenue() const noexcept;
    double getProfit() const noexcept;

    // --- 运算符重载（按货号比较与格式化流输出） ---
    bool operator==(const Product& other) const noexcept;
    bool operator<(const Product& other) const noexcept;
    friend std::ostream& operator<<(std::ostream& os, const Product& product);

protected:
    // 序列化前 6 个通用字段，供子类拼接各自扩展字段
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
