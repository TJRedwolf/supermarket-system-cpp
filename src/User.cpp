#include "User.h"
#include "Exceptions.h"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace supermarket {

// --- User 抽象基类与多态反序列化 ---

User::User(std::string username, std::string password)
    : username_(std::move(username)), password_(std::move(password)) {}

std::unique_ptr<User> User::deserialize(const std::string& line) {
    std::istringstream iss(line);
    std::string username;
    std::string password;
    if (!(iss >> username >> password)) {
        return nullptr;
    }

    std::string roleCode;
    if (!(iss >> roleCode)) {
        // 兼容旧版 2 列格式：默认构造普通顾客
        return std::make_unique<Customer>(username, password, 0.0);
    }

    double totalSpent = 0.0;
    int vipLevel = 0;
    int points = 0;
    if (iss >> totalSpent) {
        if (!(iss >> vipLevel)) {
            vipLevel = 0;
        }
        if (!(iss >> points)) {
            points = 0;
        }
    }

    if (roleCode == "ADMIN") {
        return std::make_unique<Admin>(username, password);
    }
    if (roleCode == "VIP") {
        if (vipLevel < 1) {
            vipLevel = VipCustomer::computeLevelForSpent(totalSpent);
        }
        return std::make_unique<VipCustomer>(username, password, totalSpent, vipLevel, points);
    }
    return std::make_unique<Customer>(username, password, totalSpent);
}

// --- Customer 普通顾客 ---

Customer::Customer(std::string username, std::string password, double totalSpent)
    : User(std::move(username), std::move(password)),
      totalSpent_(totalSpent < 0.0 ? 0.0 : totalSpent) {}

void Customer::addSpent(double amount) {
    if (amount < 0.0) {
        throw InvalidInputException("消费金额不能为负数！");
    }
    totalSpent_ += amount;
}

void Customer::showRoleBanner() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "当前身份：" << getRoleName()
              << " | 账号：" << username_
              << " | 累计消费：" << totalSpent_ << " 元"
              << "（满 " << VipCustomer::kVipUpgradeThreshold << " 元自动升级 VIP）\n";
    std::cout << std::defaultfloat;
}

std::string Customer::serialize() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << username_ << ' ' << password_ << " CUSTOMER "
        << totalSpent_ << " 0 0";
    return oss.str();
}

std::unique_ptr<User> Customer::clone() const {
    return std::make_unique<Customer>(*this);
}

// --- Admin 管理员 ---

Admin::Admin(std::string username, std::string password)
    : User(std::move(username), std::move(password)) {}

void Admin::showRoleBanner() const {
    std::cout << "当前身份：" << getRoleName()
              << " | 账号：" << username_ << " | 权限：全系统管理\n";
}

std::string Admin::serialize() const {
    return username_ + " " + password_ + " ADMIN 0.00 0 0";
}

std::unique_ptr<User> Admin::clone() const {
    return std::make_unique<Admin>(*this);
}

// --- VipCustomer 会员顾客（第 3 层） ---

VipCustomer::VipCustomer(std::string username,
                         std::string password,
                         double totalSpent,
                         int vipLevel,
                         int points)
    : Customer(std::move(username), std::move(password), totalSpent),
      vipLevel_(vipLevel < 1 ? 1 : (vipLevel > 3 ? 3 : vipLevel)),
      points_(points < 0 ? 0 : points) {}

std::string VipCustomer::getRoleName() const {
    return "VIP会员(" + std::to_string(vipLevel_) + "级)";
}

double VipCustomer::getDiscountRate() const {
    switch (vipLevel_) {
        case 1:
            return 0.95;
        case 2:
            return 0.90;
        default:
            return 0.85;
    }
}

void VipCustomer::addPoints(int pts) {
    if (pts > 0) {
        points_ += pts;
    }
}

int VipCustomer::computeLevelForSpent(double totalSpent) {
    if (totalSpent >= 1000.0) {
        return 3;
    }
    if (totalSpent >= 500.0) {
        return 2;
    }
    return 1;
}

void VipCustomer::updateLevelBySpent() {
    const int computed = computeLevelForSpent(totalSpent_);
    if (computed > vipLevel_) {
        vipLevel_ = computed;
    }
}

void VipCustomer::showRoleBanner() const {
    const int discountPercent = static_cast<int>(getDiscountRate() * 100.0 + 0.5);
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "当前身份：" << getRoleName()
              << " | 账号：" << username_
              << " | 专享折扣：" << discountPercent << "%("
              << std::setprecision(2) << getDiscountRate() << ")"
              << " | 积分：" << points_
              << " | 累计消费：" << totalSpent_ << " 元\n";
    std::cout << std::defaultfloat;
}

std::string VipCustomer::serialize() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << username_ << ' ' << password_ << " VIP "
        << totalSpent_ << ' ' << vipLevel_ << ' ' << points_;
    return oss.str();
}

std::unique_ptr<User> VipCustomer::clone() const {
    return std::make_unique<VipCustomer>(*this);
}

} // namespace supermarket
