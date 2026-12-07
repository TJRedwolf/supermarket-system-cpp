#include "AccountManager.h"
#include "Exceptions.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>

namespace supermarket {

AccountManager::AccountManager(std::string filePath)
    : filePath_(std::move(filePath)) {
    loadUsers();
}

void AccountManager::loadUsers() {
    users_.clear();
    bool hasAdmin = false;
    std::ifstream ifs(filePath_);
    if (ifs.is_open()) {
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.empty()) {
                continue;
            }
            auto user = User::deserialize(line);
            if (user && !userExists(user->getUsername())) {
                if (user->isAdmin()) {
                    hasAdmin = true;
                }
                users_.push_back(std::move(user));
            }
        }
    }
    if (!hasAdmin && !userExists("admin")) {
        users_.push_back(std::make_unique<Admin>("admin", "admin"));
    }
}

void AccountManager::saveUsers() const {
    std::ofstream ofs(filePath_, std::ios::trunc);
    if (!ofs.is_open()) {
        throw FileIOException("无法打开用户文件进行写入: " + filePath_);
    }

    for (const auto& user : users_) {
        ofs << user->serialize() << '\n';
    }

    if (!ofs.good()) {
        throw FileIOException("写入用户文件失败: " + filePath_);
    }
}

bool AccountManager::registerUser(const std::string& username,
                                  const std::string& password,
                                  bool isAdmin) {
    validateCredential(username, "用户名");
    validateCredential(password, "密码");

    loadUsers();
    if (userExists(username)) {
        return false;
    }

    if (isAdmin) {
        users_.push_back(std::make_unique<Admin>(username, password));
    } else {
        users_.push_back(std::make_unique<Customer>(username, password, 0.0));
    }
    saveUsers();
    return true;
}

std::unique_ptr<User> AccountManager::login(const std::string& username,
                                            const std::string& password) {
    if (username.empty() || password.empty()) {
        return nullptr;
    }

    loadUsers();
    for (const auto& user : users_) {
        if (user->getUsername() == username && user->getPassword() == password) {
            currentUsername_ = username;
            return user->clone();
        }
    }
    return nullptr;
}

void AccountManager::logout() {
    currentUsername_.clear();
}

bool AccountManager::changePassword(const std::string& oldPassword,
                                    const std::string& newPassword,
                                    const std::string& confirmPassword) {
    if (!isLoggedIn()) {
        throw InvalidInputException("请先登录用户账号！");
    }
    if (newPassword != confirmPassword) {
        throw InvalidInputException("两次输入的新密码不一致！");
    }
    validateCredential(newPassword, "新密码");

    loadUsers();
    const std::size_t idx = findUserIndex(currentUsername_);
    if (idx >= users_.size()) {
        return false;
    }
    if (users_[idx]->getPassword() != oldPassword) {
        return false;
    }
    users_[idx]->setPassword(newPassword);
    saveUsers();
    return true;
}

std::unique_ptr<User> AccountManager::recordPurchase(const std::string& username,
                                                     double amount) {
    if (amount < 0.0) {
        throw InvalidInputException("消费金额不能为负数！");
    }

    loadUsers();
    const std::size_t idx = findUserIndex(username);
    if (idx >= users_.size()) {
        return nullptr;
    }

    // 若已是 VIP 会员，累加消费与积分并检查是否满足更高 VIP 等级
    User* basePtr = users_[idx].get();
    if (auto* vip = dynamic_cast<VipCustomer*>(basePtr)) {
        const int oldLevel = vip->getVipLevel();
        vip->addSpent(amount);
        vip->addPoints(static_cast<int>(amount));
        vip->updateLevelBySpent();
        if (vip->getVipLevel() > oldLevel) {
            std::cout << "恭喜！您的 VIP 等级已提升至 " << vip->getVipLevel() << " 级！\n";
        }
        saveUsers();
        return vip->clone();
    }

    if (auto* cust = dynamic_cast<Customer*>(basePtr)) {
        // 普通顾客累计消费达到阈值时自动升级为 VipCustomer 并替换原对象
        cust->addSpent(amount);
        if (cust->getTotalSpent() >= VipCustomer::kVipUpgradeThreshold) {
            const double totalSpent = cust->getTotalSpent();
            const int level = VipCustomer::computeLevelForSpent(totalSpent);
            const int points = static_cast<int>(totalSpent);
            auto upgraded = std::make_unique<VipCustomer>(
                cust->getUsername(), cust->getPassword(), totalSpent, level, points);
            users_[idx] = std::move(upgraded);
            std::cout << std::fixed << std::setprecision(2)
                      << "恭喜 " << username << "！累计消费满 "
                      << VipCustomer::kVipUpgradeThreshold
                      << " 元，已自动升级为 VIP会员(" << level << "级)！\n"
                      << std::defaultfloat;
        }
        saveUsers();
        return users_[idx]->clone();
    }

    return basePtr->clone();
}

bool AccountManager::userExists(const std::string& username) const {
    return findUserIndex(username) < users_.size();
}

const User* AccountManager::findUser(const std::string& username) const {
    const std::size_t idx = findUserIndex(username);
    return idx < users_.size() ? users_[idx].get() : nullptr;
}

std::size_t AccountManager::findUserIndex(const std::string& username) const {
    for (std::size_t i = 0; i < users_.size(); ++i) {
        if (users_[i]->getUsername() == username) {
            return i;
        }
    }
    return users_.size();
}

void AccountManager::validateCredential(const std::string& value,
                                        const std::string& fieldName) {
    if (value.empty()) {
        throw InvalidInputException(fieldName + "不能为空！");
    }
    for (unsigned char ch : value) {
        if (std::isspace(ch)) {
            throw InvalidInputException(fieldName + "不能包含空白字符！");
        }
    }
}

} // namespace supermarket
