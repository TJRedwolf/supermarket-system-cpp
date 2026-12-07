#ifndef USER_H
#define USER_H

#include <memory>
#include <string>

namespace supermarket {

/**
 * @brief 用户抽象基类（第 1 层继承）：定义账号、角色、折扣与序列化统一接口
 */
class User {
public:
    User(std::string username, std::string password);
    virtual ~User() = default;

    const std::string& getUsername() const { return username_; }
    const std::string& getPassword() const { return password_; }
    void setPassword(const std::string& newPassword) { password_ = newPassword; }

    virtual std::string getRoleCode() const = 0;
    virtual std::string getRoleName() const = 0;
    virtual double getDiscountRate() const = 0;
    virtual void showRoleBanner() const = 0;
    virtual std::string serialize() const = 0;
    virtual std::unique_ptr<User> clone() const = 0;

    virtual bool isAdmin() const { return false; }
    virtual double getTotalSpent() const { return 0.0; }
    virtual int getVipLevel() const { return 0; }
    virtual int getPoints() const { return 0; }

    /**
     * @brief 从 users.txt 的单行文本反序列化生成多态用户对象
     * 兼容旧版 2 列格式（"用户名 密码"）与新版 6 列扩展格式
     */
    static std::unique_ptr<User> deserialize(const std::string& line);

protected:
    std::string username_;
    std::string password_;
};

/**
 * @brief 普通顾客类（第 2 层继承）：记录累计消费金额，无额外折扣
 */
class Customer : public User {
public:
    Customer(std::string username, std::string password, double totalSpent = 0.0);

    std::string getRoleCode() const override { return "CUSTOMER"; }
    std::string getRoleName() const override { return "普通顾客"; }
    double getDiscountRate() const override { return 1.0; }
    void showRoleBanner() const override;
    std::string serialize() const override;
    std::unique_ptr<User> clone() const override;

    double getTotalSpent() const override { return totalSpent_; }
    void addSpent(double amount);

protected:
    double totalSpent_ = 0.0;
};

/**
 * @brief 管理员类（第 2 层继承）：具备全系统商品与营收管理权限
 */
class Admin : public User {
public:
    Admin(std::string username, std::string password);

    std::string getRoleCode() const override { return "ADMIN"; }
    std::string getRoleName() const override { return "管理员"; }
    double getDiscountRate() const override { return 1.0; }
    bool isAdmin() const override { return true; }
    void showRoleBanner() const override;
    std::string serialize() const override;
    std::unique_ptr<User> clone() const override;
};

/**
 * @brief VIP 会员顾客类（第 3 层继承）：按等级享受 95/90/85 折优惠并累计积分
 */
class VipCustomer : public Customer {
public:
    static constexpr double kVipUpgradeThreshold = 100.0;

    VipCustomer(std::string username,
                std::string password,
                double totalSpent = 0.0,
                int vipLevel = 1,
                int points = 0);

    std::string getRoleCode() const override { return "VIP"; }
    std::string getRoleName() const override;
    double getDiscountRate() const override;
    void showRoleBanner() const override;
    std::string serialize() const override;
    std::unique_ptr<User> clone() const override;

    int getVipLevel() const override { return vipLevel_; }
    int getPoints() const override { return points_; }

    void addPoints(int pts);
    void updateLevelBySpent();
    static int computeLevelForSpent(double totalSpent);

private:
    int vipLevel_ = 1;
    int points_ = 0;
};

} // namespace supermarket

#endif // USER_H
