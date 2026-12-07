#include "SupermarketApp.h"

#include "ConsoleUI.h"
#include "Exceptions.h"
#include "Templates.h"

#include <iomanip>
#include <iostream>
#include <string>

namespace supermarket {

SupermarketApp::SupermarketApp()
    : inventory_("inventory.txt")
    , accountManager_("users.txt")
    , cart_("cart.txt") {}

void SupermarketApp::run() {
    inventory_.load();
    accountManager_.loadUsers();

    if (!inventory_.empty()) {
        std::cout << "已加载" << inventory_.size() << "种商品\n\n";
    }

    std::cout << "*************************************\n";
    std::cout << "\t欢迎进入超市管理系统\n";
    std::cout << "*************************************\n";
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
                    std::cout << "欢迎下次使用\n";
                    ConsoleUI::pause();
                    return;
                }
            }
        } catch (const SupermarketException& e) {
            if (std::cin.eof()) {
                return;
            }
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

int SupermarketApp::selectRole() const {
    std::cout << "\n请选择操作：\n";
    std::cout << "1.用户注册\n";
    std::cout << "2.用户登录\n";
    std::cout << "3.管理员登录\n";
    std::cout << "4.退出系统\n";
    ConsoleUI::printSeparator(37, '-');
    return inputNumber<int>("请选择对应数字1-4：", 1, 4);
}

int SupermarketApp::userMenu() const {
    ConsoleUI::printHeader("用户菜单", 32);
    std::cout << "1.显示库存信息\n";
    std::cout << "2.查询商品\n";
    std::cout << "3.购物车\n";
    std::cout << "4.结算\n";
    std::cout << "5.修改密码\n";
    std::cout << "6.返回上级\n";
    ConsoleUI::printSeparator(37, '-');
    return inputNumber<int>("请选择对应数字1-6：", 1, 6);
}

int SupermarketApp::adminMenu() const {
    ConsoleUI::printHeader("管理员菜单", 32);
    std::cout << "1.建立库存信息\n";
    std::cout << "2.显示库存信息\n";
    std::cout << "3.查询商品\n";
    std::cout << "4.修改商品信息\n";
    std::cout << "5.删除商品\n";
    std::cout << "6.销售统计\n";
    std::cout << "7.返回上级\n";
    ConsoleUI::printSeparator(37, '-');
    return inputNumber<int>("请选择对应数字1-7：", 1, 7);
}

void SupermarketApp::handleRegister() {
    std::string username = ConsoleUI::inputString("请输入用户名：");
    if (accountManager_.userExists(username)) {
        std::cout << "用户名已存在！\n";
        return;
    }
    std::string password = ConsoleUI::inputString("请输入密码：");
    if (accountManager_.registerUser(username, password)) {
        std::cout << "注册成功！\n";
    } else {
        std::cout << "用户名已存在！\n";
    }
}

void SupermarketApp::handleUserLogin() {
    std::string username = ConsoleUI::inputString("请输入用户名：");
    std::string password = ConsoleUI::inputString("请输入密码：");
    std::unique_ptr<User> user = accountManager_.login(username, password);
    if (!user) {
        std::cout << "用户名或密码错误！\n";
        return;
    }
    if (user->isAdmin()) {
        accountManager_.logout();
        std::cout << "该账号为管理员账号，请从“管理员登录”入口登录！\n";
        return;
    }
    currentUser_ = std::move(user);
    std::cout << "登录成功！欢迎 " << currentUser_->getUsername() << "！\n";
    currentUser_->showRoleBanner();
    cart_.load(currentUser_->getUsername());
    ConsoleUI::loading();
    ConsoleUI::clear();

    runUserSession();

    cart_.save();
    cart_.clear();
    accountManager_.logout();
    currentUser_.reset();
}

void SupermarketApp::handleAdminLogin() {
    std::string password = ConsoleUI::inputString("请输入管理员密码：");
    if (password != "admin") {
        std::cout << "密码错误！\n";
        return;
    }
    std::cout << "管理员登录成功！\n";
    ConsoleUI::loading();
    ConsoleUI::clear();

    runAdminSession();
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
                handleChangePassword();
            } else if (choice == 6) {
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
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

void SupermarketApp::runAdminSession() {
    std::size_t lowStock = inventory_.countLowStock(10);
    if (lowStock > 0) {
        std::cout << "[库存预警] 当前有 " << lowStock << " 种商品库存低于 10 件，请及时补货！\n";
    }
    while (true) {
        try {
            int choice = adminMenu();
            if (choice == 1) {
                inventory_.interactiveAdd();
            } else if (choice == 2) {
                inventory_.showAdminProducts(true);
            } else if (choice == 3) {
                inventory_.interactiveQueryAdmin();
            } else if (choice == 4) {
                inventory_.interactiveModify();
            } else if (choice == 5) {
                inventory_.interactiveDelete();
            } else if (choice == 6) {
                inventory_.showSalesReport();
            } else if (choice == 7) {
                ConsoleUI::clear();
                return;
            }
        } catch (const SupermarketException& e) {
            if (std::cin.eof()) {
                return;
            }
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

void SupermarketApp::runCartMenu() {
    while (true) {
        try {
            ConsoleUI::printHeader("购物车", 30);
            std::cout << "1.购物\n";
            std::cout << "2.查看当前购物车\n";
            std::cout << "3.删除商品\n";
            std::cout << "4.修改数量\n";
            std::cout << "5.清空购物车\n";
            std::cout << "6.退出购物车\n";
            int choice = ConsoleUI::inputInt("请选择对应数字1-6：", 1, 6);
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
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

void SupermarketApp::addToCart() {
    if (inventory_.empty()) {
        std::cout << "当前暂无可购买商品！\n";
        return;
    }
    inventory_.showUserProducts(false);
    int productId = ConsoleUI::inputInt("请输入要购买的商品货号：");
    const Product* product = inventory_.findById(productId);
    if (product == nullptr) {
        std::cout << "未找到该商品！\n";
        return;
    }
    if (product->getStock() <= 0) {
        std::cout << "该商品已售罄！\n";
        return;
    }
    int quantity = ConsoleUI::inputInt("请输入购买数量：", 1, product->getStock());
    cart_.addItem(product->getId(),
                  product->getName(),
                  product->getSellPrice(),
                  quantity,
                  product->getStock());
    cart_.save();
    std::cout << "已加入购物车！\n";
}

void SupermarketApp::removeFromCart() {
    if (cart_.isEmpty()) {
        std::cout << "购物车为空！\n";
        return;
    }
    cart_.display("购物车");
    int index = ConsoleUI::inputInt(
        "请输入要删除的商品序号：", 1, static_cast<int>(cart_.size()));
    cart_.removeItemByIndex(static_cast<std::size_t>(index));
    cart_.save();
    std::cout << "已从购物车删除！\n";
}

void SupermarketApp::updateCartQuantity() {
    if (cart_.isEmpty()) {
        std::cout << "购物车为空！\n";
        return;
    }
    cart_.display("购物车");
    int index = ConsoleUI::inputInt(
        "请输入要修改的商品序号：", 1, static_cast<int>(cart_.size()));
    const CartItem& item = cart_.getItemAt(static_cast<std::size_t>(index));
    const Product* product = inventory_.findById(item.getProductId());
    int availableStock = (product != nullptr) ? product->getStock() : -1;
    int newQuantity = ConsoleUI::inputInt("请输入新的数量：");
    cart_.updateQuantityByIndex(static_cast<std::size_t>(index), newQuantity, availableStock);
    cart_.save();
    std::cout << "数量已修改！\n";
}

void SupermarketApp::clearCart() {
    if (cart_.isEmpty()) {
        std::cout << "购物车为空！\n";
        return;
    }
    char confirm = ConsoleUI::inputChar("确认清空购物车？(y/n)：");
    if (confirm == 'y' || confirm == 'Y') {
        cart_.clear();
        cart_.save();
        std::cout << "购物车已清空！\n";
    } else {
        std::cout << "已取消清空。\n";
    }
}

void SupermarketApp::checkout() {
    if (cart_.isEmpty()) {
        std::cout << "购物车为空，无法结算！\n";
        return;
    }
    double rawTotal = 0.0;
    for (const auto& item : cart_.getItems()) {
        const Product* product = inventory_.findById(item.getProductId());
        if (product == nullptr || item.getQuantity() > product->getStock()) {
            std::cout << "购物车中有商品库存不足，无法结算！\n";
            return;
        }
        rawTotal += product->calcSalePrice(item.getQuantity());
    }

    cart_.display("结算清单");
    double discountRate = currentUser_ ? currentUser_->getDiscountRate() : 1.0;
    double payable = rawTotal * discountRate;
    std::cout << std::fixed << std::setprecision(2);
    if (rawTotal < cart_.getTotalAmount() - 1e-6) {
        std::cout << "商品活动优惠后小计：" << rawTotal << " 元\n";
    }
    if (discountRate < 1.0 && currentUser_) {
        std::cout << "会员身份 [" << currentUser_->getRoleName() << "] 享 "
                  << static_cast<int>(discountRate * 100 + 0.5) << "% 折扣\n";
    }
    std::cout << "应付金额：" << payable << " 元\n";
    double pay = inputNumber<double>("请输入实付金额：");
    if (pay < payable) {
        std::cout << "金额不足，交易取消，购物车保留。\n";
        return;
    }

    for (const auto& item : cart_.getItems()) {
        inventory_.purchaseProduct(item.getProductId(), item.getQuantity());
    }

    if (currentUser_) {
        std::string prevRole = currentUser_->getRoleCode();
        currentUser_ = accountManager_.recordPurchase(currentUser_->getUsername(), payable);
        if (currentUser_ && prevRole != "VIP" && currentUser_->getRoleCode() == "VIP") {
            std::cout << "恭喜您累计消费达到升级条件，已自动升级为："
                      << currentUser_->getRoleName() << "！\n";
        }
    }

    std::cout << std::fixed << std::setprecision(2)
              << "找零：" << (pay - payable) << " 元\n";
    std::cout << "结算成功，感谢您的光临！\n";

    cart_.clear();
    cart_.save();
    inventory_.save();
}

void SupermarketApp::handleChangePassword() {
    std::string oldPassword = ConsoleUI::inputString("请输入原密码：");
    std::string newPassword = ConsoleUI::inputString("请输入新密码：");
    std::string confirmPassword = ConsoleUI::inputString("请再次输入新密码：");
    if (accountManager_.changePassword(oldPassword, newPassword, confirmPassword)) {
        std::cout << "密码修改成功！\n";
    } else {
        std::cout << "原密码错误！\n";
    }
}

} // namespace supermarket
