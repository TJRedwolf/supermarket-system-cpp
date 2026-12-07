#ifndef ACCOUNT_MANAGER_H
#define ACCOUNT_MANAGER_H

#include "User.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace supermarket {

/**
 * @brief Manages user registration, polymorphic authentication, and persistence in users.txt.
 */
class AccountManager {
public:
    explicit AccountManager(std::string filePath = "users.txt");

    /**
     * @brief Loads user accounts from users.txt. Missing file is treated as empty.
     */
    void loadUsers();

    /**
     * @brief Persists all user accounts to users.txt.
     * @throws FileIOException if the file cannot be opened or written.
     */
    void saveUsers() const;

    /**
     * @brief Registers a new user (Customer by default, or Admin) and persists to users.txt.
     * @return true on success, false if username already exists.
     * @throws InvalidInputException if username/password is empty or contains whitespace.
     * @throws FileIOException if persistence fails.
     */
    bool registerUser(const std::string& username,
                      const std::string& password,
                      bool isAdmin = false);

    /**
     * @brief Authenticates a user and returns a polymorphic User instance on success.
     * @return std::unique_ptr<User> on success, or nullptr if authentication fails.
     */
    std::unique_ptr<User> login(const std::string& username, const std::string& password);

    /**
     * @brief Clears the active user session.
     */
    void logout();

    /**
     * @brief Changes the password of the currently logged-in user.
     * @return true on success, false if oldPassword is incorrect.
     * @throws InvalidInputException if not logged in, passwords mismatch, or newPassword invalid.
     * @throws FileIOException if persistence fails.
     */
    bool changePassword(const std::string& oldPassword,
                        const std::string& newPassword,
                        const std::string& confirmPassword);

    /**
     * @brief Records purchase amount for a customer, upgrades Customer -> VipCustomer when
     *        cumulative spending reaches VipCustomer::kVipUpgradeThreshold, and persists.
     * @return Updated cloned User pointer, or nullptr if user not found.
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
