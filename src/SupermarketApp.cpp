#include "SupermarketApp.h"

#include "ConsoleUI.h"
#include "Exceptions.h"
#include "Templates.h"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace supermarket {

SupermarketApp::SupermarketApp()
    : inventory_("inventory.txt")
    , accountManager_("users.txt")
    , cart_("cart.txt")
    , orderManager_("orders.txt") {}

void SupermarketApp::run() {
    // 依次加载库存、账户与历史订单；单个数据文件异常时跳过损坏记录并提示恢复
    try {
        inventory_.load();
    } catch (const SupermarketException& e) {
        ConsoleUI::printWarning(std::string("加载库存数据时遇到异常，已跳过异常记录：") + e.what());
    }
    try {
        accountManager_.loadUsers();
    } catch (const SupermarketException& e) {
        ConsoleUI::printWarning(std::string("加载用户数据时遇到异常，已跳过异常记录：") + e.what());
    }
    try {
        orderManager_.load();
    } catch (const SupermarketException& e) {
        ConsoleUI::printWarning(std::string("加载历史订单时遇到异常，已跳过异常记录：") + e.what());
    }

    if (!inventory_.empty()) {
        ConsoleUI::printSuccess("已加载 " + std::to_string(inventory_.size()) + " 种商品。");
    } else {
        ConsoleUI::printWarning("当前库存为空，请先由管理员录入商品。");
    }

    std::cout << ConsoleUI::titleText("*************************************") << "\n";
    std::cout << ConsoleUI::titleText("        欢迎进入超市管理系统         ") << "\n";
    std::cout << ConsoleUI::titleText("*************************************") << "\n";
    ConsoleUI::loading();
    ConsoleUI::clear();

    while (true) {
        try {
            int role = selectRole();
            if (role == 1) {
                handleRegister();
            } else if (role == 2) {
                handleUserLogin();
            } else if (role == 3) {
                handleAdminLogin();
            } else if (role == 4) {
                char confirm = ConsoleUI::inputChar("确认退出系统吗？(y/n)：");
                if (confirm == 'y' || confirm == 'Y') {
                    if (accountManager_.isLoggedIn()) {
                        cart_.save();
                    }
                    inventory_.save();
                    ConsoleUI::printSuccess("欢迎下次使用，再见！");
                    ConsoleUI::pause();
                    return;
                }
            }
        } catch (const SupermarketException& e) {
            if (std::cin.eof()) {
                return;
            }
            ConsoleUI::printError(std::string("操作失败：") + e.what());
        }
    }
}

int SupermarketApp::selectRole() const {
    ConsoleUI::printStatusBar(
        "超市管理系统",
        "未登录",
        "访客",
        "在售商品: " + std::to_string(inventory_.size()) + " 种 | 历史订单: " +
            std::to_string(orderManager_.getOrderCount()) + " 笔");
    std::cout << "1. 用户注册\n";
    std::cout << "2. 用户登录\n";
    std::cout << "3. 管理员登录\n";
    std::cout << "4. 退出系统\n";
    ConsoleUI::printSeparator(40, '-');
    return inputNumber<int>("请选择对应数字 1-4：", 1, 4);
}

int SupermarketApp::userMenu() const {
    const std::string roleName = currentUser_ ? currentUser_->getRoleName() : "普通顾客";
    const std::string username = currentUser_ ? currentUser_->getUsername() : "访客";
    ConsoleUI::printStatusBar(
        "超市管理系统",
        roleName,
        username,
        "购物车: " + std::to_string(cart_.size()) + " 项");
    ConsoleUI::printHeader("用户菜单", 36);
    std::cout << "1. 显示库存信息\n";
    std::cout << "2. 查询商品\n";
    std::cout << "3. 购物车\n";
    std::cout << "4. 结算\n";
    std::cout << "5. 查看历史订单\n";
    std::cout << "6. 修改密码\n";
    std::cout << "7. 返回上级\n";
    ConsoleUI::printSeparator(40, '-');
    return inputNumber<int>("请选择对应数字 1-7：", 1, 7);
}

int SupermarketApp::adminMenu() const {
    const std::size_t lowCount = inventory_.countLowStock(Inventory::kDefaultLowStockThreshold);
    const std::string roleName = currentUser_ ? currentUser_->getRoleName() : "管理员";
    const std::string username = currentUser_ ? currentUser_->getUsername() : "admin";
    ConsoleUI::printStatusBar(
        "超市管理系统",
        roleName,
        username,
        "低库存预警(<" + std::to_string(Inventory::kDefaultLowStockThreshold) + "): " +
            std::to_string(lowCount) + " 种");
    ConsoleUI::printHeader("管理员菜单", 36);
    std::cout << "1. 建立库存信息\n";
    std::cout << "2. 显示库存信息\n";
    std::cout << "3. 查询商品\n";
    std::cout << "4. 修改商品信息\n";
    std::cout << "5. 删除商品\n";
    std::cout << "6. 销售统计\n";
    std::cout << "7. 订单流水与分类营收统计\n";
    std::cout << "8. 修改密码\n";
    std::cout << "9. 返回上级\n";
    ConsoleUI::printSeparator(40, '-');
    return inputNumber<int>("请选择对应数字 1-9：", 1, 9);
}

void SupermarketApp::handleRegister() {
    std::string username = ConsoleUI::inputString("请输入用户名：");
    if (accountManager_.userExists(username)) {
        ConsoleUI::printWarning("用户名已存在！");
        return;
    }
    std::string password = ConsoleUI::inputString("请输入密码：");
    if (accountManager_.registerUser(username, password)) {
        ConsoleUI::printSuccess("注册成功！");
    } else {
        ConsoleUI::printWarning("用户名已存在！");
    }
}

void SupermarketApp::handleUserLogin() {
    std::string username = ConsoleUI::inputString("请输入用户名：");
    std::string password = ConsoleUI::inputString("请输入密码：");
    std::unique_ptr<User> user = accountManager_.login(username, password);
    if (!user) {
        ConsoleUI::printError("用户名或密码错误！");
        return;
    }
    if (user->isAdmin()) {
        accountManager_.logout();
        ConsoleUI::printWarning("该账号为管理员账号，请从“管理员登录”入口登录！");
        return;
    }
    currentUser_ = std::move(user);
    ConsoleUI::printSuccess("登录成功！欢迎 " + currentUser_->getUsername() + "！");
    currentUser_->showRoleBanner();
    try {
        cart_.load(currentUser_->getUsername());
    } catch (const SupermarketException& e) {
        ConsoleUI::printWarning(std::string("读取购物车时出现异常，已重置为空购物车：") + e.what());
        cart_.clear();
    }
    ConsoleUI::loading();
    ConsoleUI::clear();

    runUserSession();

    try {
        cart_.save();
    } catch (const SupermarketException& e) {
        ConsoleUI::printError(std::string("保存购物车失败：") + e.what());
    }
    cart_.clear();
    accountManager_.logout();
    currentUser_.reset();
}

void SupermarketApp::handleAdminLogin() {
    std::string username = ConsoleUI::inputString("请输入管理员账号（直接回车默认 admin）：", true);
    if (username.empty()) {
        username = "admin";
    }
    std::string password = ConsoleUI::inputString("请输入管理员密码：");
    std::unique_ptr<User> user = accountManager_.login(username, password);
    if (!user) {
        ConsoleUI::printError("管理员账号或密码错误！");
        return;
    }
    if (!user->isAdmin()) {
        accountManager_.logout();
        ConsoleUI::printWarning("该账号不是管理员账号，请使用“用户登录”入口！");
        return;
    }

    currentUser_ = std::move(user);
    ConsoleUI::printSuccess("管理员登录成功！");
    currentUser_->showRoleBanner();
    ConsoleUI::loading();
    ConsoleUI::clear();

    runAdminSession();

    accountManager_.logout();
    currentUser_.reset();
}

void SupermarketApp::runUserSession() {
    while (true) {
        try {
            int choice = userMenu();
            if (choice == 1) {
                inventory_.showUserProducts(true);
            } else if (choice == 2) {
                inventory_.interactiveQueryUser();
            } else if (choice == 3) {
                runCartMenu();
            } else if (choice == 4) {
                checkout();
            } else if (choice == 5) {
                viewOrderHistory();
            } else if (choice == 6) {
                handleChangePassword();
            } else if (choice == 7) {
                char confirm = ConsoleUI::inputChar("确认返回上级吗？(y/n)：");
                if (confirm == 'y' || confirm == 'Y') {
                    ConsoleUI::clear();
                    return;
                }
            }
        } catch (const SupermarketException& e) {
            if (std::cin.eof()) {
                return;
            }
            ConsoleUI::printError(std::string("操作失败：") + e.what());
        }
    }
}

void SupermarketApp::showLowStockAlert() const {
    // 管理员登录首页自动检索低于阈值的商品，并以 Unicode 表格高亮展示
    std::vector<const Product*> lowStockItems =
        inventory_.getLowStockProducts(Inventory::kDefaultLowStockThreshold);
    if (lowStockItems.empty()) {
        ConsoleUI::printSuccess("当前所有商品库存充足（均 >= " +
                                std::to_string(Inventory::kDefaultLowStockThreshold) + " 件）。");
        return;
    }

    ConsoleUI::printWarning("库存预警：当前共有 " + std::to_string(lowStockItems.size()) +
                            " 种商品库存低于 " +
                            std::to_string(Inventory::kDefaultLowStockThreshold) +
                            " 件，请及时补货！");

    std::vector<TableColumn> columns = {
        {"货号", 6, Align::Right},
        {"商品名称", 16, Align::Left},
        {"类别", 10, Align::Center},
        {"当前库存", 10, Align::Right},
        {"售价(元)", 10, Align::Right}
    };
    std::vector<std::vector<std::string>> rows;
    rows.reserve(lowStockItems.size());
    for (const Product* p : lowStockItems) {
        if (p == nullptr) {
            continue;
        }
        std::string stockText = std::to_string(p->getStock());
        std::string coloredStock = (p->getStock() <= 0)
            ? ConsoleUI::errorText(stockText)
            : ConsoleUI::warningText(stockText);
        rows.push_back({
            std::to_string(p->getId()),
            p->getName(),
            p->getCategory(),
            coloredStock,
            ConsoleUI::formatMoney(p->getSellPrice())
        });
    }
    ConsoleUI::printTable(columns, rows);
}

void SupermarketApp::runAdminSession() {
    showLowStockAlert();
    while (true) {
        try {
            int choice = adminMenu();
            if (choice == 1) {
                inventory_.interactiveAdd();
                inventory_.save();
            } else if (choice == 2) {
                inventory_.showAdminProducts(true);
            } else if (choice == 3) {
                inventory_.interactiveQueryAdmin();
            } else if (choice == 4) {
                inventory_.interactiveModify();
                inventory_.save();
            } else if (choice == 5) {
                inventory_.interactiveDelete();
                inventory_.save();
            } else if (choice == 6) {
                inventory_.showSalesReport();
            } else if (choice == 7) {
                orderManager_.printRevenueReport();
            } else if (choice == 8) {
                handleChangePassword();
            } else if (choice == 9) {
                ConsoleUI::clear();
                return;
            }
        } catch (const SupermarketException& e) {
            if (std::cin.eof()) {
                return;
            }
            ConsoleUI::printError(std::string("操作失败：") + e.what());
        }
    }
}

void SupermarketApp::runCartMenu() {
    while (true) {
        try {
            const std::string roleName = currentUser_ ? currentUser_->getRoleName() : "普通顾客";
            const std::string username = currentUser_ ? currentUser_->getUsername() : "访客";
            ConsoleUI::printStatusBar(
                "超市管理系统",
                roleName,
                username,
                "购物车商品: " + std::to_string(cart_.size()) + " 项");
            ConsoleUI::printHeader("购物车", 36);
            std::cout << "1. 购物\n";
            std::cout << "2. 查看当前购物车\n";
            std::cout << "3. 删除商品\n";
            std::cout << "4. 修改数量\n";
            std::cout << "5. 清空购物车\n";
            std::cout << "6. 退出购物车\n";
            ConsoleUI::printSeparator(40, '-');
            int choice = inputNumber<int>("请选择对应数字 1-6：", 1, 6);
            if (choice == 1) {
                addToCart();
            } else if (choice == 2) {
                cart_.display("购物车");
            } else if (choice == 3) {
                removeFromCart();
            } else if (choice == 4) {
                updateCartQuantity();
            } else if (choice == 5) {
                clearCart();
            } else if (choice == 6) {
                return;
            }
        } catch (const SupermarketException& e) {
            if (std::cin.eof()) {
                return;
            }
            ConsoleUI::printError(std::string("操作失败：") + e.what());
        }
    }
}

void SupermarketApp::addToCart() {
    if (inventory_.empty()) {
        ConsoleUI::printWarning("当前暂无可购买商品！");
        return;
    }
    inventory_.showUserProducts(false);
    int productId = ConsoleUI::inputInt("请输入要购买的商品货号：");
    const Product* product = inventory_.findById(productId);
    if (product == nullptr) {
        ConsoleUI::printWarning("未找到该商品！");
        return;
    }
    if (product->getStock() <= 0) {
        ConsoleUI::printWarning("该商品已售罄！");
        return;
    }
    const int inCart = cart_.getItemQuantity(product->getId());
    const int remaining = product->getStock() - inCart;
    if (remaining <= 0) {
        ConsoleUI::printWarning("该商品在购物车中的数量已达库存上限！");
        return;
    }
    int quantity = ConsoleUI::inputInt("请输入购买数量：", 1, remaining);
    cart_.addItem(product->getId(),
                  product->getName(),
                  product->getSellPrice(),
                  quantity,
                  product->getStock());
    cart_.save();
    ConsoleUI::printSuccess("已加入购物车！");
}

void SupermarketApp::removeFromCart() {
    if (cart_.isEmpty()) {
        ConsoleUI::printWarning("购物车为空！");
        return;
    }
    cart_.display("购物车");
    int index = ConsoleUI::inputInt(
        "请输入要删除的商品序号：", 1, static_cast<int>(cart_.size()));
    cart_.removeItemByIndex(static_cast<std::size_t>(index));
    cart_.save();
    ConsoleUI::printSuccess("已从购物车删除！");
}

void SupermarketApp::updateCartQuantity() {
    if (cart_.isEmpty()) {
        ConsoleUI::printWarning("购物车为空！");
        return;
    }
    cart_.display("购物车");
    int index = ConsoleUI::inputInt(
        "请输入要修改的商品序号：", 1, static_cast<int>(cart_.size()));
    const CartItem& item = cart_.getItemAt(static_cast<std::size_t>(index));
    const Product* product = inventory_.findById(item.getProductId());
    if (product == nullptr) {
        ConsoleUI::printWarning("该商品已下架，请先从购物车删除！");
        return;
    }
    if (product->getStock() <= 0) {
        ConsoleUI::printWarning("该商品已售罄，请先从购物车删除！");
        return;
    }
    int newQuantity = ConsoleUI::inputInt("请输入新的数量：", 1, product->getStock());
    cart_.updateQuantityByIndex(static_cast<std::size_t>(index), newQuantity, product->getStock());
    cart_.save();
    ConsoleUI::printSuccess("数量已修改！");
}

void SupermarketApp::clearCart() {
    if (cart_.isEmpty()) {
        ConsoleUI::printWarning("购物车为空！");
        return;
    }
    char confirm = ConsoleUI::inputChar("确认清空购物车？(y/n)：");
    if (confirm == 'y' || confirm == 'Y') {
        cart_.clear();
        cart_.save();
        ConsoleUI::printSuccess("购物车已清空！");
    } else {
        ConsoleUI::printWarning("已取消清空。");
    }
}

void SupermarketApp::checkout() {
    if (cart_.isEmpty()) {
        ConsoleUI::printWarning("购物车为空，无法结算！");
        return;
    }
    if (inventory_.empty()) {
        ConsoleUI::printError("当前库存为空，无法完成结算！");
        return;
    }

    // 预检阶段：在扣减任何库存前先校验商品存在性、库存充足性，并用最新库存单价刷新购物车
    double rawTotal = 0.0;
    bool cartSynced = false;
    std::vector<OrderItem> orderItems;
    orderItems.reserve(cart_.size());

    for (const auto& item : cart_.getItems()) {
        const Product* product = inventory_.findById(item.getProductId());
        if (product == nullptr) {
            ConsoleUI::printError("商品 [" + item.getProductName() + "] 已下架，无法结算，请先移出购物车！");
            return;
        }
        if (item.getQuantity() > product->getStock()) {
            ConsoleUI::printError("商品 [" + product->getName() + "] 库存不足（剩余 " +
                                  std::to_string(product->getStock()) + " 件），无法结算！");
            return;
        }
        if (cart_.syncItemInfo(product->getId(), product->getName(), product->getSellPrice())) {
            cartSynced = true;
        }
        double lineTotal = product->calcSalePrice(item.getQuantity());
        rawTotal += lineTotal;

        OrderItem orderItem;
        orderItem.productId = product->getId();
        orderItem.productName = product->getName();
        orderItem.category = product->getCategory();
        orderItem.unitPrice = product->getSellPrice();
        orderItem.quantity = item.getQuantity();
        orderItem.lineTotal = lineTotal;
        orderItems.push_back(std::move(orderItem));
    }
    if (cartSynced) {
        ConsoleUI::printWarning("检测到部分商品价格或名称已更新，已同步最新价格至结算清单。");
    }

    cart_.display("结算清单");
    const double originalTotal = cart_.getTotalAmount();
    const double discountRate = currentUser_ ? currentUser_->getDiscountRate() : 1.0;
    const double payable = rawTotal * discountRate;
    if (rawTotal < originalTotal - 1e-6) {
        std::cout << ConsoleUI::highlightText("商品活动优惠后小计：" + ConsoleUI::formatMoney(rawTotal) + " 元")
                  << "\n";
    }
    if (discountRate < 1.0 && currentUser_) {
        std::cout << ConsoleUI::highlightText(
                         "会员身份 [" + currentUser_->getRoleName() + "] 享 " +
                         std::to_string(static_cast<int>(discountRate * 100 + 0.5)) + "% 折扣")
                  << "\n";
    }
    std::cout << ConsoleUI::titleText("应付金额：" + ConsoleUI::formatMoney(payable) + " 元") << "\n";
    double pay = inputNumber<double>("请输入实付金额：", 0.0, 1e9);
    if (pay + 1e-6 < payable) {
        ConsoleUI::printWarning("金额不足，交易取消，购物车保留。");
        return;
    }

    // 事务执行阶段：记录已扣减库存并备份购物车，优先落盘关键库存；任意步骤失败时回滚库存与内存购物车
    std::vector<std::pair<int, int>> deducted;
    deducted.reserve(cart_.size());
    const std::list<CartItem> cartBackup = cart_.getItems();
    const std::string buyerName = currentUser_ ? currentUser_->getUsername() : "guest";
    std::unique_ptr<User> updatedUser;
    Order order;
    bool inventorySaved = false;

    try {
        for (const auto& item : cart_.getItems()) {
            inventory_.purchaseProduct(item.getProductId(), item.getQuantity());
            deducted.emplace_back(item.getProductId(), item.getQuantity());
        }
        inventory_.save();
        inventorySaved = true;

        if (currentUser_) {
            updatedUser = accountManager_.recordPurchase(buyerName, payable);
        }

        order = orderManager_.createOrder(buyerName, std::move(orderItems), originalTotal, payable);
        cart_.clear();
        cart_.save();
    } catch (...) {
        for (const auto& entry : deducted) {
            if (Product* p = inventory_.findById(entry.first)) {
                p->restoreStock(entry.second);
            }
        }
        if (inventorySaved) {
            try {
                inventory_.save();
            } catch (...) {
            }
        }
        if (cart_.isEmpty() && !cartBackup.empty()) {
            for (const auto& item : cartBackup) {
                cart_ += item;
            }
        }
        throw;
    }

    if (currentUser_ && updatedUser) {
        std::string prevRole = currentUser_->getRoleCode();
        currentUser_ = std::move(updatedUser);
        if (prevRole != "VIP" && currentUser_->getRoleCode() == "VIP") {
            ConsoleUI::printSuccess("恭喜您累计消费达到升级条件，已自动升级为：" +
                                    currentUser_->getRoleName() + "！");
        }
    }

    order.printReceipt();
    std::cout << "找零：" << ConsoleUI::formatMoney(pay - payable) << " 元\n";
    ConsoleUI::printSuccess("结算成功，感谢您的光临！");
}

void SupermarketApp::viewOrderHistory() const {
    if (!currentUser_) {
        ConsoleUI::printWarning("请先登录后查看历史订单。");
        return;
    }
    std::vector<Order> orders = orderManager_.getOrdersByUser(currentUser_->getUsername());
    if (orders.empty()) {
        ConsoleUI::printWarning("您暂无历史订单记录。");
        return;
    }

    // 使用泛型分页视图 PagedView<Order> 展示历史订单（每页 3 笔）
    PagedView<Order> pager(std::move(orders), 3);
    pager.runInteractive(
        [](const Order& order, std::size_t index) {
            std::cout << ConsoleUI::titleText("[订单 #" + std::to_string(index) + "]") << "\n";
            order.printReceipt();
        },
        "历史订单记录 (" + currentUser_->getUsername() + ")");
}

void SupermarketApp::handleChangePassword() {
    std::string oldPassword = ConsoleUI::inputString("请输入原密码：");
    std::string newPassword = ConsoleUI::inputString("请输入新密码：");
    std::string confirmPassword = ConsoleUI::inputString("请再次输入新密码：");
    if (accountManager_.changePassword(oldPassword, newPassword, confirmPassword)) {
        if (currentUser_) {
            currentUser_->setPassword(newPassword);
        }
        ConsoleUI::printSuccess("密码修改成功！");
    } else {
        ConsoleUI::printError("原密码错误！");
    }
}

} // namespace supermarket
