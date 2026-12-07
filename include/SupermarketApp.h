#ifndef SUPERMARKET_APP_H
#define SUPERMARKET_APP_H

#include "AccountManager.h"
#include "Inventory.h"
#include "Order.h"
#include "ShoppingCart.h"
#include "User.h"

#include <memory>

namespace supermarket {

/**
 * @brief Top-level application controller coordinating inventory, accounts, and cart workflows.
 */
class SupermarketApp {
public:
    SupermarketApp();

    /**
     * @brief Starts the interactive console application loop.
     */
    void run();

private:
    Inventory inventory_;
    AccountManager accountManager_;
    ShoppingCart cart_;
    OrderManager orderManager_;
    std::unique_ptr<User> currentUser_;

    // Menus
    int selectRole() const;
    int userMenu() const;
    int adminMenu() const;

    // Auth & role sessions
    void handleRegister();
    void handleUserLogin();
    void handleAdminLogin();
    void runUserSession();
    void runAdminSession();

    // User workflows
    void runCartMenu();
    void addToCart();
    void removeFromCart();
    void updateCartQuantity();
    void clearCart();
    void checkout();
    void viewOrderHistory() const;
    void handleChangePassword();

    // Admin helpers
    void showLowStockAlert() const;
};

} // namespace supermarket

#endif // SUPERMARKET_APP_H
