#ifndef ACCOUNT_MANAGER_H
#define ACCOUNT_MANAGER_H

#include "User.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief 账户管理类：负责用户注册、多态登录认证、密码修改、VIP 自动升级及 users.txt 持久化
 */
class AccountManager {
public:
    explicit AccountManager(std::string filePath = "users.txt");

    /**
     * @brief 从 users.txt 加载全部用户数据；文件不存在时视为空列表
     */
    void loadUsers();

    /**
     * @brief 将所有用户数据写回 users.txt
     * @throws FileIOException 文件无法打开或写入失败时抛出
     */
    void saveUsers() const;

    /**
     * @brief 注册新用户（默认为普通顾客）并持久化到 users.txt
     * @return 注册成功返回 true，用户名已存在返回 false
     * @throws InvalidInputException 用户名或密码为空/包含空白字符时抛出
     * @throws FileIOException 写入文件失败时抛出
     */
    bool registerUser(const std::string& username,
                      const std::string& password,
                      bool isAdmin = false);

    /**
     * @brief 校验用户名与密码，成功时设置当前会话并返回多态 User 对象
     * @return 认证成功返回 std::unique_ptr<User>，失败返回 nullptr
     */
    std::unique_ptr<User> login(const std::string& username, const std::string& password);

    /**
     * @brief 退出登录并清空当前会话用户名
     */
    void logout();

    /**
     * @brief 修改当前已登录用户的密码并持久化
     * @return 修改成功返回 true，旧密码不匹配返回 false
     * @throws InvalidInputException 未登录、两次密码不一致或新密码不合法时抛出
     * @throws FileIOException 写入文件失败时抛出
     */
    bool changePassword(const std::string& oldPassword,
                        const std::string& newPassword,
                        const std::string& confirmPassword);

    /**
     * @brief 记录顾客本次消费金额；累计满阈值自动将 Customer 升级为 VipCustomer 并落盘
     * @return 更新后的多态 User 副本，未找到用户时返回 nullptr
     */
    std::unique_ptr<User> recordPurchase(const std::string& username, double amount);

    bool isLoggedIn() const { return !currentUsername_.empty(); }
    const std::string& getCurrentUsername() const { return currentUsername_; }
    bool userExists(const std::string& username) const;
    std::size_t getUserCount() const { return users_.size(); }
    const User* findUser(const std::string& username) const;

private:
    static void validateCredential(const std::string& value, const std::string& fieldName);
    std::size_t findUserIndex(const std::string& username) const;

    std::string filePath_;
    std::vector<std::unique_ptr<User>> users_;
    std::string currentUsername_;
};

} // namespace supermarket

#endif // ACCOUNT_MANAGER_H
