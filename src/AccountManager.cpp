#include "AccountManager.h"
#include "Exceptions.h"

#include <cctype>
#include <fstream>

namespace supermarket {

AccountManager::AccountManager(std::string filePath) : filePath_(std::move(filePath)) {}

void AccountManager::loadUsers() {
    users_.clear();
    bool hasAdmin = false;
    std::ifstream ifs(filePath_);
    if (ifs.is_open()) {
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.empty()) continue;
            auto user = User::deserialize(line);
            if (user && !userExists(user->getUsername())) {
                if (user->isAdmin()) hasAdmin = true;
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
}

void AccountManager::registerUser(const std::string& username, const std::string& password) {
    validateCredential(username, "用户名");
    validateCredential(password, "密码");
    if (userExists(username)) throw InvalidInputException("用户名已存在！");
    users_.push_back(std::make_unique<Customer>(username, password));
    saveUsers();
}

/// 登录成功返回用户对象的多态副本（通过虚函数 clone() 复制），失败返回 nullptr
std::unique_ptr<User> AccountManager::login(const std::string& username, const std::string& password) const {
    const std::size_t idx = findUserIndex(username);
    if (idx >= users_.size() || users_[idx]->getPassword() != password) return nullptr;
    return users_[idx]->clone();
}

bool AccountManager::changePassword(const std::string& username, const std::string& oldPassword,
                                    const std::string& newPassword, const std::string& confirmPassword) {
    if (newPassword != confirmPassword) throw InvalidInputException("两次输入的新密码不一致！");
    validateCredential(newPassword, "新密码");

    const std::size_t idx = findUserIndex(username);
    if (idx >= users_.size() || users_[idx]->getPassword() != oldPassword) return false;
    users_[idx]->setPassword(newPassword);
    saveUsers();
    return true;
}

/// 记录一次消费：累加消费额，普通顾客达标升级为 VIP，VIP 按消费额提升等级并赠送积分
/// 返回更新后的用户副本，调用方可以对比前后 getRoleName() 判断是否升级
std::unique_ptr<User> AccountManager::recordPurchase(const std::string& username, double amount) {
    const std::size_t idx = findUserIndex(username);
    if (idx >= users_.size()) throw InvalidInputException("用户不存在: " + username);

    User* basePtr = users_[idx].get();
    if (auto* vip = dynamic_cast<VipCustomer*>(basePtr)) {
        vip->addSpent(amount);
        vip->addPoints(static_cast<int>(amount));
        vip->updateLevelBySpent();
    } else if (auto* cust = dynamic_cast<Customer*>(basePtr)) {
        cust->addSpent(amount);
        const double totalSpent = cust->getTotalSpent();
        if (totalSpent >= VipCustomer::kVipUpgradeThreshold) {
            users_[idx] = std::make_unique<VipCustomer>(
                cust->getUsername(), cust->getPassword(), totalSpent,
                VipCustomer::computeLevelForSpent(totalSpent), static_cast<int>(totalSpent));
        }
    }
    saveUsers();
    return users_[idx]->clone();
}

bool AccountManager::userExists(const std::string& username) const { return findUserIndex(username) < users_.size(); }

std::size_t AccountManager::findUserIndex(const std::string& username) const {
    for (std::size_t i = 0; i < users_.size(); ++i) {
        if (users_[i]->getUsername() == username) return i;
    }
    return users_.size();
}

void AccountManager::validateCredential(const std::string& value, const std::string& fieldName) {
    if (value.empty()) throw InvalidInputException(fieldName + "不能为空！");
    for (unsigned char ch : value) {
        if (std::isspace(ch)) throw InvalidInputException(fieldName + "不能包含空白字符！");
    }
}

} // namespace supermarket
