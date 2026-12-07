# 超市管理系统 (C++17 面向对象重构版)

## 1. 项目简介

本项目是将传统 C 风格超市管理系统按面向对象思想重构而成的 **纯正 C++17 控制台应用**，严格遵循 **零全局变量**、**纯 C++17 标准库（零第三方依赖）** 与 **`-Wall -Wextra` 零警告零错误** 标准，覆盖商品库存管理、顾客/VIP 会员体系、购物车结算、订单流水持久化与终端美化展示等完整业务流程。

---

## 2. 系统架构与两套 3 层继承体系

系统由 `SupermarketApp` 统一调度 `Inventory`、`AccountManager`、`ShoppingCart` 与 `OrderManager` 四大核心模块，内部构建了两套完整的 3 层多态继承体系：

### 2.1 商品 3 层继承体系（`include/Product.h`、`include/ProductTypes.h`）

```text
Product (抽象基类：货号/名称/进价/售价/库存/销量、纯虚接口 calcSalePrice/getCategory/serialize/clone)
 ├── ConsumableProduct (第2层：消耗品基类，扩展保质期天数等属性)
 │    ├── FoodProduct (第3层：食品类，支持临期折扣/满件促销多态计价)
 │    └── BeverageProduct (第3层：饮品类，支持饮品多态计价与展示)
 └── DailyProduct (第2层：日用品类，支持日用品规格与折扣计价)
```

### 2.2 用户 3 层继承体系（`include/User.h`、`include/AccountManager.h`）

```text
User (抽象基类：用户名/密码、纯虚接口 getRoleCode/getRoleName/getDiscountRate/showRoleBanner/serialize/clone)
 ├── Customer (第2层：普通顾客，记录累计消费与积分)
 │    └── VipCustomer (第3层：VIP 会员，累计消费达标自动升级并享受会员专属折扣)
 └── Admin (第2层：管理员，isAdmin() 返回 true，拥有库存与营收管理权限)
```

---

## 3. 核心 C++17 特性与验收亮点

- **零全局变量**：所有状态均封装于类成员，`ConsoleUI` 为纯无状态 `static` 工具类；经 `nm -C --defined-only build/*.o` 核查，非常量全局/静态数据符号为 **0**。
- **函数重载与运算符重载**：
  - `Inventory::findProduct(int)` / `findProduct(const std::string&)`、`Inventory::listProducts(...)`；
  - `Product` 的 `==` / `<` / `<<`，`CartItem` 的 `==` / `!=` / `<<`，以及 `ShoppingCart` 的 `+=` / `-=`。
- **STL 容器与算法**：使用 `std::vector`（商品、用户、订单）与 `std::list`（购物车），结合 `std::find_if`、`std::count_if`、`std::sort`、`std::accumulate`、`std::copy_if` 实现多维度排序、检索与财务/营收统计。
- **泛型模板（`include/Templates.h`）**：提供函数模板 `inputNumber<T>`、`filterItems<T, Pred>` 以及通用交互分页类模板 `PagedView<T>`。
- **自定义异常体系（`include/Exceptions.h`）**：`SupermarketException` 派生 `FileIOException`、`InvalidInputException`、`InsufficientStockException`，在各入口 `try-catch` 统一捕获并安全恢复。
- **纯标准库 TUI 美化（`include/ConsoleUI.h`）**：支持 ANSI 彩色提示（兼容 `NO_COLOR` / `TERM=dumb`）、Unicode 盒线表格（`┌─┬─┐` 中英文混排按终端显示宽度精确对齐）、顶部状态栏横幅及管理员低库存（`< 15` 件）预警清单。

---

## 4. 目录结构

```text
supermarket-system-cpp/
├── Makefile                  # C++17 构建配置（all / run / clean）
├── README.md                 # 项目说明文档
├── ROADMAP.md                # 7 阶段 22 步重构路线图
├── ACCEPTANCE_CHECKLIST.md   # 课程考核验收自查清单与代码量核查记录
├── inventory.txt             # 商品库存数据文件
├── users.txt                 # 用户账户数据文件
├── cart.txt                  # 用户购物车持久化文件
├── include/                  # 头文件目录
│   ├── AccountManager.h
│   ├── CartItem.h
│   ├── ConsoleUI.h
│   ├── Exceptions.h
│   ├── Inventory.h
│   ├── Order.h
│   ├── Product.h
│   ├── ProductTypes.h
│   ├── ShoppingCart.h
│   ├── SupermarketApp.h
│   ├── Templates.h
│   └── User.h
└── src/                      # 源文件目录
    ├── AccountManager.cpp
    ├── ConsoleUI.cpp
    ├── Inventory.cpp
    ├── Order.cpp
    ├── Product.cpp
    ├── ProductTypes.cpp
    ├── ShoppingCart.cpp
    ├── SupermarketApp.cpp
    ├── User.cpp
    └── main.cpp
```

---

## 5. 编译与运行

在仓库根目录下执行：

```bash
# 清理并全量编译（g++ -std=c++17 -Wall -Wextra -Iinclude）
make clean && make

# 直接运行（等价于 ./build/supermarket）
make run

# 编译 ASan + UBSan 内存检查版本 / 运行隔离冒烟测试
make asan
make test
```

Windows（CMD / PowerShell + MinGW）环境下可使用 `mingw32-make`（或直接用 `g++` 单行编译）：

```powershell
# 若已安装 MinGW 的 mingw32-make
mingw32-make clean && mingw32-make && mingw32-make run

# 若本机未安装 make，可直接使用 g++ 编译运行
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o supermarket.exe && .\supermarket.exe
```

如需关闭终端 ANSI 颜色输出，可设置环境变量：

```bash
NO_COLOR=1 ./build/supermarket
```

---

## 6. 默认测试账号与数据文件格式

### 6.1 默认测试账号

- **管理员入口**（主菜单 `3. 管理员登录`）：默认管理员账号为 **`admin`**，默认密码为 **`admin`**（直接回车账号默认为 `admin`，支持登录后修改密码）。
- **普通顾客账号**（主菜单 `2. 用户登录`，来自 `users.txt`）：
  - `user1` / `123456`
  - `user2` / `123456`
  - `user3` / `123456`
  - `user4` / `789789`

### 6.2 数据文件格式说明

- **`inventory.txt`**：向后兼容旧版 6 字段格式（`名称 货号 进价 售价 库存 销量`），同时支持带品类前缀与扩展属性的新版多态序列化格式。
- **`users.txt`**：向后兼容旧版 2 字段格式（`用户名 密码`），同时支持带角色编码、累计消费与积分的新版序列化格式。
- **`cart.txt`**：每行记录一条购物车条目（`用户名 商品货号 商品名称 单价 数量`）。
- **`orders.txt`**：在首次结算后自动生成，持久化保存每笔订单的订单号（如 `ORD-YYYYMMDD-0001`）、时间戳、买家用户名、商品明细快照、原价总额与折后实付总额，支持顾客查询历史订单与管理员查看分类营收占比。

---

## 7. 4 人小组分工

| 成员角色 | 负责模块 | 负责文件 |
| :--- | :--- | :--- |
| **Member 1 (`ui-core`)** | 异常体系、纯标准库 TUI 工具、泛型模板 | `include/Exceptions.h`、`include/ConsoleUI.h`、`src/ConsoleUI.cpp`、`include/Templates.h` |
| **Member 2 (`inventory-dev`)** | 商品基类、3 层多态商品子类、库存与统计 | `include/Product.h`、`src/Product.cpp`、`include/ProductTypes.h`、`src/ProductTypes.cpp`、`include/Inventory.h`、`src/Inventory.cpp` |
| **Member 3 (`user-trade-dev`)** | 3 层用户体系、账户管理、购物车、订单流水 | `include/User.h`、`src/User.cpp`、`include/AccountManager.h`、`src/AccountManager.cpp`、`include/CartItem.h`、`include/ShoppingCart.h`、`src/ShoppingCart.cpp`、`include/Order.h`、`src/Order.cpp` |
| **Member 4 (`app-integrator`)** | 应用主控整合、构建配置、文档验收与 Git 管理 | `include/SupermarketApp.h`、`src/SupermarketApp.cpp`、`src/main.cpp`、`Makefile`、`README.md`、`ROADMAP.md`、`ACCEPTANCE_CHECKLIST.md` |

---

## 8. 延伸文档

- 架构演进与分步计划请参阅：[ROADMAP.md](./ROADMAP.md)
- 课程考核指标逐项核对与 `wc -l` 代码量报告请参阅：[ACCEPTANCE_CHECKLIST.md](./ACCEPTANCE_CHECKLIST.md)
