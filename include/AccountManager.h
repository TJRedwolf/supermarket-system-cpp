#ifndef ACCOUNT_MANAGER_H
#define ACCOUNT_MANAGER_H

#include "User.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace supermarket {

/// 账户管理类：负责注册、多态登录认证、改密、VIP 自动升级及 users.txt 持久化
class AccountManager {
public:
    explicit AccountManager(std::string filePath = "users.txt");

    void loadUsers();
    void saveUsers() const;
    bool registerUser(const std::string& username, const std::string& password, bool isAdmin = false);
    std::unique_ptr<User> login(const std::string& username, const std::string& password);
    void logout();
    bool changePassword(const std::string& oldPassword, const std::string& newPassword, const std::string& confirmPassword);
    std::unique_ptr<User> recordPurchase(const std::string& username, double amount);

    bool isLoggedIn() const { return !currentUsername_.empty(); }
    bool userExists(const std::string& username) const;

private:
    static void validateCredential(const std::string& value, const std::string& fieldName);
    std::size_t findUserIndex(const std::string& username) const;

    std::string filePath_;
    std::vector<std::unique_ptr<User>> users_;
    std::string currentUsername_;
};

} // namespace supermarket

#endif // ACCOUNT_MANAGER_H
