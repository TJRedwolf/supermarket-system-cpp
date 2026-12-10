#include "Order.h"
#include "ConsoleUI.h"
#include "Exceptions.h"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <numeric>
#include <sstream>

namespace supermarket {

Order::Order(std::string orderId, std::string timestamp, std::string username,
             std::vector<OrderItem> items, double originalTotal, double finalTotal)
    : orderId_(std::move(orderId)), timestamp_(std::move(timestamp)), username_(std::move(username)),
      items_(std::move(items)), originalTotal_(originalTotal < 0.0 ? 0.0 : originalTotal),
      finalTotal_(finalTotal < 0.0 ? 0.0 : finalTotal) {
    savedAmount_ = (originalTotal_ > finalTotal_) ? (originalTotal_ - finalTotal_) : 0.0;
}

int Order::getTotalQuantity() const {
    return std::accumulate(items_.begin(), items_.end(), 0,
        [](int acc, const OrderItem& item) { return acc + item.quantity; });
}

void Order::printReceipt() const {
    std::cout << '\n' << ConsoleUI::titleText("==================== 购物小票 ====================") << '\n'
              << "订单编号：" << ConsoleUI::highlightText(orderId_) << '\n'
              << "下单时间：" << timestamp_ << '\n'
              << "顾客账号：" << username_ << '\n';

    const std::vector<TableColumn> columns = {
        {"货号", 6, Align::Right}, {"品名", 14, Align::Left}, {"类别", 8, Align::Center},
        {"单价", 8, Align::Right}, {"数量", 6, Align::Right}, {"小计", 10, Align::Right}, {"优惠", 10, Align::Center}
    };
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& item : items_) {
        const double rawSub = item.unitPrice * static_cast<double>(item.quantity);
        rows.push_back({
            std::to_string(item.productId), item.productName, item.category,
            ConsoleUI::formatMoney(item.unitPrice), std::to_string(item.quantity),
            ConsoleUI::formatMoney(item.lineTotal),
            (item.lineTotal + 1e-6 < rawSub) ? ConsoleUI::warningText("活动优惠") : "-"
        });
    }
    ConsoleUI::printTable(columns, rows);
    std::cout << "商品件数：" << getTotalQuantity() << " 件\n"
              << "原价总额：" << ConsoleUI::formatMoney(originalTotal_) << " 元\n"
              << "优惠节省：" << ConsoleUI::warningText(ConsoleUI::formatMoney(savedAmount_) + " 元") << '\n'
              << "实付总额：" << ConsoleUI::successText(ConsoleUI::formatMoney(finalTotal_) + " 元") << '\n'
              << ConsoleUI::titleText("==================================================") << '\n';
}

OrderManager::OrderManager(std::string filePath) : filePath_(std::move(filePath)) {}

void OrderManager::load() {
    orders_.clear();
    std::ifstream ifs(filePath_);
    if (!ifs.is_open()) return;

    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string tag, orderId, username;
        double originalTotal = 0.0, finalTotal = 0.0, savedAmount = 0.0;
        std::size_t itemCount = 0;
        if (!(iss >> tag) || tag != "ORDER" ||
            !(iss >> orderId >> username >> originalTotal >> finalTotal >> savedAmount >> itemCount)) {
            continue;
        }
        std::string timestamp;
        std::getline(iss >> std::ws, timestamp);
        if (timestamp.empty()) timestamp = "未知时间";

        std::vector<OrderItem> items;
        items.reserve(itemCount);
        for (std::size_t i = 0; i < itemCount; ++i) {
            std::string itemLine, itemTag;
            if (!std::getline(ifs, itemLine)) break;
            std::istringstream itemStream(itemLine);
            OrderItem item{};
            if ((itemStream >> itemTag >> item.productId >> item.productName >> item.category
                            >> item.unitPrice >> item.quantity >> item.lineTotal) && itemTag == "ITEM") {
                items.push_back(std::move(item));
            }
        }
        orders_.emplace_back(orderId, timestamp, username, std::move(items), originalTotal, finalTotal);
    }
}

Order OrderManager::createOrder(const std::string& username, std::vector<OrderItem> items,
                                double originalTotal, double finalTotal) {
    if (username.empty()) throw InvalidInputException("订单用户名不能为空！");
    if (items.empty()) throw InvalidInputException("订单商品明细不能为空！");
    if (originalTotal < 0.0 || finalTotal < 0.0) throw InvalidInputException("订单金额不能为负数！");

    Order order(generateOrderId(), currentTimestamp(), username, std::move(items), originalTotal, finalTotal);
    std::ofstream ofs(filePath_, std::ios::app);
    if (!ofs.is_open()) throw FileIOException("无法打开订单文件进行追加写入: " + filePath_);
    writeOrderBlock(ofs, order);
    if (!ofs.good()) throw FileIOException("追加写入订单文件失败: " + filePath_);
    orders_.push_back(order);
    return order;
}

std::vector<Order> OrderManager::getOrdersByUser(const std::string& username) const {
    std::vector<Order> result;
    std::copy_if(orders_.begin(), orders_.end(), std::back_inserter(result),
        [&username](const Order& o) { return o.getUsername() == username; });
    return result;
}

double OrderManager::getTotalRevenue() const {
    return std::accumulate(orders_.begin(), orders_.end(), 0.0,
        [](double acc, const Order& o) { return acc + o.getFinalTotal(); });
}

double OrderManager::getTotalSaved() const {
    return std::accumulate(orders_.begin(), orders_.end(), 0.0,
        [](double acc, const Order& o) { return acc + o.getSavedAmount(); });
}

std::vector<CategoryRevenueStat> OrderManager::getCategoryRevenueStats() const {
    std::map<std::string, double> byCategory{{"食品", 0.0}, {"饮品", 0.0}, {"日用品", 0.0}};
    double totalLineRevenue = 0.0;
    for (const auto& order : orders_) {
        double orderLineSum = 0.0;
        for (const auto& item : order.getItems()) orderLineSum += item.lineTotal;
        const double ratio = (orderLineSum > 0.0) ? (order.getFinalTotal() / orderLineSum) : 1.0;
        for (const auto& item : order.getItems()) {
            const double effectiveRev = item.lineTotal * ratio;
            byCategory[item.category.empty() ? "其他" : item.category] += effectiveRev;
            totalLineRevenue += effectiveRev;
        }
    }

    std::vector<CategoryRevenueStat> stats;
    for (const auto& kv : byCategory) {
        stats.push_back({kv.first, kv.second, (totalLineRevenue > 0.0) ? (kv.second / totalLineRevenue * 100.0) : 0.0});
    }
    std::sort(stats.begin(), stats.end(),
        [](const CategoryRevenueStat& a, const CategoryRevenueStat& b) { return a.revenue > b.revenue; });
    return stats;
}

void OrderManager::printRevenueReport() const {
    std::cout << '\n' << ConsoleUI::titleText("========== 订单流水与品类营收统计 ==========") << '\n'
              << "累计订单数：" << ConsoleUI::highlightText(std::to_string(orders_.size())) << " 笔\n"
              << "全店总流水：" << ConsoleUI::successText(ConsoleUI::formatMoney(getTotalRevenue()) + " 元") << '\n'
              << "顾客累计省：" << ConsoleUI::warningText(ConsoleUI::formatMoney(getTotalSaved()) + " 元") << '\n';

    const auto stats = getCategoryRevenueStats();
    const std::vector<TableColumn> columns = {{"商品类别", 12, Align::Left}, {"营收(元)", 14, Align::Right}, {"占比(%)", 10, Align::Right}};
    std::vector<std::vector<std::string>> rows;
    rows.reserve(stats.size());
    for (const auto& s : stats) {
        rows.push_back({s.category, ConsoleUI::successText(ConsoleUI::formatMoney(s.revenue)), ConsoleUI::formatMoney(s.percentage) + "%"});
    }
    ConsoleUI::printTable(columns, rows);
}

std::string OrderManager::currentTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char buf[32] = {0};
    return (std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmBuf) > 0) ? std::string(buf) : "1970-01-01 00:00:00";
}

std::string OrderManager::generateOrderId() const {
    const std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char dateBuf[16] = {0};
    std::strftime(dateBuf, sizeof(dateBuf), "%Y%m%d", &tmBuf);
    std::ostringstream oss;
    oss << "ORD-" << dateBuf << '-' << std::setw(4) << std::setfill('0') << (orders_.size() + 1);
    return oss.str();
}

void OrderManager::writeOrderBlock(std::ostream& os, const Order& order) {
    const auto oldFlags = os.flags();
    const auto oldPrec = os.precision();
    os << std::fixed << std::setprecision(2)
       << "ORDER " << order.getOrderId() << ' ' << order.getUsername() << ' '
       << order.getOriginalTotal() << ' ' << order.getFinalTotal() << ' ' << order.getSavedAmount() << ' '
       << order.getItems().size() << ' ' << order.getTimestamp() << '\n';
    for (const auto& item : order.getItems()) {
        os << "ITEM " << item.productId << ' ' << item.productName << ' '
           << (item.category.empty() ? "其他" : item.category) << ' '
           << item.unitPrice << ' ' << item.quantity << ' ' << item.lineTotal << '\n';
    }
    os.flags(oldFlags);
    os.precision(oldPrec);
}

} // namespace supermarket
