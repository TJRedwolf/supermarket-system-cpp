#ifndef SUPERMARKET_APP_H
#define SUPERMARKET_APP_H

#include "AccountManager.h"
#include "Inventory.h"
#include "Order.h"
#include "ShoppingCart.h"
#include "User.h"

#include <functional>
#include <memory>
#include <string>

namespace supermarket {

/**
 * @brief 超市管理系统应用主控类：负责全部菜单与键盘交互，调度库存、账户、购物车与订单模块。
 *
 * 分层约定：Inventory / AccountManager / ShoppingCart / OrderManager 只管理数据和文件，
 * 不读取键盘输入；所有"提示用户输入 → 调用数据类 → 显示结果"的流程都写在本类中。
 */
class SupermarketApp {
public:
    SupermarketApp();

    /// 启动交互式控制台主循环
    void run();

private:
    Inventory inventory_;               ///< 库存管理器（多态商品与 inventory.txt）
    AccountManager accountManager_;     ///< 账户管理器（多态用户与 VIP 自动升级）
    ShoppingCart cart_;                 ///< 当前会话购物车（基于 std::list）
    OrderManager orderManager_;         ///< 订单管理器（小票、orders.txt 与营收统计）
    std::unique_ptr<User> currentUser_; ///< 当前已登录用户（未登录时为空）

    // 通用：执行一次菜单操作并统一捕获业务异常，返回 false 表示退出当前菜单
    static bool runSafely(const std::function<bool()>& action);
    void printSessionBar(const std::string& extraInfo) const;

    // 主菜单、登录注册与会话
    int selectRole() const;
    void handleRegister();
    void handleUserLogin();
    void handleAdminLogin();
    void runUserSession();
    void runAdminSession();
    void handleChangePassword();

    // 商品浏览与查询（顾客与管理员共用，showCost 决定是否显示进价）
    bool warnIfInventoryEmpty() const;
    SortMode chooseSortMode() const;
    void showProducts(bool showCost) const;
    void queryProducts(bool showCost) const;

    // 顾客：购物车、结算与历史订单
    void runCartMenu();
    void addToCart();
    void removeFromCart();
    void updateCartQuantity();
    void clearCart();
    void checkout();
    void viewOrderHistory() const;

    // 管理员：库存维护与预警
    void showLowStockAlert() const;
    void addProducts();
    void modifyProduct();
    void deleteProduct();
};

} // namespace supermarket

#endif // SUPERMARKET_APP_H
