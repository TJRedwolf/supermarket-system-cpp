#ifndef ACCOUNT_MANAGER_H
#define ACCOUNT_MANAGER_H

#include "User.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace supermarket {

/// 账户管理类：负责注册、多态登录认证、改密、VIP 自动升级及 users.txt 持久化
/// （当前登录的是谁由 SupermarketApp::currentUser_ 记录，本类不保存登录状态）
class AccountManager {
public:
    explicit AccountManager(std::string filePath = "users.txt");

    void loadUsers();
    void saveUsers() const;
    void registerUser(const std::string& username, const std::string& password);
    std::unique_ptr<User> login(const std::string& username, const std::string& password) const;
    bool changePassword(const std::string& username, const std::string& oldPassword,
                        const std::string& newPassword, const std::string& confirmPassword);
    std::unique_ptr<User> recordPurchase(const std::string& username, double amount);

    bool userExists(const std::string& username) const;

private:
    static void validateCredential(const std::string& value, const std::string& fieldName);
    std::size_t findUserIndex(const std::string& username) const;

    std::string filePath_;
    std::vector<std::unique_ptr<User>> users_;
};

} // namespace supermarket

#endif // ACCOUNT_MANAGER_H
