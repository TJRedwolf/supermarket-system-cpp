#ifndef ACCOUNT_MANAGER_H
#define ACCOUNT_MANAGER_H

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace supermarket {

/**
 * @brief Manages user registration, authentication, and password updates using users.txt.
 */
class AccountManager {
public:
    explicit AccountManager(std::string filePath = "users.txt");

    /**
     * @brief Loads user credentials from users.txt. Missing file is treated as empty.
     */
    void loadUsers();

    /**
     * @brief Persists all user credentials to users.txt.
     * @throws FileIOException if the file cannot be opened or written.
     */
    void saveUsers() const;

    /**
     * @brief Registers a new user and persists to users.txt.
     * @return true on success, false if username already exists.
     * @throws InvalidInputException if username/password is empty or contains whitespace.
     * @throws FileIOException if persistence fails.
     */
    bool registerUser(const std::string& username, const std::string& password);

    /**
     * @brief Authenticates a user and sets the active session username on success.
     * @return true if credentials match, false otherwise.
     */
    bool login(const std::string& username, const std::string& password);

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

    bool isLoggedIn() const { return !currentUsername_.empty(); }
    const std::string& getCurrentUsername() const { return currentUsername_; }
    bool userExists(const std::string& username) const;
    std::size_t getUserCount() const { return users_.size(); }

private:
    static void validateCredential(const std::string& value, const std::string& fieldName);

    std::string filePath_;
    std::vector<std::pair<std::string, std::string>> users_;
    std::string currentUsername_;
};

} // namespace supermarket

#endif // ACCOUNT_MANAGER_H
