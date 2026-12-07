#include "AccountManager.h"
#include "Exceptions.h"

#include <cctype>
#include <fstream>

namespace supermarket {

AccountManager::AccountManager(std::string filePath)
    : filePath_(std::move(filePath)) {
    loadUsers();
}

void AccountManager::loadUsers() {
    users_.clear();
    std::ifstream ifs(filePath_);
    if (!ifs.is_open()) {
        return;
    }

    std::string username;
    std::string password;
    while (ifs >> username >> password) {
        if (!userExists(username)) {
            users_.emplace_back(username, password);
        }
    }
}

void AccountManager::saveUsers() const {
    std::ofstream ofs(filePath_, std::ios::trunc);
    if (!ofs.is_open()) {
        throw FileIOException("无法打开用户文件进行写入: " + filePath_);
    }

    for (const auto& entry : users_) {
        ofs << entry.first << ' ' << entry.second << '\n';
    }

    if (!ofs.good()) {
        throw FileIOException("写入用户文件失败: " + filePath_);
    }
}

bool AccountManager::registerUser(const std::string& username,
                                  const std::string& password) {
    validateCredential(username, "用户名");
    validateCredential(password, "密码");

    loadUsers();
    if (userExists(username)) {
        return false;
    }

    users_.emplace_back(username, password);
    saveUsers();
    return true;
}

bool AccountManager::login(const std::string& username,
                           const std::string& password) {
    if (username.empty() || password.empty()) {
        return false;
    }

    loadUsers();
    for (const auto& entry : users_) {
        if (entry.first == username && entry.second == password) {
            currentUsername_ = username;
            return true;
        }
    }
    return false;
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
    for (auto& entry : users_) {
        if (entry.first == currentUsername_) {
            if (entry.second != oldPassword) {
                return false;
            }
            entry.second = newPassword;
            saveUsers();
            return true;
        }
    }
    return false;
}

bool AccountManager::userExists(const std::string& username) const {
    for (const auto& entry : users_) {
        if (entry.first == username) {
            return true;
        }
    }
    return false;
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
