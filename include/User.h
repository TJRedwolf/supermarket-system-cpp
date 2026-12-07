#ifndef USER_H
#define USER_H

#include <memory>
#include <string>

namespace supermarket {

/**
 * @brief Abstract base class representing a system user (Layer 1).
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
     * @brief Deserializes a line from users.txt into a polymorphic User instance.
     * Supports both legacy 2-column ("user pass") and extended 6-column formats.
     */
    static std::unique_ptr<User> deserialize(const std::string& line);

protected:
    std::string username_;
    std::string password_;
};

/**
 * @brief Regular customer account (Layer 2).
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
 * @brief Administrator account (Layer 2).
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
 * @brief VIP customer account with tiered discounts and loyalty points (Layer 3).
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
