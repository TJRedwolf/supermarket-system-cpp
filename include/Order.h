#ifndef ORDER_H
#define ORDER_H

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

namespace supermarket {

struct OrderItem {
    int productId = 0;
    std::string productName;
    std::string category = "其他";
    double unitPrice = 0.0;
    int quantity = 0;
    double lineTotal = 0.0;
};

struct CategoryRevenueStat {
    std::string category;
    double revenue = 0.0;
    double percentage = 0.0;
};

/// 订单类：封装订单明细、原价/实付金额及购物小票打印
class Order {
public:
    Order() = default;
    Order(std::string orderId, std::string timestamp, std::string username,
          std::vector<OrderItem> items, double originalTotal, double finalTotal);

    const std::string& getOrderId() const { return orderId_; }
    const std::string& getTimestamp() const { return timestamp_; }
    const std::string& getUsername() const { return username_; }
    const std::vector<OrderItem>& getItems() const { return items_; }
    double getOriginalTotal() const { return originalTotal_; }
    double getFinalTotal() const { return finalTotal_; }
    double getSavedAmount() const { return savedAmount_; }
    int getTotalQuantity() const;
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

/// 订单管理器：负责 orders.txt 持久化、历史查询与分类营收统计
class OrderManager {
public:
    explicit OrderManager(std::string filePath = "orders.txt");

    void load();
    Order createOrder(const std::string& username, std::vector<OrderItem> items,
                      double originalTotal, double finalTotal);
    std::vector<Order> getOrdersByUser(const std::string& username) const;
    std::size_t getOrderCount() const { return orders_.size(); }

    double getTotalRevenue() const;
    double getTotalSaved() const;
    std::vector<CategoryRevenueStat> getCategoryRevenueStats() const;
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
