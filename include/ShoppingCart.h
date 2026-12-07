#ifndef SHOPPING_CART_H
#define SHOPPING_CART_H

#include "CartItem.h"

#include <cstddef>
#include <list>
#include <string>

namespace supermarket {

/**
 * @brief Manages a user's shopping cart backed by std::list<CartItem> and cart.txt.
 */
class ShoppingCart {
public:
    explicit ShoppingCart(std::string filePath = "cart.txt");

    void setOwner(const std::string& username);
    const std::string& getOwner() const { return ownerUsername_; }
    const std::string& getFilePath() const { return filePath_; }

    /**
     * @brief Loads cart items for the given user from cart.txt, merging duplicate IDs.
     */
    void load(const std::string& username);

    /**
     * @brief Saves the current user's cart items to cart.txt while preserving other users' records.
     * @throws FileIOException if cart.txt cannot be opened for writing.
     */
    void save() const;

    /**
     * @brief Adds a product to the cart or increases quantity if already present.
     * @param availableStock If >= 0, enforces total cart quantity <= availableStock.
     * @throws InvalidInputException if quantity <= 0 or unitPrice < 0 or productName is empty.
     * @throws InsufficientStockException if availableStock >= 0 and total quantity exceeds it.
     */
    void addItem(int productId,
                 const std::string& productName,
                 double unitPrice,
                 int quantity,
                 int availableStock = -1);

    /**
     * @brief Removes an item by product ID. Returns true if found and removed.
     */
    bool removeItemByProductId(int productId);

    /**
     * @brief Removes an item by 1-based display index.
     * @throws InvalidInputException if index is out of range.
     */
    void removeItemByIndex(std::size_t oneBasedIndex);

    /**
     * @brief Updates quantity of an item identified by 1-based display index.
     * @throws InvalidInputException if index is out of range or newQuantity <= 0.
     * @throws InsufficientStockException if availableStock >= 0 and newQuantity > availableStock.
     */
    void updateQuantityByIndex(std::size_t oneBasedIndex,
                               int newQuantity,
                               int availableStock = -1);

    /**
     * @brief Updates quantity of an item identified by product ID.
     * @return true if item was found, false otherwise.
     * @throws InvalidInputException if newQuantity <= 0.
     * @throws InsufficientStockException if availableStock >= 0 and newQuantity > availableStock.
     */
    bool updateQuantityByProductId(int productId,
                                   int newQuantity,
                                   int availableStock = -1);

    /**
     * @brief Adds or merges a CartItem into the cart.
     * @throws InvalidInputException if quantity <= 0, unitPrice < 0, or productName is empty.
     */
    ShoppingCart& operator+=(const CartItem& item);

    /**
     * @brief Deducts item.getQuantity() from matching productId (removes if <= 0 remaining).
     */
    ShoppingCart& operator-=(const CartItem& item);

    /**
     * @brief Removes all quantities of the item with the given productId.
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
     * @brief Displays the cart contents as a formatted UTF-8 aligned table.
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
