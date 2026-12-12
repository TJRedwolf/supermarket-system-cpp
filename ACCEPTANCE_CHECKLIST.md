# 验收自查清单

> 编译：`g++ -std=c++17 -Wall -Wextra -Iinclude`，0 警告、0 错误
> 依赖：仅 C++17 标准库
> 内存检查：`make asan` 版本跑通顾客购物、VIP 升级、管理员增改删、非法输入重试等流程，无 ASan / UBSan 报错

为避免代码修改后行号失效，下表只写"文件 + 类 / 函数名"。

---

## 一、课程考核要点

| 考核项 | 结论 | 代码位置 |
| :--- | :--- | :--- |
| 1. 不使用全局变量 | 通过 | `nm -C --defined-only build/*.o` 中没有非常量全局 / 静态数据符号；状态都在 `Inventory`、`AccountManager`、`ShoppingCart`、`OrderManager`、`SupermarketApp` 的私有成员里，`ConsoleUI` 只有静态函数 |
| 2. 类的封装 | 通过 | `Product`、`CartItem`、`ShoppingCart`、`Inventory`、`User`、`AccountManager`、`Order`、`OrderManager`、`SupermarketApp`，成员变量均为 `private` / `protected`，通过 get/set 访问，set 函数中做合法性校验（如 `Product::setStock` 拒绝负数） |
| 3. 商品三层继承 | 通过 | `ProductTypes.h`：`Product` → `ConsumableProduct` → `FoodProduct` / `BeverageProduct`；`Product` → `DailyProduct` |
| 4. 用户三层继承 | 通过 | `User.h`：`User` → `Customer` → `VipCustomer`；`User` → `Admin` |
| 5. 虚函数与多态 | 通过 | `Product` 纯虚函数 `getCategory`、`getTypeCode`、`calcSalePrice`、`getExtraInfo`、`serialize`、`clone`（`SupermarketApp::checkout` 中调用 `calcSalePrice` 按类型算折扣，`Product::serializeBase` 中调用 `getTypeCode` 写入类型标识）；`User` 纯虚函数 `getRoleName`、`getDiscountRate`、`showRoleBanner`、`serialize`、`clone` 等（`checkout` 中调用 `getDiscountRate` 计算会员价，`AccountManager::login` 中调用 `clone` 复制用户对象）；两个基类都有虚析构函数 |
| 6. 函数重载 | 通过 | `Inventory::findProduct(int)` / `findProduct(int) const` / `findProduct(const std::string&)`；`Inventory::listProducts(bool)` / `listProducts(const std::string&, bool)` |
| 7. 运算符重载 | 通过 | `Product::operator<`（`Inventory::compareByMode` 中按货号比较）、`operator<<`（`SupermarketApp::deleteProduct` 删除前输出商品）；`CartItem::operator==`（`ShoppingCart::operator+=` 中 `std::find` 查找）；`ShoppingCart::operator+=`（`SupermarketApp::addToCart`、`ShoppingCart::load`）、`operator-=`（`ShoppingCart::removeItemByIndex`） |
| 8. STL 容器 | 通过 | `std::vector`：`Inventory::products_`、`AccountManager::users_`、`OrderManager::orders_`、`PagedView::items_`；`std::list`：`ShoppingCart::items_`；`std::map`：`OrderManager::getCategoryRevenueStats` |
| 9. STL 算法 | 通过 | `std::find_if`（`Inventory::findProduct`、`ShoppingCart::findByProductId`）、`std::count_if`（`Inventory::countLowStock`）、`std::sort`（`Inventory::sortedProducts`、`OrderManager::getCategoryRevenueStats`）、`std::accumulate`（`Inventory::getTotalXxx`、`ShoppingCart::getTotalAmount`、`OrderManager::getTotalRevenue`）、`std::copy_if`（`filterItems`、`OrderManager::getOrdersByUser`） |
| 10. 函数模板 | 通过 | `Templates.h`：`inputNumber<T>`（全程序的数值输入，`int` / `double` / `size_t` 三种实例化）；`filterItems<T, Pred>`（`Inventory::findProduct(string)`、`listProducts(category)`、`getLowStockProducts`） |
| 11. 类模板 | 通过 | `Templates.h`：`PagedView<T>`，在 `SupermarketApp::showProducts`（`PagedView<const Product*>`）和 `viewOrderHistory`（`PagedView<Order>`）中使用 |
| 12. 异常处理 | 通过 | `Exceptions.h`：`SupermarketException` 及 3 个派生类；`SupermarketApp::runSafely` 统一捕获菜单操作中的异常；`Inventory::load`、`ShoppingCart` 读文件时跳过格式错误的行 |
| 13. 文件操作 | 通过 | `inventory.txt`（`Inventory::load/save`）、`users.txt`（`AccountManager::loadUsers/saveUsers`）、`cart.txt`（`ShoppingCart::load/save`）、`orders.txt`（`OrderManager::load/createOrder`） |
| 14. 多文件结构 | 通过 | 12 个头文件 + 10 个源文件，按模块拆分 |
| 15. 界面美化 | 通过 | `ConsoleUI`：彩色状态栏、Unicode 边框表格（按显示宽度对齐中英文）、彩色提示；`PagedView` 分页浏览 |

---

## 二、代码量

统计命令：`wc -l include/*.h src/*.cpp`；"有效行"为去掉空行和注释行后的行数。

| 成员 | 负责文件 | 总行数 | 有效行 |
| :--- | :--- | :---: | :---: |
| Member 1 | `Exceptions.h` 34、`ConsoleUI.h` 65、`ConsoleUI.cpp` 303、`Templates.h` 157 | 559 | 470 |
| Member 2 | `Product.h` 65、`ProductTypes.h` 97、`Inventory.h` 64、`Product.cpp` 93、`ProductTypes.cpp` 107、`Inventory.cpp` 193 | 619 | 496 |
| Member 3 | `User.h` 97、`AccountManager.h` 39、`CartItem.h` 38、`ShoppingCart.h` 49、`Order.h` 79、`User.cpp` 89、`AccountManager.cpp` 108、`ShoppingCart.cpp` 177、`Order.cpp` 201 | 877 | 711 |
| Member 4 | `SupermarketApp.h` 73、`SupermarketApp.cpp` 521、`main.cpp` 22 | 616 | 523 |
| **合计** | 22 个文件 | **2671** | **2200** |

要求：人均有效代码 ≥ 350 行，总代码 ≥ 1000 行 —— **达标**。

---

## 三、功能验收场景

| 场景 | 操作 | 预期结果 |
| :--- | :--- | :--- |
| 注册登录 | 注册新用户后登录 | 显示"普通顾客"身份与累计消费 |
| 多态计价 | 购买 5 瓶可乐 | 小计 15.75 元（饮品满 5 件 9 折），小票标注"活动优惠" |
| VIP 升级 | `user3` 购买 4 瓶洗发水并结算 | 提示"会员身份已升级为：VIP会员(1级)"，`users.txt` 中角色变为 `VIP` |
| 分页浏览 | 顾客菜单"显示库存信息" | 14 种商品分 2 页，`n` / `p` / `g` / `q` 翻页 |
| 管理员维护 | 新增食品、修改扩展属性、删除 | 每步操作后 `inventory.txt` 立即保存 |
| 低库存预警 | 管理员登录 | 列出 `面包`、`纸巾` 两种库存低于 15 的商品 |
| 营收统计 | 管理员菜单 7 | 各品类营收之和等于全店总流水 |
| 非法输入 | 菜单输入 `abc`、`9` | 提示"输入无效或超出范围 [1, 4]"并要求重新输入 |
