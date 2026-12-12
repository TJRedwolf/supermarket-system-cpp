#ifndef SHOPPING_CART_H
#define SHOPPING_CART_H

#include "CartItem.h"

#include <cstddef>
#include <list>
#include <string>

namespace supermarket {

/// 购物车管理类：基于 std::list<CartItem> 维护当前用户购物车，支持 += / -= 与 cart.txt 持久化
class ShoppingCart {
public:
    explicit ShoppingCart(std::string filePath = "cart.txt");

    void load(const std::string& username);
    void save() const;

    void removeItemByIndex(std::size_t oneBasedIndex);
    void updateQuantityByIndex(std::size_t oneBasedIndex, int newQuantity);
    bool syncItemInfo(int productId, const std::string& productName, double unitPrice);

    ShoppingCart& operator+=(const CartItem& item);   // 加购：同货号则累加数量
    ShoppingCart& operator-=(int productId);           // 按货号整条移除

    void clear() { items_.clear(); }
    bool isEmpty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }
    int getItemQuantity(int productId) const;
    double getTotalAmount() const;
    const std::list<CartItem>& getItems() const { return items_; }
    const CartItem& getItemAt(std::size_t oneBasedIndex) const { return *findByIndex(oneBasedIndex); }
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
