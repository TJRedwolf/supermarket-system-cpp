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
 * @brief 超市管理系统应用主控类，协调库存、账户、购物车与订单流水全流程。
 */
class SupermarketApp {
public:
    SupermarketApp();

    /**
     * @brief 启动交互式控制台主循环，并在顶层统一处理业务异常。
     */
    void run();

private:
    Inventory inventory_;             ///< 库存管理器（负责多态商品与 inventory.txt 持久化）
    AccountManager accountManager_;   ///< 账户管理器（负责多态用户与 VIP 自动升级）
    ShoppingCart cart_;               ///< 当前会话购物车（基于 std::list）
    OrderManager orderManager_;       ///< 订单管理器（负责小票、orders.txt 与营收统计）
    std::unique_ptr<User> currentUser_; ///< 当前已登录的用户多态指针

    // 各角色主菜单
    int selectRole() const;
    int userMenu() const;
    int adminMenu() const;

    // 认证与会话路由
    void handleRegister();
    void handleUserLogin();
    void handleAdminLogin();
    void runUserSession();
    void runAdminSession();

    // 顾客购物与订单流程
    void runCartMenu();
    void addToCart();
    void removeFromCart();
    void updateCartQuantity();
    void clearCart();
    void checkout();
    void viewOrderHistory() const;
    void handleChangePassword();

    // 管理员辅助功能
    void showLowStockAlert() const;
};

} // namespace supermarket

#endif // SUPERMARKET_APP_H
