#include "SupermarketApp.h"
#include "ConsoleUI.h"
#include "Exceptions.h"
#include "ProductTypes.h"
#include "Templates.h"

#include <cctype>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace supermarket {

namespace {

// 录入商品时的取值上限
constexpr double kMaxPrice = 1e9;
constexpr int kMaxStock = 1000000;
constexpr int kMaxShelfLifeDays = 3650;
constexpr int kMaxVolumeMl = 50000;
constexpr std::size_t kProductPageSize = 8;
constexpr std::size_t kOrderPageSize = 3;

/// 读取一个不含空白字符的词（品名、规格会以空格分隔写入文件，因此不允许含空格）
std::string inputNoSpace(const std::string& prompt, const std::string& fieldName) {
    while (true) {
        std::string value = ConsoleUI::inputString(prompt);
        bool hasSpace = false;
        for (unsigned char ch : value) {
            if (std::isspace(ch)) hasSpace = true;
        }
        if (!hasSpace) return value;
        ConsoleUI::printWarning(fieldName + "不能包含空白字符，请重新输入。");
    }
}

} // namespace

SupermarketApp::SupermarketApp()
    : inventory_("inventory.txt"), accountManager_("users.txt"), cart_("cart.txt"), orderManager_("orders.txt") {}

// ======================== 通用 ========================

bool SupermarketApp::runSafely(const std::function<bool()>& action) {
    try {
        return action();
    } catch (const SupermarketException& e) {
        if (std::cin.eof()) return false;  // 输入流已结束（如管道输入用完），退出当前菜单
        ConsoleUI::printError(std::string("操作失败：") + e.what());
        return true;
    }
}

void SupermarketApp::printSessionBar(const std::string& extraInfo) const {
    ConsoleUI::printStatusBar("超市管理系统", currentUser_->getRoleName(), currentUser_->getUsername(), extraInfo);
}

// ======================== 主菜单与登录 ========================

void SupermarketApp::run() {
    inventory_.load();
    accountManager_.loadUsers();
    orderManager_.load();

    if (!inventory_.empty()) {
        ConsoleUI::printSuccess("已加载 " + std::to_string(inventory_.size()) + " 种商品。");
    } else {
        ConsoleUI::printWarning("当前库存为空，请先由管理员录入商品。");
    }
    std::cout << ConsoleUI::titleText("*************************************") << "\n"
              << ConsoleUI::titleText("        欢迎进入超市管理系统         ") << "\n"
              << ConsoleUI::titleText("*************************************") << "\n";
    ConsoleUI::loading();
    ConsoleUI::clear();

    bool running = true;
    while (running) {
        running = runSafely([this] {
            switch (selectRole()) {
                case 1: handleRegister(); break;
                case 2: handleUserLogin(); break;
                case 3: handleAdminLogin(); break;
                case 4:
                    if (ConsoleUI::confirm("确认退出系统吗？(y/n)：")) {
                        inventory_.save();
                        ConsoleUI::printSuccess("欢迎下次使用，再见！");
                        ConsoleUI::pause();
                        return false;
                    }
                    break;
            }
            return true;
        });
    }
}

int SupermarketApp::selectRole() const {
    ConsoleUI::printStatusBar("超市管理系统", "未登录", "访客",
        "在售商品: " + std::to_string(inventory_.size()) + " 种 | 历史订单: " +
        std::to_string(orderManager_.getOrderCount()) + " 笔");
    std::cout << "1. 用户注册\n2. 用户登录\n3. 管理员登录\n4. 退出系统\n";
    ConsoleUI::printSeparator(40, '-');
    return inputNumber<int>("请选择对应数字 1-4：", 1, 4);
}

void SupermarketApp::handleRegister() {
    std::string username = ConsoleUI::inputString("请输入用户名：");
    if (accountManager_.userExists(username)) {
        ConsoleUI::printWarning("用户名已存在！");
        return;
    }
    accountManager_.registerUser(username, ConsoleUI::inputString("请输入密码："));
    ConsoleUI::printSuccess("注册成功！");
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
        ConsoleUI::printWarning("该账号为管理员账号，请从“管理员登录”入口登录！");
        return;
    }
    currentUser_ = std::move(user);
    ConsoleUI::printSuccess("登录成功！欢迎 " + currentUser_->getUsername() + "！");
    currentUser_->showRoleBanner();
    cart_.load(currentUser_->getUsername());
    ConsoleUI::loading();
    ConsoleUI::clear();

    runUserSession();

    cart_.save();
    cart_.clear();
    currentUser_.reset();
}

void SupermarketApp::handleAdminLogin() {
    std::string username = ConsoleUI::inputString("请输入管理员账号（直接回车默认 admin）：", true);
    if (username.empty()) username = "admin";
    std::string password = ConsoleUI::inputString("请输入管理员密码：");
    std::unique_ptr<User> user = accountManager_.login(username, password);
    if (!user) {
        ConsoleUI::printError("管理员账号或密码错误！");
        return;
    }
    if (!user->isAdmin()) {
        ConsoleUI::printWarning("该账号不是管理员账号，请使用“用户登录”入口！");
        return;
    }
    currentUser_ = std::move(user);
    ConsoleUI::printSuccess("管理员登录成功！");
    currentUser_->showRoleBanner();
    ConsoleUI::loading();
    ConsoleUI::clear();

    runAdminSession();

    currentUser_.reset();
}

void SupermarketApp::runUserSession() {
    bool running = true;
    while (running) {
        running = runSafely([this] {
            printSessionBar("购物车: " + std::to_string(cart_.size()) + " 项");
            ConsoleUI::printHeader("用户菜单", 36);
            std::cout << "1. 显示库存信息\n2. 查询商品\n3. 购物车\n4. 结算\n5. 查看历史订单\n6. 修改密码\n7. 返回上级\n";
            ConsoleUI::printSeparator(40, '-');
            switch (inputNumber<int>("请选择对应数字 1-7：", 1, 7)) {
                case 1: showProducts(false); break;
                case 2: queryProducts(false); break;
                case 3: runCartMenu(); break;
                case 4: checkout(); break;
                case 5: viewOrderHistory(); break;
                case 6: handleChangePassword(); break;
                case 7:
                    if (ConsoleUI::confirm("确认返回上级吗？(y/n)：")) {
                        ConsoleUI::clear();
                        return false;
                    }
                    break;
            }
            return true;
        });
    }
}

void SupermarketApp::runAdminSession() {
    showLowStockAlert();
    bool running = true;
    while (running) {
        running = runSafely([this] {
            printSessionBar("低库存预警(<" + std::to_string(Inventory::kDefaultLowStockThreshold) + "): " +
                            std::to_string(inventory_.countLowStock()) + " 种");
            ConsoleUI::printHeader("管理员菜单", 36);
            std::cout << "1. 建立库存信息\n2. 显示库存信息\n3. 查询商品\n4. 修改商品信息\n5. 删除商品\n"
                      << "6. 销售统计\n7. 订单流水与分类营收统计\n8. 修改密码\n9. 返回上级\n";
            ConsoleUI::printSeparator(40, '-');
            switch (inputNumber<int>("请选择对应数字 1-9：", 1, 9)) {
                case 1: addProducts(); break;
                case 2: showProducts(true); break;
                case 3: queryProducts(true); break;
                case 4: modifyProduct(); break;
                case 5: deleteProduct(); break;
                case 6: if (!warnIfInventoryEmpty()) inventory_.showSalesReport(); break;
                case 7: orderManager_.printRevenueReport(); break;
                case 8: handleChangePassword(); break;
                case 9: ConsoleUI::clear(); return false;
            }
            return true;
        });
    }
}

void SupermarketApp::handleChangePassword() {
    std::string oldPassword = ConsoleUI::inputString("请输入原密码：");
    std::string newPassword = ConsoleUI::inputString("请输入新密码：");
    std::string confirmPassword = ConsoleUI::inputString("请再次输入新密码：");
    if (accountManager_.changePassword(currentUser_->getUsername(), oldPassword, newPassword, confirmPassword)) {
        currentUser_->setPassword(newPassword);
        ConsoleUI::printSuccess("密码修改成功！");
    } else {
        ConsoleUI::printError("原密码错误！");
    }
}

// ======================== 商品浏览与查询（顾客 / 管理员共用） ========================

bool SupermarketApp::warnIfInventoryEmpty() const {
    if (!inventory_.empty()) return false;
    ConsoleUI::printWarning("暂无库存信息！");
    return true;
}

SortMode SupermarketApp::chooseSortMode() const {
    std::cout << ">>>-------------------------------------\n"
              << "请选择排序方式：1.货号  2.售价升序  3.售价降序  4.销量降序  5.库存升序\n";
    return static_cast<SortMode>(inputNumber<int>("请选择对应数字1-5：", 1, 5));
}

void SupermarketApp::showProducts(bool showCost) const {
    if (warnIfInventoryEmpty()) return;
    // 类模板 PagedView<T> 负责分页翻页，表格如何绘制由传入的 lambda 决定
    PagedView<const Product*> pager(inventory_.sortedProducts(chooseSortMode()), kProductPageSize);
    pager.runInteractivePages([showCost](const std::vector<const Product*>& page) {
        Inventory::printTable(page, showCost);
    }, showCost ? "库存商品列表" : "在售商品列表");
}

void SupermarketApp::queryProducts(bool showCost) const {
    if (warnIfInventoryEmpty()) return;
    std::cout << "1.按货号查询  2.按品名/关键字查询  3.按类别筛选\n";
    int choice = inputNumber<int>("请选择查询方式：", 1, 3);
    if (choice == 1) {
        const Product* item = inventory_.findProduct(inputNumber<int>("请输入商品货号："));
        if (item) Inventory::printTable({item}, showCost);
        else ConsoleUI::printWarning("货号不存在！");
    } else if (choice == 2) {
        auto matches = inventory_.findProduct(ConsoleUI::inputString("请输入品名或关键字："));
        if (!matches.empty()) Inventory::printTable(matches, showCost);
        else ConsoleUI::printWarning("未找到该商品！");
    } else {
        inventory_.listProducts(ConsoleUI::inputString("请输入类别(食品/饮品/日用品)："), showCost);
    }
}

// ======================== 顾客：购物车、结算与历史订单 ========================

void SupermarketApp::runCartMenu() {
    bool running = true;
    while (running) {
        running = runSafely([this] {
            printSessionBar("购物车商品: " + std::to_string(cart_.size()) + " 项");
            ConsoleUI::printHeader("购物车", 36);
            std::cout << "1. 购物\n2. 查看当前购物车\n3. 删除商品\n4. 修改数量\n5. 清空购物车\n6. 退出购物车\n";
            ConsoleUI::printSeparator(40, '-');
            switch (inputNumber<int>("请选择对应数字 1-6：", 1, 6)) {
                case 1: addToCart(); break;
                case 2: cart_.display("购物车"); break;
                case 3: removeFromCart(); break;
                case 4: updateCartQuantity(); break;
                case 5: clearCart(); break;
                case 6: return false;
            }
            return true;
        });
    }
}

void SupermarketApp::addToCart() {
    if (warnIfInventoryEmpty()) return;
    inventory_.listProducts(false);
    const Product* product = inventory_.findProduct(inputNumber<int>("请输入要购买的商品货号："));
    if (!product) {
        ConsoleUI::printWarning("未找到该商品！");
        return;
    }
    const int remaining = product->getStock() - cart_.getItemQuantity(product->getId());
    if (remaining <= 0) {
        ConsoleUI::printWarning(product->getStock() <= 0 ? "该商品已售罄！" : "该商品在购物车中的数量已达库存上限！");
        return;
    }
    int quantity = inputNumber<int>("请输入购买数量：", 1, remaining);
    cart_ += CartItem(product->getId(), product->getName(), product->getSellPrice(), quantity);
    cart_.save();
    ConsoleUI::printSuccess("已加入购物车！");
}

void SupermarketApp::removeFromCart() {
    if (cart_.isEmpty()) { ConsoleUI::printWarning("购物车为空！"); return; }
    cart_.display("购物车");
    cart_.removeItemByIndex(inputNumber<std::size_t>("请输入要删除的商品序号：", 1, cart_.size()));
    cart_.save();
    ConsoleUI::printSuccess("已从购物车删除！");
}

void SupermarketApp::updateCartQuantity() {
    if (cart_.isEmpty()) { ConsoleUI::printWarning("购物车为空！"); return; }
    cart_.display("购物车");
    const std::size_t index = inputNumber<std::size_t>("请输入要修改的商品序号：", 1, cart_.size());
    const Product* product = inventory_.findProduct(cart_.getItemAt(index).getProductId());
    if (!product) { ConsoleUI::printWarning("该商品已下架，请先从购物车删除！"); return; }
    if (product->getStock() <= 0) { ConsoleUI::printWarning("该商品已售罄，请先从购物车删除！"); return; }
    cart_.updateQuantityByIndex(index, inputNumber<int>("请输入新的数量：", 1, product->getStock()));
    cart_.save();
    ConsoleUI::printSuccess("数量已修改！");
}

void SupermarketApp::clearCart() {
    if (cart_.isEmpty()) { ConsoleUI::printWarning("购物车为空！"); return; }
    if (ConsoleUI::confirm("确认清空购物车？(y/n)：")) {
        cart_.clear();
        cart_.save();
        ConsoleUI::printSuccess("购物车已清空！");
    } else {
        ConsoleUI::printWarning("已取消清空。");
    }
}

void SupermarketApp::checkout() {
    if (cart_.isEmpty()) { ConsoleUI::printWarning("购物车为空，无法结算！"); return; }

    // 1. 预检：校验商品存在与库存，同步最新品名售价，并按各商品的多态规则计算活动折后小计
    double rawTotal = 0.0;
    bool cartSynced = false;
    std::vector<OrderItem> orderItems;
    for (const auto& item : cart_.getItems()) {
        const Product* product = inventory_.findProduct(item.getProductId());
        if (!product) {
            ConsoleUI::printError("商品 [" + item.getProductName() + "] 已下架，无法结算，请先移出购物车！");
            return;
        }
        if (item.getQuantity() > product->getStock()) {
            ConsoleUI::printError("商品 [" + product->getName() + "] 库存不足（剩余 " +
                                  std::to_string(product->getStock()) + " 件），无法结算！");
            return;
        }
        if (cart_.syncItemInfo(product->getId(), product->getName(), product->getSellPrice())) cartSynced = true;
        double lineTotal = product->calcSalePrice(item.getQuantity());  // 虚函数：食品临期 8 折 / 饮品满 5 件 9 折
        rawTotal += lineTotal;
        orderItems.push_back({product->getId(), product->getName(), product->getCategory(),
                              product->getSellPrice(), item.getQuantity(), lineTotal});
    }
    if (cartSynced) ConsoleUI::printWarning("检测到部分商品价格或名称已更新，已同步最新价格至结算清单。");

    // 2. 展示清单与应付金额（再乘以会员折扣），收款
    cart_.display("结算清单");
    const double originalTotal = cart_.getTotalAmount();
    const double discountRate = currentUser_->getDiscountRate();  // 虚函数：普通顾客 1.0 / VIP 0.95~0.85
    const double payable = rawTotal * discountRate;
    if (rawTotal < originalTotal - 1e-6) {
        std::cout << ConsoleUI::highlightText("商品活动优惠后小计：" + ConsoleUI::formatMoney(rawTotal) + " 元") << "\n";
    }
    if (discountRate < 1.0) {
        std::cout << ConsoleUI::highlightText("会员身份 [" + currentUser_->getRoleName() + "] 享 " +
            std::to_string(static_cast<int>(discountRate * 100 + 0.5)) + "% 折扣") << "\n";
    }
    std::cout << ConsoleUI::titleText("应付金额：" + ConsoleUI::formatMoney(payable) + " 元") << "\n";
    double pay = inputNumber<double>("请输入实付金额：", 0.0, kMaxPrice);
    if (pay + 1e-6 < payable) {
        ConsoleUI::printWarning("金额不足，交易取消，购物车保留。");
        return;
    }

    // 3. 扣减库存、记录消费（可能自动升级 VIP）、生成订单小票并清空购物车
    for (const auto& item : cart_.getItems()) {
        inventory_.purchaseProduct(item.getProductId(), item.getQuantity());
    }
    inventory_.save();

    const std::string oldRoleName = currentUser_->getRoleName();
    currentUser_ = accountManager_.recordPurchase(currentUser_->getUsername(), payable);
    if (currentUser_->getRoleName() != oldRoleName) {
        ConsoleUI::printSuccess("恭喜您累计消费达标，会员身份已升级为：" + currentUser_->getRoleName() + "！");
    }

    Order order = orderManager_.createOrder(currentUser_->getUsername(), std::move(orderItems), originalTotal, payable);
    cart_.clear();
    cart_.save();

    order.printReceipt();
    std::cout << "找零：" << ConsoleUI::formatMoney(pay - payable) << " 元\n";
    ConsoleUI::printSuccess("结算成功，感谢您的光临！");
}

void SupermarketApp::viewOrderHistory() const {
    std::vector<Order> orders = orderManager_.getOrdersByUser(currentUser_->getUsername());
    if (orders.empty()) { ConsoleUI::printWarning("您暂无历史订单记录。"); return; }
    PagedView<Order> pager(std::move(orders), kOrderPageSize);
    pager.runInteractive([](const Order& order, std::size_t index) {
        std::cout << ConsoleUI::titleText("[订单 #" + std::to_string(index) + "]") << "\n";
        order.printReceipt();
    }, "历史订单记录 (" + currentUser_->getUsername() + ")");
}

// ======================== 管理员：库存维护与预警 ========================

void SupermarketApp::showLowStockAlert() const {
    auto lowStockItems = inventory_.getLowStockProducts();
    if (lowStockItems.empty()) {
        ConsoleUI::printSuccess("当前所有商品库存充足（均 >= " +
                                std::to_string(Inventory::kDefaultLowStockThreshold) + " 件）。");
        return;
    }
    ConsoleUI::printWarning("库存预警：当前共有 " + std::to_string(lowStockItems.size()) + " 种商品库存低于 " +
                            std::to_string(Inventory::kDefaultLowStockThreshold) + " 件，请及时补货！");
    Inventory::printTable(lowStockItems, false);
}

void SupermarketApp::addProducts() {
    std::cout << "\n===== 建立库存信息（输入品名为 0 停止）=====\n";
    while (true) {
        std::string name = inputNoSpace("\n请输入品名：", "品名");
        if (name == "0") break;
        std::cout << "请选择商品类别：1.食品  2.饮品  3.日用品\n";
        int category = inputNumber<int>("请选择类别 (1-3)：", 1, 3);
        double cost = inputNumber<double>("请输入进价：", 0.0, kMaxPrice);
        double sell = inputNumber<double>("请输入售价：", 0.0, kMaxPrice);
        int stock = inputNumber<int>("请输入库存数量：", 0, kMaxStock);
        int id = inventory_.nextId();

        // 根据类别创建不同的派生类对象，统一以基类智能指针存入库存
        std::unique_ptr<Product> product;
        if (category == 1) {
            int days = inputNumber<int>("请输入保质期天数：", 1, kMaxShelfLifeDays);
            bool nearExpiry = ConsoleUI::confirm("是否临期(8折)? (y/n)：");
            product = std::make_unique<FoodProduct>(id, name, cost, sell, stock, 0, days, nearExpiry);
        } else if (category == 2) {
            int days = inputNumber<int>("请输入保质期天数：", 1, kMaxShelfLifeDays);
            int volume = inputNumber<int>("请输入容量(ml)：", 1, kMaxVolumeMl);
            product = std::make_unique<BeverageProduct>(id, name, cost, sell, stock, 0, days, volume);
        } else {
            std::string spec = inputNoSpace("请输入规格/材质（不含空白字符）：", "规格/材质");
            product = std::make_unique<DailyProduct>(id, name, cost, sell, stock, 0, spec);
        }
        inventory_.addProduct(std::move(product));
        inventory_.save();
        ConsoleUI::printSuccess("添加成功！");
    }
}

void SupermarketApp::modifyProduct() {
    if (warnIfInventoryEmpty()) return;
    Product* item = inventory_.findProduct(inputNumber<int>("请输入要修改的商品货号："));
    if (!item) {
        ConsoleUI::printWarning("货号不存在！");
        return;
    }

    std::cout << "1.修改进价  2.修改售价  3.修改库存  4.修改品名  5.补货  6.修改扩展属性(" << item->getCategory() << ")\n";
    int choice = inputNumber<int>("请选择要修改的内容：", 1, 6);
    if (choice == 1) {
        item->setCostPrice(inputNumber<double>("请输入新的进价：", 0.0, kMaxPrice));
    } else if (choice == 2) {
        item->setSellPrice(inputNumber<double>("请输入新的售价：", 0.0, kMaxPrice));
    } else if (choice == 3) {
        item->setStock(inputNumber<int>("请输入新的库存：", 0, kMaxStock));
    } else if (choice == 4) {
        item->setName(inputNoSpace("请输入新的商品品名：", "品名"));
    } else if (choice == 5) {
        item->restock(inputNumber<int>("请输入补货数量：", 1, kMaxStock));
    } else if (auto* food = dynamic_cast<FoodProduct*>(item)) {
        // 扩展属性属于具体派生类，需要 dynamic_cast 判断实际类型
        food->setShelfLifeDays(inputNumber<int>("请输入新的保质期（天）：", 1, kMaxShelfLifeDays));
        food->setNearExpiry(ConsoleUI::confirm("是否设为临期8折商品？(y/n)："));
    } else if (auto* bev = dynamic_cast<BeverageProduct*>(item)) {
        bev->setShelfLifeDays(inputNumber<int>("请输入新的保质期（天）：", 1, kMaxShelfLifeDays));
        bev->setVolumeMl(inputNumber<int>("请输入新的容量（ml）：", 1, kMaxVolumeMl));
    } else if (auto* daily = dynamic_cast<DailyProduct*>(item)) {
        daily->setSpec(inputNoSpace("请输入新的规格/材质：", "规格/材质"));
    }
    inventory_.save();
    ConsoleUI::printSuccess("修改成功！");
}

void SupermarketApp::deleteProduct() {
    if (warnIfInventoryEmpty()) return;
    inventory_.listProducts(true);
    const int id = inputNumber<int>("请输入要删除的商品货号：");
    const Product* item = inventory_.findProduct(id);
    if (!item) {
        ConsoleUI::printWarning("货号不存在！");
        return;
    }
    std::cout << "即将删除：" << *item << '\n';  // Product::operator<<
    if (ConsoleUI::confirm("确认删除吗？(y/n)：")) {
        inventory_.removeProductById(id);
        inventory_.save();
        ConsoleUI::printSuccess("删除成功！");
    } else {
        std::cout << "已取消删除。\n";
    }
}

} // namespace supermarket
