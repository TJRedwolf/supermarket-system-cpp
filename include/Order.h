#ifndef ORDER_H
#define ORDER_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief 已完成订单中的单条商品明细快照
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
 * @brief 商品类别营收与占比统计项
 */
struct CategoryRevenueStat {
    std::string category;
    double revenue = 0.0;
    double percentage = 0.0;
};

/**
 * @brief 订单类：封装订单号、时间戳、用户、明细及优惠前后金额，支持打印购物小票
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
     * @brief 打印格式化购物小票到标准输出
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
 * @brief 订单管理器：负责订单生成、orders.txt 持久化读写、历史查询与分类营收统计
 */
class OrderManager {
public:
    explicit OrderManager(std::string filePath = "orders.txt");

    /**
     * @brief 从 orders.txt 加载全部历史订单；文件不存在时视为空
     */
    void load();

    /**
     * @brief 全量重写所有订单到 orders.txt
     * @throws FileIOException 文件无法打开或写入失败时抛出
     */
    void save() const;

    /**
     * @brief 创建新订单，追加到内存与 orders.txt 并返回该订单
     * @throws InvalidInputException 用户名或明细为空、金额为负时抛出
     * @throws FileIOException 追加写入失败时抛出
     */
    Order createOrder(const std::string& username,
                      std::vector<OrderItem> items,
                      double originalTotal,
                      double finalTotal);

    /**
     * @brief 追加一条已构造的订单并持久化
     */
    void appendOrder(const Order& order);

    std::vector<Order> getOrdersByUser(const std::string& username) const;
    const std::vector<Order>& getAllOrders() const { return orders_; }
    std::size_t getOrderCount() const { return orders_.size(); }

    double getTotalRevenue() const;
    double getTotalOriginalRevenue() const;
    double getTotalSaved() const;

    /**
     * @brief 计算各商品类别营收及占比（默认包含 食品、饮品、日用品）
     */
    std::vector<CategoryRevenueStat> getCategoryRevenueStats() const;

    /**
     * @brief 打印指定用户的历史订单表格
     */
    void printUserOrderHistory(const std::string& username) const;

    /**
     * @brief 打印全店订单总流水与各品类营收占比报表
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
