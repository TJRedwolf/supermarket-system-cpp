#ifndef CART_ITEM_H
#define CART_ITEM_H

#include <iomanip>
#include <ostream>
#include <string>
#include <utility>

namespace supermarket {

/**
 * @brief Represents a single line item in a user's shopping cart.
 */
class CartItem {
public:
    CartItem() = default;

    CartItem(int productId,
             std::string productName,
             double unitPrice,
             int quantity)
        : productId_(productId),
          productName_(std::move(productName)),
          unitPrice_(unitPrice),
          quantity_(quantity) {}

    int getProductId() const { return productId_; }
    const std::string& getProductName() const { return productName_; }
    double getUnitPrice() const { return unitPrice_; }
    int getQuantity() const { return quantity_; }

    void setProductName(const std::string& name) { productName_ = name; }
    void setUnitPrice(double price) { unitPrice_ = price; }
    void setQuantity(int quantity) { quantity_ = quantity; }
    void addQuantity(int delta) { quantity_ += delta; }

    double getSubtotal() const { return unitPrice_ * static_cast<double>(quantity_); }

    bool operator==(const CartItem& other) const {
        return productId_ == other.productId_;
    }

    bool operator!=(const CartItem& other) const {
        return !(*this == other);
    }

    friend std::ostream& operator<<(std::ostream& os, const CartItem& item) {
        const auto oldFlags = os.flags();
        const auto oldPrec = os.precision();
        os << std::fixed << std::setprecision(2)
           << "[货号:" << item.productId_ << "] " << item.productName_
           << " x " << item.quantity_
           << " (单价: " << item.unitPrice_
           << ", 小计: " << item.getSubtotal() << ")";
        os.flags(oldFlags);
        os.precision(oldPrec);
        return os;
    }

private:
    int productId_ = 0;
    std::string productName_;
    double unitPrice_ = 0.0;
    int quantity_ = 0;
};

} // namespace supermarket

#endif // CART_ITEM_H
