#include "User.h"
#include "ConsoleUI.h"
#include "Exceptions.h"

#include <iostream>
#include <sstream>

namespace supermarket {

User::User(std::string username, std::string password)
    : username_(std::move(username)), password_(std::move(password)) {}

std::unique_ptr<User> User::deserialize(const std::string& line) {
    std::istringstream iss(line);
    std::string username, password, roleCode;
    if (!(iss >> username >> password)) return nullptr;
    if (!(iss >> roleCode)) return std::make_unique<Customer>(username, password, 0.0);

    double totalSpent = 0.0;
    int vipLevel = 0, points = 0;
    if (iss >> totalSpent) {
        if (!(iss >> vipLevel)) vipLevel = 0;
        if (!(iss >> points)) points = 0;
    }

    if (roleCode == "ADMIN") return std::make_unique<Admin>(username, password);
    if (roleCode == "VIP") {
        if (vipLevel < 1) vipLevel = VipCustomer::computeLevelForSpent(totalSpent);
        return std::make_unique<VipCustomer>(username, password, totalSpent, vipLevel, points);
    }
    return std::make_unique<Customer>(username, password, totalSpent);
}

Customer::Customer(std::string username, std::string password, double totalSpent)
    : User(std::move(username), std::move(password)), totalSpent_(totalSpent < 0.0 ? 0.0 : totalSpent) {}

void Customer::addSpent(double amount) {
    if (amount < 0.0) throw InvalidInputException("消费金额不能为负数！");
    totalSpent_ += amount;
}

void Customer::showRoleBanner() const {
    std::cout << "当前身份：" << getRoleName() << " | 账号：" << username_
              << " | 累计消费：" << ConsoleUI::formatMoney(totalSpent_) << " 元"
              << "（满 " << ConsoleUI::formatMoney(VipCustomer::kVipUpgradeThreshold) << " 元自动升级 VIP）\n";
}

std::string Customer::serialize() const {
    return username_ + ' ' + password_ + " CUSTOMER " + ConsoleUI::formatMoney(totalSpent_) + " 0 0";
}

Admin::Admin(std::string username, std::string password)
    : User(std::move(username), std::move(password)) {}

void Admin::showRoleBanner() const {
    std::cout << "当前身份：" << getRoleName() << " | 账号：" << username_ << " | 权限：全系统管理\n";
}

VipCustomer::VipCustomer(std::string username, std::string password, double totalSpent, int vipLevel, int points)
    : Customer(std::move(username), std::move(password), totalSpent),
      vipLevel_(vipLevel < 1 ? 1 : (vipLevel > 3 ? 3 : vipLevel)),
      points_(points < 0 ? 0 : points) {}

double VipCustomer::getDiscountRate() const {
    if (vipLevel_ == 1) return 0.95;
    if (vipLevel_ == 2) return 0.90;
    return 0.85;
}

int VipCustomer::computeLevelForSpent(double totalSpent) {
    if (totalSpent >= 1000.0) return 3;
    if (totalSpent >= 500.0) return 2;
    return 1;
}

void VipCustomer::updateLevelBySpent() {
    const int computed = computeLevelForSpent(totalSpent_);
    if (computed > vipLevel_) vipLevel_ = computed;
}

void VipCustomer::showRoleBanner() const {
    const int discountPercent = static_cast<int>(getDiscountRate() * 100.0 + 0.5);
    std::cout << "当前身份：" << getRoleName() << " | 账号：" << username_
              << " | 专享折扣：" << discountPercent << "%(" << ConsoleUI::formatMoney(getDiscountRate()) << ")"
              << " | 积分：" << points_ << " | 累计消费：" << ConsoleUI::formatMoney(totalSpent_) << " 元\n";
}

std::string VipCustomer::serialize() const {
    return username_ + ' ' + password_ + " VIP " + ConsoleUI::formatMoney(totalSpent_) + ' ' +
           std::to_string(vipLevel_) + ' ' + std::to_string(points_);
}

} // namespace supermarket
