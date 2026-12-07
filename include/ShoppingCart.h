#ifndef SHOPPING_CART_H
#define SHOPPING_CART_H

#include "CartItem.h"

#include <cstddef>
#include <list>
#include <string>

namespace supermarket {

/**
 * @brief 购物车管理类：基于 std::list<CartItem> 维护当前用户购物车，支持 += / -= 与 cart.txt 持久化
 */
class ShoppingCart {
public:
    explicit ShoppingCart(std::string filePath = "cart.txt");

    void setOwner(const std::string& username);
    const std::string& getOwner() const { return ownerUsername_; }
    const std::string& getFilePath() const { return filePath_; }

    /**
     * @brief 从 cart.txt 加载指定用户的购物车数据，自动合并相同货号商品
     */
    void load(const std::string& username);

    /**
     * @brief 保存当前用户购物车到 cart.txt，同时完整保留其他用户的购物车记录
     * @throws FileIOException 无法打开或写入 cart.txt 时抛出
     */
    void save() const;

    /**
     * @brief 向购物车添加商品，若已存在则累加数量
     * @param availableStock >= 0 时校验购物车累计数量不超过可用库存
     * @throws InvalidInputException 数量 <= 0、单价 < 0 或品名为空时抛出
     * @throws InsufficientStockException 超出可用库存时抛出
     */
    void addItem(int productId,
                 const std::string& productName,
                 double unitPrice,
                 int quantity,
                 int availableStock = -1);

    /**
     * @brief 按商品货号移除条目，成功移除返回 true
     */
    bool removeItemByProductId(int productId);

    /**
     * @brief 按 1-based 显示序号移除条目
     * @throws InvalidInputException 序号越界时抛出
     */
    void removeItemByIndex(std::size_t oneBasedIndex);

    /**
     * @brief 按 1-based 显示序号修改商品数量
     * @throws InvalidInputException 序号越界或新数量 <= 0 时抛出
     * @throws InsufficientStockException 超出可用库存时抛出
     */
    void updateQuantityByIndex(std::size_t oneBasedIndex,
                               int newQuantity,
                               int availableStock = -1);

    /**
     * @brief 按商品货号修改数量
     * @return 找到并更新返回 true，否则返回 false
     * @throws InvalidInputException 新数量 <= 0 时抛出
     * @throws InsufficientStockException 超出可用库存时抛出
     */
    bool updateQuantityByProductId(int productId,
                                   int newQuantity,
                                   int availableStock = -1);

    /**
     * @brief 使用最新库存品名与售价同步指定货号的购物车条目，若有变更返回 true
     */
    bool syncItemInfo(int productId, const std::string& productName, double unitPrice);

    /**
     * @brief 加入或合并一条购物车条目
     * @throws InvalidInputException 数量 <= 0、单价 < 0 或品名为空时抛出
     */
    ShoppingCart& operator+=(const CartItem& item);

    /**
     * @brief 按 item.getQuantity() 扣减对应货号数量（扣减后 <= 0 则移除该条目）
     */
    ShoppingCart& operator-=(const CartItem& item);

    /**
     * @brief 移除指定货号的全部数量
     */
    ShoppingCart& operator-=(int productId);

    void clear();

    bool isEmpty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }
    int getItemQuantity(int productId) const;
    int getTotalQuantity() const;
    double getTotalAmount() const;

    const std::list<CartItem>& getItems() const { return items_; }
    const CartItem& getItemAt(std::size_t oneBasedIndex) const;

    /**
     * @brief 使用 Unicode 盒线表格展示当前购物车明细
     */
    void display(const std::string& title = "购物车") const;

private:
    std::list<CartItem>::iterator findByProductId(int productId);
    std::list<CartItem>::const_iterator findByProductId(int productId) const;
    std::list<CartItem>::iterator findByIndex(std::size_t oneBasedIndex);
    std::list<CartItem>::const_iterator findByIndex(std::size_t oneBasedIndex) const;

    std::list<CartItem> items_;
    std::string ownerUsername_;
    std::string filePath_;
};

} // namespace supermarket

#endif // SHOPPING_CART_H
