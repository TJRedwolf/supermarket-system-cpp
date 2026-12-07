#ifndef ORDER_H
#define ORDER_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief Snapshot of a single purchased item inside a completed order.
 */
struct OrderItem {
    int productId = 0;
    std::string productName;
    std::string category = "其他";
    double unitPrice = 0.0;
    int quantity = 0;
    double lineTotal = 0.0;
};

/**
 * @brief Revenue breakdown for a product category across all orders.
 */
struct CategoryRevenueStat {
    std::string category;
    double revenue = 0.0;
    double percentage = 0.0;
};

/**
 * @brief Represents a completed checkout order with receipt formatting.
 */
class Order {
public:
    Order() = default;

    Order(std::string orderId,
          std::string timestamp,
          std::string username,
          std::vector<OrderItem> items,
          double originalTotal,
          double finalTotal);

    const std::string& getOrderId() const { return orderId_; }
    const std::string& getTimestamp() const { return timestamp_; }
    const std::string& getUsername() const { return username_; }
    const std::vector<OrderItem>& getItems() const { return items_; }
    double getOriginalTotal() const { return originalTotal_; }
    double getFinalTotal() const { return finalTotal_; }
    double getSavedAmount() const { return savedAmount_; }
    int getTotalQuantity() const;

    /**
     * @brief Prints a formatted shopping receipt to std::cout.
     */
    void printReceipt() const;

private:
    std::string orderId_;
    std::string timestamp_;
    std::string username_;
    std::vector<OrderItem> items_;
    double originalTotal_ = 0.0;
    double finalTotal_ = 0.0;
    double savedAmount_ = 0.0;
};

/**
 * @brief Manages order creation, persistence (orders.txt), queries, and revenue analytics.
 */
class OrderManager {
public:
    explicit OrderManager(std::string filePath = "orders.txt");

    /**
     * @brief Loads all historical orders from orders.txt. Missing file is treated as empty.
     */
    void load();

    /**
     * @brief Rewrites all orders to orders.txt.
     * @throws FileIOException if the file cannot be opened or written.
     */
    void save() const;

    /**
     * @brief Creates a new order, appends it to memory and orders.txt, and returns it.
     * @throws InvalidInputException if username/items are empty or totals are negative.
     * @throws FileIOException if persistence fails.
     */
    Order createOrder(const std::string& username,
                      std::vector<OrderItem> items,
                      double originalTotal,
                      double finalTotal);

    /**
     * @brief Appends an already-constructed order and persists it.
     */
    void appendOrder(const Order& order);

    std::vector<Order> getOrdersByUser(const std::string& username) const;
    const std::vector<Order>& getAllOrders() const { return orders_; }
    std::size_t getOrderCount() const { return orders_.size(); }

    double getTotalRevenue() const;
    double getTotalOriginalRevenue() const;
    double getTotalSaved() const;

    /**
     * @brief Computes revenue and percentage share per product category.
     * Always includes 食品, 饮品, 日用品 (and 其他 if present).
     */
    std::vector<CategoryRevenueStat> getCategoryRevenueStats() const;

    /**
     * @brief Displays all historical orders for a specific user.
     */
    void printUserOrderHistory(const std::string& username) const;

    /**
     * @brief Displays store-wide order revenue and category breakdown report.
     */
    void printRevenueReport() const;

    static std::string currentTimestamp();

private:
    std::string generateOrderId() const;
    static void writeOrderBlock(std::ostream& os, const Order& order);

    std::string filePath_;
    std::vector<Order> orders_;
};

} // namespace supermarket

#endif // ORDER_H
