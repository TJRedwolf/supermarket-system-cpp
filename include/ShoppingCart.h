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

    void load(const std::string& username);
    void save() const;

    void addItem(int productId,
                 const std::string& productName,
                 double unitPrice,
                 int quantity,
                 int availableStock = -1);
    void removeItemByIndex(std::size_t oneBasedIndex);
    void updateQuantityByIndex(std::size_t oneBasedIndex,
                               int newQuantity,
                               int availableStock = -1);
    bool syncItemInfo(int productId, const std::string& productName, double unitPrice);

    ShoppingCart& operator+=(const CartItem& item);
    ShoppingCart& operator-=(const CartItem& item);
    ShoppingCart& operator-=(int productId);

    void clear();
    bool isEmpty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }
    int getItemQuantity(int productId) const;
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
