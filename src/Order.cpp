#include "Order.h"
#include "ConsoleUI.h"
#include "Exceptions.h"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>

namespace supermarket {

// --- Order 订单实体与小票打印 ---

Order::Order(std::string orderId,
             std::string timestamp,
             std::string username,
             std::vector<OrderItem> items,
             double originalTotal,
             double finalTotal)
    : orderId_(std::move(orderId)),
      timestamp_(std::move(timestamp)),
      username_(std::move(username)),
      items_(std::move(items)),
      originalTotal_(originalTotal < 0.0 ? 0.0 : originalTotal),
      finalTotal_(finalTotal < 0.0 ? 0.0 : finalTotal),
      savedAmount_(originalTotal_ > finalTotal_ ? (originalTotal_ - finalTotal_) : 0.0) {}

int Order::getTotalQuantity() const {
    return std::accumulate(items_.begin(), items_.end(), 0,
        [](int acc, const OrderItem& item) { return acc + item.quantity; });
}

void Order::printReceipt() const {
    auto formatMoney = [](double value) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << value;
        return oss.str();
    };

    std::cout << '\n' << ConsoleUI::titleText("==================== 购物小票 ====================") << '\n';
    std::cout << "订单编号：" << ConsoleUI::highlightText(orderId_) << '\n';
    std::cout << "下单时间：" << timestamp_ << '\n';
    std::cout << "顾客账号：" << username_ << '\n';

    const std::vector<TableColumn> columns = {
        {"货号", 6, Align::Right},
        {"品名", 14, Align::Left},
        {"类别", 8, Align::Center},
        {"单价", 8, Align::Right},
        {"数量", 6, Align::Right},
        {"小计", 10, Align::Right}
    };

    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& item : items_) {
        rows.push_back({
            std::to_string(item.productId),
            item.productName,
            item.category,
            formatMoney(item.unitPrice),
            std::to_string(item.quantity),
            formatMoney(item.lineTotal)
        });
    }
    ConsoleUI::printTable(columns, rows);

    std::cout << "商品件数：" << getTotalQuantity() << " 件\n";
    std::cout << "原价总额：" << formatMoney(originalTotal_) << " 元\n";
    std::cout << "优惠节省：" << ConsoleUI::warningText(formatMoney(savedAmount_) + " 元") << '\n';
    std::cout << "实付总额：" << ConsoleUI::successText(formatMoney(finalTotal_) + " 元") << '\n';
    std::cout << ConsoleUI::titleText("==================================================") << '\n';
}

// --- OrderManager 订单持久化与统计 ---

OrderManager::OrderManager(std::string filePath)
    : filePath_(std::move(filePath)) {
    load();
}

void OrderManager::load() {
    orders_.clear();
    std::ifstream ifs(filePath_);
    if (!ifs.is_open()) {
        return;
    }

    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream iss(line);
        std::string tag;
        if (!(iss >> tag) || tag != "ORDER") {
            continue;
        }

        std::string orderId;
        std::string username;
        double originalTotal = 0.0;
        double finalTotal = 0.0;
        double savedAmount = 0.0;
        std::size_t itemCount = 0;
        if (!(iss >> orderId >> username >> originalTotal >> finalTotal >> savedAmount >> itemCount)) {
            continue;
        }
        std::string timestamp;
        std::getline(iss >> std::ws, timestamp);
        if (timestamp.empty()) {
            timestamp = "未知时间";
        }

        std::vector<OrderItem> items;
        items.reserve(itemCount);
        for (std::size_t i = 0; i < itemCount; ++i) {
            std::string itemLine;
            if (!std::getline(ifs, itemLine)) {
                break;
            }
            std::istringstream itemStream(itemLine);
            std::string itemTag;
            OrderItem item{};
            if ((itemStream >> itemTag >> item.productId >> item.productName
                            >> item.category >> item.unitPrice >> item.quantity >> item.lineTotal) &&
                itemTag == "ITEM") {
                items.push_back(std::move(item));
            }
        }

        orders_.emplace_back(orderId, timestamp, username, std::move(items), originalTotal, finalTotal);
    }
}

void OrderManager::save() const {
    std::ofstream ofs(filePath_, std::ios::trunc);
    if (!ofs.is_open()) {
        throw FileIOException("无法打开订单文件进行写入: " + filePath_);
    }

    for (const auto& order : orders_) {
        writeOrderBlock(ofs, order);
    }

    if (!ofs.good()) {
        throw FileIOException("写入订单文件失败: " + filePath_);
    }
}

Order OrderManager::createOrder(const std::string& username,
                                std::vector<OrderItem> items,
                                double originalTotal,
                                double finalTotal) {
    if (username.empty()) {
        throw InvalidInputException("订单用户名不能为空！");
    }
    if (items.empty()) {
        throw InvalidInputException("订单商品明细不能为空！");
    }
    if (originalTotal < 0.0 || finalTotal < 0.0) {
        throw InvalidInputException("订单金额不能为负数！");
    }

    Order order(generateOrderId(), currentTimestamp(), username,
                std::move(items), originalTotal, finalTotal);
    appendOrder(order);
    return order;
}

void OrderManager::appendOrder(const Order& order) {
    std::ofstream ofs(filePath_, std::ios::app);
    if (!ofs.is_open()) {
        throw FileIOException("无法打开订单文件进行追加写入: " + filePath_);
    }
    writeOrderBlock(ofs, order);
    if (!ofs.good()) {
        throw FileIOException("追加写入订单文件失败: " + filePath_);
    }
    orders_.push_back(order);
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

double OrderManager::getTotalOriginalRevenue() const {
    return std::accumulate(orders_.begin(), orders_.end(), 0.0,
        [](double acc, const Order& o) { return acc + o.getOriginalTotal(); });
}

double OrderManager::getTotalSaved() const {
    return std::accumulate(orders_.begin(), orders_.end(), 0.0,
        [](double acc, const Order& o) { return acc + o.getSavedAmount(); });
}

std::vector<CategoryRevenueStat> OrderManager::getCategoryRevenueStats() const {
    std::map<std::string, double> byCategory;
    byCategory["食品"] = 0.0;
    byCategory["饮品"] = 0.0;
    byCategory["日用品"] = 0.0;

    double totalLineRevenue = 0.0;
    for (const auto& order : orders_) {
        // 按商品活动折后小计占比将订单级 VIP 折扣分摊到各商品品类，避免重复乘以商品级折扣
        double orderLineTotalSum = 0.0;
        for (const auto& item : order.getItems()) {
            orderLineTotalSum += item.lineTotal;
        }
        const double ratio = (orderLineTotalSum > 0.0) ? (order.getFinalTotal() / orderLineTotalSum) : 1.0;
        for (const auto& item : order.getItems()) {
            const double effectiveRev = item.lineTotal * ratio;
            const std::string cat = item.category.empty() ? "其他" : item.category;
            byCategory[cat] += effectiveRev;
            totalLineRevenue += effectiveRev;
        }
    }

    std::vector<CategoryRevenueStat> stats;
    for (const auto& kv : byCategory) {
        CategoryRevenueStat stat;
        stat.category = kv.first;
        stat.revenue = kv.second;
        stat.percentage = (totalLineRevenue > 0.0)
                              ? (kv.second / totalLineRevenue * 100.0)
                              : 0.0;
        stats.push_back(std::move(stat));
    }

    std::sort(stats.begin(), stats.end(),
        [](const CategoryRevenueStat& a, const CategoryRevenueStat& b) {
            return a.revenue > b.revenue;
        });
    return stats;
}

void OrderManager::printUserOrderHistory(const std::string& username) const {
    const auto userOrders = getOrdersByUser(username);
    if (userOrders.empty()) {
        ConsoleUI::printWarning("暂无历史订单记录。");
        return;
    }

    auto formatMoney = [](double value) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << value;
        return oss.str();
    };

    std::cout << '\n' << ConsoleUI::titleText("========== 历史订单 (" + username + ") ==========") << '\n';
    const std::vector<TableColumn> columns = {
        {"订单编号", 18, Align::Left},
        {"下单时间", 20, Align::Center},
        {"件数", 6, Align::Right},
        {"原价(元)", 10, Align::Right},
        {"优惠(元)", 10, Align::Right},
        {"实付(元)", 10, Align::Right}
    };

    std::vector<std::vector<std::string>> rows;
    rows.reserve(userOrders.size());
    for (const auto& order : userOrders) {
        rows.push_back({
            order.getOrderId(),
            order.getTimestamp(),
            std::to_string(order.getTotalQuantity()),
            formatMoney(order.getOriginalTotal()),
            ConsoleUI::warningText(formatMoney(order.getSavedAmount())),
            ConsoleUI::successText(formatMoney(order.getFinalTotal()))
        });
    }
    ConsoleUI::printTable(columns, rows);
    std::cout << "共 " << ConsoleUI::highlightText(std::to_string(userOrders.size())) << " 笔订单。\n";
}

void OrderManager::printRevenueReport() const {
    auto formatMoney = [](double value) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << value;
        return oss.str();
    };

    std::cout << '\n' << ConsoleUI::titleText("========== 订单流水与品类营收统计 ==========") << '\n';
    std::cout << "累计订单数：" << ConsoleUI::highlightText(std::to_string(orders_.size())) << " 笔\n";
    std::cout << "全店总流水：" << ConsoleUI::successText(formatMoney(getTotalRevenue()) + " 元") << '\n';
    std::cout << "顾客累计省：" << ConsoleUI::warningText(formatMoney(getTotalSaved()) + " 元") << '\n';

    const auto stats = getCategoryRevenueStats();
    const std::vector<TableColumn> columns = {
        {"商品类别", 12, Align::Left},
        {"营收(元)", 14, Align::Right},
        {"占比(%)", 10, Align::Right}
    };

    std::vector<std::vector<std::string>> rows;
    rows.reserve(stats.size());
    for (const auto& s : stats) {
        rows.push_back({
            s.category,
            ConsoleUI::successText(formatMoney(s.revenue)),
            formatMoney(s.percentage) + "%"
        });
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
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmBuf) > 0) {
        return std::string(buf);
    }
    return "1970-01-01 00:00:00";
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
    os << std::fixed << std::setprecision(2);
    os << "ORDER " << order.getOrderId() << ' '
       << order.getUsername() << ' '
       << order.getOriginalTotal() << ' '
       << order.getFinalTotal() << ' '
       << order.getSavedAmount() << ' '
       << order.getItems().size() << ' '
       << order.getTimestamp() << '\n';

    for (const auto& item : order.getItems()) {
        os << "ITEM " << item.productId << ' '
           << item.productName << ' '
           << (item.category.empty() ? "其他" : item.category) << ' '
           << item.unitPrice << ' '
           << item.quantity << ' '
           << item.lineTotal << '\n';
    }
    os.flags(oldFlags);
    os.precision(oldPrec);
}

} // namespace supermarket
