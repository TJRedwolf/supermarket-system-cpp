# 超市管理系统 C++17 面向对象重构验收自查清单 (ACCEPTANCE_CHECKLIST)

> **构建标准**：`g++ -std=c++17 -Wall -Wextra -Iinclude`（0 警告、0 错误）  
> **依赖约束**：纯 C++17 标准库，无任何第三方依赖  
> **安全验证**：`-fsanitize=address,undefined`（ASan + UBSan 端到端回归通过）

---

## 一、课程考核核心技术点核查表

| 考核项 | 验收结论 | 精确文件路径与行号证据 |
| :--- | :--- | :--- |
| **1. 零全局变量** | 通过（0 个非常量全局/静态数据符号） | `nm -C --defined-only build/*.o \| grep -E " [DdBbGgSsCc] "` 返回 **0** 行；所有状态均封装于 `Inventory`、`AccountManager`、`ShoppingCart`、`OrderManager` 与 `SupermarketApp` 实例成员中，终端工具 `ConsoleUI`（`include/ConsoleUI.h:20`）全为无状态 `static` 方法。 |
| **2. 类的封装与组合** | 通过 | `Product`（`include/Product.h:11`）、`CartItem`（`include/CartItem.h:12`）、`ShoppingCart`（`include/ShoppingCart.h:13`）、`Inventory`（`include/Inventory.h:16`）、`AccountManager`（`include/AccountManager.h:14`）、`Order` & `OrderManager`（`include/Order.h:27,54`）、`SupermarketApp`（`include/SupermarketApp.h:17`）。 |
| **3. 商品 3 层继承体系** | 通过 | 第 1 层基类 `Product`（`include/Product.h:11`）<br>第 2 层中间派生类 `ConsumableProduct : public Product`（`include/ProductTypes.h:12`）与派生类 `DailyProduct : public Product`（`include/ProductTypes.h:27`）<br>第 3 层具体派生类 `FoodProduct : public ConsumableProduct`（`include/ProductTypes.h:49`）与 `BeverageProduct : public ConsumableProduct`（`include/ProductTypes.h:71`）。 |
| **4. 用户 3 层继承体系** | 通过 | 第 1 层基类 `User`（`include/User.h:10`）<br>第 2 层派生类 `Customer : public User`（`include/User.h:40`）与 `Admin : public User`（`include/User.h:59`，在 `SupermarketApp::handleAdminLogin` `src/SupermarketApp.cpp:133` 通过 `AccountManager::login` 多态实例化并支持管理员改密）<br>第 3 层具体派生类 `VipCustomer : public Customer`（`include/User.h:73`）。 |
| **5. 虚函数与多态** | 通过 | `Product` 定义虚析构 `virtual ~Product() = default;`（`include/Product.h:15`）及纯虚接口 `getCategory()`、`getTypeCode()`、`calcSalePrice(int)`、`getExtraInfo()`、`serialize()`、`clone()`（`include/Product.h:18-23`），由 `Inventory` 通过 `std::vector<std::unique_ptr<Product>>`（`include/Inventory.h:53`）统一多态调度；<br>`User` 定义虚析构 `virtual ~User() = default;`（`include/User.h:13`）及多态接口 `getRoleCode()`、`getRoleName()`、`getDiscountRate()`、`showRoleBanner()`、`serialize()`、`clone()`、`isAdmin()` 等（`include/User.h:19-29`），由 `AccountManager` 与 `SupermarketApp` 统一多态调度。 |
| **6. 函数重载** | 通过 | `Inventory::findProduct(int)` / `findProduct(const std::string&)`（`include/Inventory.h:27-29`）；<br>`Inventory::listProducts(bool)` / `listProducts(const std::string&, bool)`（`include/Inventory.h:30-31`）；<br>`ConsoleUI::inputInt`（`include/ConsoleUI.h:54-55`）与 `ConsoleUI::inputDouble`（`include/ConsoleUI.h:56-57`）。 |
| **7. 运算符重载** | 通过 | `Product::operator==`、`operator<`、`operator<<`（`include/Product.h:46-48`）；<br>`CartItem::operator==`、`operator!=`、`operator<<`（`include/CartItem.h:29-32`）；<br>`ShoppingCart::operator+=`、`operator-=`（`include/ShoppingCart.h:25-27`）。 |
| **8. STL 容器** | 通过 | `std::vector`：`Inventory::products_`（`include/Inventory.h:53`）、`AccountManager::users_`（`include/AccountManager.h:33`）、`Order::items_` & `OrderManager::orders_`（`include/Order.h:44,74`）、`PagedView<T>::items_`（`include/Templates.h:132`）；<br>`std::list`：`ShoppingCart::items_`（`include/ShoppingCart.h:45`）。 |
| **9. STL 算法** | 通过 | `std::find_if`：`src/Inventory.cpp:58,64,125`、`src/ShoppingCart.cpp:171,175`；<br>`std::count_if`：`src/Inventory.cpp:95`；<br>`std::sort`：`src/Inventory.cpp:167`、`src/Order.cpp:150`；<br>`std::accumulate`：`src/Inventory.cpp:104-117`、`src/ShoppingCart.cpp:142`、`src/Order.cpp:24,124,129`；<br>`std::copy_if`：`include/Templates.h:56`、`src/Order.cpp:118`。 |
| **10. 函数模板与类模板** | 通过 | 函数模板：`inputNumber<T>`（`include/Templates.h:20-49`）、`filterItems<T, Pred>`（`include/Templates.h:53-57`，在 `Inventory::getLowStockProducts` `src/Inventory.cpp:100` 实际调用）；<br>类模板：`PagedView<T>`（`include/Templates.h:62-135`），已在 `SupermarketApp::viewOrderHistory()`（`src/SupermarketApp.cpp:405-415`）与商品列表分页 `Inventory::displayPagedProducts()`（`src/Inventory.cpp:228-248`）中实际实例化使用。 |
| **11. 自定义异常体系** | 通过 | 基类 `SupermarketException : public std::runtime_error`（`include/Exceptions.h:9`），派生类 `FileIOException`（`include/Exceptions.h:15`）、`InvalidInputException`（`include/Exceptions.h:21`）、`InsufficientStockException`（`include/Exceptions.h:27`）；在 `Inventory::load()`（`src/Inventory.cpp:31-47`）与 `ShoppingCart::load()`/`save()`（`src/ShoppingCart.cpp:22-66` 逐行跳过损坏记录）、`SupermarketApp::checkout()`（`src/SupermarketApp.cpp:365-393` 异常时回滚库存与购物车）及 `SupermarketApp` / `main.cpp:9-21` 统一 `try-catch` 捕获与恢复。 |
| **12. 纯标准库 TUI 美化** | 通过 | ANSI 颜色体系 `ConsoleColor` 及 `NO_COLOR`/`TERM=dumb` 兼容（`include/ConsoleUI.h:9,28-39`），`ConsoleUI::initConsole()`（`src/ConsoleUI.cpp:17`）支持 Windows UTF-8 与 VT100；<br>Unicode 盒线表格 `TableColumn` & `printTable` 与 UTF-8/ANSI 宽度对齐（`include/ConsoleUI.h:13-17,42-48`，`src/ConsoleUI.cpp:149`）；<br>顶部状态栏横幅 `printStatusBar`（`include/ConsoleUI.h:49-50`，`src/ConsoleUI.cpp:181`）接入全菜单；<br>订单小票（含活动优惠标记）、历史订单与商品分页（`PagedView<T>`）及管理员低库存预警清单（`< 15` 件，`src/SupermarketApp.cpp:174-199`）。 |

---

## 二、4 人分工与 `wc -l` 代码量核查记录

核查命令：`wc -l include/*.h src/*.cpp`（总计 **2807 行**，有效代码 **2365 行**，全员单人有效代码量均 **≥ 350 行**，总代码量 **≥ 1000 行**）。

| 成员 | 负责文件 | 各文件行数 (`wc -l`) | 合计行数 (有效行) | 达标状态 (≥ 350 行) |
| :--- | :--- | :--- | :---: | :---: |
| **Member 1 (`ui-core`)** | `include/Exceptions.h`<br>`include/ConsoleUI.h`<br>`src/ConsoleUI.cpp`<br>`include/Templates.h` | 34<br>72<br>314<br>140 | **560 (479)** | 达标 |
| **Member 2 (`inventory-dev`)** | `include/Product.h`<br>`include/ProductTypes.h`<br>`include/Inventory.h`<br>`src/Product.cpp`<br>`src/ProductTypes.cpp`<br>`src/Inventory.cpp` | 66<br>97<br>70<br>89<br>125<br>340 | **787 (649)** | 达标 |
| **Member 3 (`user-trade-dev`)** | `include/User.h`<br>`include/AccountManager.h`<br>`include/CartItem.h`<br>`include/ShoppingCart.h`<br>`include/Order.h`<br>`src/User.cpp`<br>`src/AccountManager.cpp`<br>`src/ShoppingCart.cpp`<br>`src/Order.cpp` | 100<br>40<br>51<br>52<br>81<br>93<br>127<br>190<br>211 | **945 (786)** | 达标 |
| **Member 4 (`app-integrator`)** | `include/SupermarketApp.h`<br>`src/SupermarketApp.cpp`<br>`src/main.cpp` | 61<br>432<br>22 | **515 (451)** | 达标 |
| **项目总计** | `include/*.h` + `src/*.cpp`（共 22 个源文件） | — | **2807 (2365)** | 达标 (≥ 1000 行) |

---

## 三、构建、符号与内存安全验收结论

- **全量编译**：`make clean && make`（`g++ -std=c++17 -Wall -Wextra -Iinclude`）**0 警告、0 错误**。
- **符号检查**：`nm -C --defined-only build/*.o | grep -E " [DdBbGgSsCc] "` 返回 **0** 个非常量全局/静态数据符号。
- **内存与未定义行为检测**：`-fsanitize=address,undefined` 编译并完成隔离端到端回归（含 `OrderManager` 小票及 `orders.txt` 持久化、VIP 折扣、损坏数据行跳过、非法输入重试、Unicode 中文表格对齐、品类营收精确分摊），退出码 0，无内存泄漏或未定义行为。
