# 超市管理系统 C++17 面向对象重构验收自查清单 (ACCEPTANCE_CHECKLIST)

> **构建标准**：`g++ -std=c++17 -Wall -Wextra -Iinclude`（0 警告、0 错误）  
> **依赖约束**：纯 C++17 标准库，无任何第三方依赖  
> **安全验证**：`-fsanitize=address,undefined`（ASan + UBSan 端到端回归通过）

---

## 一、课程考核核心技术点核查表

| 考核项 | 验收结论 | 精确文件路径与行号证据 |
| :--- | :--- | :--- |
| **1. 零全局变量** | 通过（0 个非常量全局/静态数据符号） | `nm -C --defined-only build/*.o \| grep -E " [DdBbGgSsCc] "` 返回 **0** 行；所有状态均封装于 `Inventory`、`AccountManager`、`ShoppingCart`、`OrderManager` 与 `SupermarketApp` 实例成员中，终端工具 `ConsoleUI`（`include/ConsoleUI.h:38`）全为无状态 `static` 方法。 |
| **2. 类的封装与组合** | 通过 | `Product`（`include/Product.h:16`）、`CartItem`（`include/CartItem.h`）、`ShoppingCart`（`include/ShoppingCart.h:15`）、`Inventory`（`include/Inventory.h:27`）、`AccountManager`（`include/AccountManager.h:16`）、`Order` & `OrderManager`（`include/Order.h:35,73`）、`SupermarketApp`（`include/SupermarketApp.h:17`）。 |
| **3. 商品 3 层继承体系** | 通过 | 第 1 层基类 `Product`（`include/Product.h:16`）<br>第 2 层中间派生类 `ConsumableProduct : public Product`（`include/ProductTypes.h:14`）与派生类 `DailyProduct : public Product`（`include/ProductTypes.h:37`）<br>第 3 层具体派生类 `FoodProduct : public ConsumableProduct`（`include/ProductTypes.h:67`）与 `BeverageProduct : public ConsumableProduct`（`include/ProductTypes.h:98`）。 |
| **4. 用户 3 层继承体系** | 通过 | 第 1 层基类 `User`（`include/User.h:12`）<br>第 2 层派生类 `Customer : public User`（`include/User.h:47`）与 `Admin : public User`（`include/User.h:68`，在 `SupermarketApp::handleAdminLogin` `src/SupermarketApp.cpp:206` 通过 `AccountManager::login` 多态实例化并支持管理员改密）<br>第 3 层具体派生类 `VipCustomer : public Customer`（`include/User.h:84`）。 |
| **5. 虚函数与多态** | 通过 | `Product` 定义虚析构 `virtual ~Product() = default;`（`include/Product.h:26`）及纯虚接口 `getCategory()`、`getTypeCode()`、`calcSalePrice(int)`、`getExtraInfo()`、`serialize()`、`clone()`（`include/Product.h:29-34`），由 `Inventory` 通过 `std::vector<std::unique_ptr<Product>>`（`include/Inventory.h:84`）统一多态调度；<br>`User` 定义虚析构 `virtual ~User() = default;`（`include/User.h:15`）及多态接口 `getRoleCode()`、`getRoleName()`、`getDiscountRate()`、`showRoleBanner()`、`serialize()`、`clone()`、`isAdmin()` 等（`include/User.h:21-31`），由 `AccountManager` 与 `SupermarketApp` 统一多态调度。 |
| **6. 函数重载** | 通过 | `Inventory::findProduct(int)` / `findProduct(const std::string&)`（`include/Inventory.h:40-42`）；<br>`Inventory::listProducts(bool)` / `listProducts(const std::string&, bool)`（`include/Inventory.h:44-45`）；<br>`ConsoleUI::inputInt`（`include/ConsoleUI.h:84-85`）与 `ConsoleUI::inputDouble`（`include/ConsoleUI.h:86-87`）。 |
| **7. 运算符重载** | 通过 | `Product::operator==`、`operator<`、`operator<<`（`include/Product.h:64-66`）；<br>`CartItem::operator==`、`operator!=`、`operator<<`（`include/CartItem.h:39,43,47`）；<br>`ShoppingCart::operator+=`、`operator-=`（`include/ShoppingCart.h:34-36`）。 |
| **8. STL 容器** | 通过 | `std::vector`：`Inventory::products_`（`include/Inventory.h:69`）、`AccountManager::users_`（`include/AccountManager.h:76`）、`Order::items_` & `OrderManager::orders_`（`include/Order.h:64,100`）、`PagedView<T>::items_`（`include/Templates.h:155`）；<br>`std::list`：`ShoppingCart::items_`（`include/ShoppingCart.h:59`）。 |
| **9. STL 算法** | 通过 | `std::find_if`：`src/Inventory.cpp:58,67,168`；<br>`std::count_if`：`src/Inventory.cpp:115`；<br>`std::sort`：`src/Inventory.cpp:248`、`src/Order.cpp:225`；<br>`std::accumulate`：`src/Inventory.cpp:133,140,147,154`、`src/ShoppingCart.cpp:235`、`src/Order.cpp:32,175,180`；<br>`std::copy_if`：`include/Templates.h:64`、`src/Order.cpp:169`。 |
| **10. 函数模板与类模板** | 通过 | 函数模板：`inputNumber<T>`（`include/Templates.h:22-57`）、`filterItems<T, Pred>`（`include/Templates.h:61-66`，在 `Inventory::getLowStockProducts` `src/Inventory.cpp:122` 实际调用）；<br>类模板：`PagedView<T>`（`include/Templates.h:71-158`），已在 `SupermarketApp::viewOrderHistory()`（`src/SupermarketApp.cpp:561-580`）与商品列表分页 `Inventory::displayPagedProducts()`（`src/Inventory.cpp:363-402`）中实际实例化使用。 |
| **11. 自定义异常体系** | 通过 | 基类 `SupermarketException : public std::runtime_error`（`include/Exceptions.h:12`），派生类 `FileIOException`（`include/Exceptions.h:23`）、`InvalidInputException`（`include/Exceptions.h:34`）、`InsufficientStockException`（`include/Exceptions.h:45`）；在 `Inventory::load()`（`src/Inventory.cpp:35-40`）与 `ShoppingCart::load()`/`save()`（`src/ShoppingCart.cpp:42-50` 逐行跳过损坏记录）、`SupermarketApp::checkout()`（`src/SupermarketApp.cpp:512-551` 异常时回滚库存与购物车）及 `SupermarketApp` / `main.cpp:9-21` 统一 `try-catch` 捕获与恢复。 |
| **12. 纯标准库 TUI 美化** | 通过 | ANSI 颜色体系 `ConsoleColor` 及 `NO_COLOR`/`TERM=dumb` 兼容（`include/ConsoleUI.h:12-21, 50-63`），`ConsoleUI::initConsole()`（`src/ConsoleUI.cpp:22`）支持 Windows UTF-8 与 VT100；<br>Unicode 盒线表格 `TableColumn` & `printTable` 与 UTF-8/ANSI 宽度对齐（`include/ConsoleUI.h:31-35, 68-75`，`src/ConsoleUI.cpp:228`）；<br>顶部状态栏横幅 `printStatusBar`（`include/ConsoleUI.h:76-80`，`src/ConsoleUI.cpp:290`）接入全菜单；<br>订单小票（含活动优惠标记）、历史订单与商品分页（`PagedView<T>`）及管理员低库存预警清单（`< 15` 件，`src/SupermarketApp.cpp:251-289`）。 |

---

## 二、4 人分工与 `wc -l` 代码量核查记录

核查命令：`wc -l include/*.h src/*.cpp`（总计 **4139 行**，有效代码 **3429 行**，全员单人有效代码量均 **≥ 350 行**，总代码量 **≥ 1000 行**）。

| 成员 | 负责文件 | 各文件行数 (`wc -l`) | 合计行数 (有效行) | 达标状态 (≥ 350 行) |
| :--- | :--- | :--- | :---: | :---: |
| **Member 1 (`ui-core`)** | `include/Exceptions.h`<br>`include/ConsoleUI.h`<br>`src/ConsoleUI.cpp`<br>`include/Templates.h` | 55<br>102<br>453<br>162 | **772 (633)** | 达标 |
| **Member 2 (`inventory-dev`)** | `include/Product.h`<br>`include/ProductTypes.h`<br>`include/Inventory.h`<br>`src/Product.cpp`<br>`src/ProductTypes.cpp`<br>`src/Inventory.cpp` | 83<br>135<br>85<br>153<br>218<br>595 | **1269 (1065)** | 达标 |
| **Member 3 (`user-trade-dev`)** | `include/User.h`<br>`include/AccountManager.h`<br>`include/CartItem.h`<br>`include/ShoppingCart.h`<br>`include/Order.h`<br>`src/User.cpp`<br>`src/AccountManager.cpp`<br>`src/ShoppingCart.cpp`<br>`src/Order.cpp` | 115<br>82<br>69<br>66<br>104<br>178<br>185<br>318<br>302 | **1419 (1126)** | 达标 |
| **Member 4 (`app-integrator`)** | `include/SupermarketApp.h`<br>`src/SupermarketApp.cpp`<br>`src/main.cpp` | 61<br>596<br>22 | **679 (605)** | 达标 |
| **项目总计** | `include/*.h` + `src/*.cpp`（共 22 个源文件） | — | **4139 (3429)** | 达标 (≥ 1000 行) |

---

## 三、构建、符号与内存安全验收结论

- **全量编译**：`make clean && make`（`g++ -std=c++17 -Wall -Wextra -Iinclude`）**0 警告、0 错误**。
- **符号检查**：`nm -C --defined-only build/*.o | grep -E " [DdBbGgSsCc] "` 返回 **0** 个非常量全局/静态数据符号。
- **内存与未定义行为检测**：`-fsanitize=address,undefined` 编译并完成隔离端到端回归（含 `OrderManager` 小票及 `orders.txt` 持久化、VIP 折扣、损坏数据行跳过、非法输入重试、Unicode 中文表格对齐），退出码 0，无内存泄漏或未定义行为。
