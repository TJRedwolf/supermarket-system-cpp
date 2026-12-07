# 超市管理系统 (C++17 面向对象重构版)

本项目是将传统 C 风格超市管理系统按面向对象思想重构而成的 **纯正 C++17 控制台应用**，严格遵循 **零全局变量**、**纯 C++17 标准库（零第三方依赖）** 与 **`-Wall -Wextra` 零警告零错误** 标准，支持 Linux / macOS / Windows 跨平台编译运行，覆盖商品库存管理、顾客/VIP 会员体系、购物车结算、订单流水持久化与终端美化展示等完整业务流程。

---

## 1. 快速开始（编译与运行）

请先进入仓库根目录后，按本机环境选择以下任一方式编译运行：

### 1.1 使用 `Makefile`（推荐，支持增量编译）

```bash
# Linux / macOS / Windows (MSYS2 / Git Bash)
make clean && make
make run          # 运行程序（等价于 ./build/supermarket）
make test         # 运行隔离环境冒烟测试
make asan         # 编译 ASan + UBSan 内存与未定义行为检查版本（Linux/macOS）
```

```powershell
# Windows 原生 CMD / PowerShell + MinGW（PowerShell 5.1 请分行执行，勿用 &&）
mingw32-make clean
mingw32-make
mingw32-make run
mingw32-make test
```

### 1.2 无 `make` 环境单行直接编译

若目标机器未安装 `make` / `mingw32-make`，可直接调用编译器全量编译全部源文件：

```bash
# Linux / macOS（若未配置 g++，可将 g++ 替换为 clang++）
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o supermarket && ./supermarket
```

```powershell
# Windows (CMD / PowerShell + MinGW，PowerShell 5.1 请分行执行)
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o supermarket.exe
.\supermarket.exe
```

### 1.3 终端显示与跨平台说明

- **Windows 控制台**：程序启动时自动调用 `ConsoleUI::initConsole()` 开启 UTF-8 编码与 VT100 虚拟终端颜色支持。
- **关闭彩色输出**：如需在纯文本环境禁用 ANSI 颜色，可设置环境变量 `NO_COLOR=1`（或 `TERM=dumb`）。

---

## 2. 默认账号与演示数据

### 2.1 默认测试账号

- **管理员入口**（主菜单 `3. 管理员登录`）：默认账号为 **`admin`**，默认密码为 **`admin`**（直接回车账号默认为 `admin`，支持登录后修改密码）。
- **普通顾客账号**（主菜单 `2. 用户登录`，来自 `users.txt`）：
  - `user1` / `123456`
  - `user2` / `123456`
  - `user3` / `123456`
  - `user4` / `789789`

### 2.2 默认库存演示覆盖（`inventory.txt` 共 14 种商品）

启动后即可直接演示全部核心业务与多态策略，无需手工预录：
- **食品类（`FOOD`）**：含临期 8 折且低库存的 `面包`（库存 8 `< 15`），可演示临期折扣与管理员首页低库存预警；
- **饮品类（`BEV`）**：单次购买满 5 件自动 9 折；
- **日用品类（`DAILY`）**：含 `纸巾`（库存 10 `< 15`）、`洗发水`、`牙膏`，覆盖三类多态计价与分类营收统计。

---

## 3. 系统架构与核心特性

系统由 `SupermarketApp` 统一调度 `Inventory`、`AccountManager`、`ShoppingCart` 与 `OrderManager` 四大模块，内部构建了两套完整的 **3 层多态继承体系**：

### 3.1 两套 3 层继承体系

```text
Product（抽象基类：货号/名称/进价/售价/库存/销量、纯虚接口 calcSalePrice/getCategory/serialize/clone）
 ├── ConsumableProduct（第 2 层：消耗品基类，扩展保质期天数）
 │    ├── FoodProduct（第 3 层：食品类，支持临期 8 折多态计价）
 │    └── BeverageProduct（第 3 层：饮品类，支持满 5 件 9 折多态计价）
 └── DailyProduct（第 2 层：日用品类，扩展规格/材质与多态计价）
```

```text
User（抽象基类：用户名/密码、纯虚接口 getRoleCode/getRoleName/getDiscountRate/showRoleBanner/serialize/clone）
 ├── Customer（第 2 层：普通顾客，记录累计消费）
 │    └── VipCustomer（第 3 层：VIP 会员，消费达标自动升级并享 95/90/85% 专属折扣）
 └── Admin（第 2 层：管理员，isAdmin() 返回 true，拥有库存、营收统计与改密权限）
```

### 3.2 C++17 核心亮点

- **零全局变量**：全部状态封装于类成员，`ConsoleUI` 全为无状态 `static` 工具方法（`nm` 核查非常量全局/静态数据符号为 **0**）。
- **函数与运算符重载**：`Inventory::findProduct` / `listProducts` 重载；`Product`（`==` / `<` / `<<`）、`CartItem`（`==` / `!=` / `<<`）、`ShoppingCart`（`+=` / `-=`）。
- **STL 容器与算法**：`std::vector` + `std::list` 配合 `std::find_if`、`std::count_if`、`std::sort`、`std::accumulate`、`std::copy_if`。
- **泛型模板（`include/Templates.h`）**：`inputNumber<T>`、`filterItems<T, Pred>` 以及通用交互分页类模板 `PagedView<T>`（已用于历史订单与商品列表分页）。
- **异常安全与事务回滚（`include/Exceptions.h`）**：`SupermarketException` 体系覆盖文件逐行容错跳过，并在结算持久化异常时自动调用 `Product::restoreStock()` 与购物车备份回滚。
- **纯标准库 TUI 美化（`include/ConsoleUI.h`）**：Unicode 盒线表格中英文混排按终端显示宽度精确对齐、ANSI 彩色提示、顶部状态栏横幅及低库存预警清单。

---

## 4. 仓库目录与数据文件

```text
supermarket-system-cpp/
├── Makefile                  # 跨平台 C++17 构建配置（all / run / test / asan / clean）
├── README.md                 # 项目说明文档
├── ROADMAP.md                # 7 阶段 22 步重构路线图
├── ACCEPTANCE_CHECKLIST.md   # 课程考核验收自查清单与代码量核查记录
├── inventory.txt             # 商品库存数据（兼容旧版 6 列与新版多态格式）
├── users.txt                 # 用户账户数据（兼容旧版 2 列与新版角色/积分格式）
├── cart.txt                  # 用户购物车持久化文件（逐行容错解析）
├── include/                  # 头文件目录（12 个 .h）
└── src/                      # 源文件目录（10 个 .cpp）
```

> **`orders.txt`** 在首次结算后自动生成，持久化保存订单号（`ORD-YYYYMMDD-0001`）、时间戳、买家、商品明细快照与实付总额，支持顾客查询历史订单与管理员统计分类营收占比（按活动折后小计分摊 VIP 折扣，各品类营收之和严格等于全店总流水）。

---

## 5. 4 人小组分工与延伸文档

| 成员角色 | 负责模块 | 负责文件 |
| :--- | :--- | :--- |
| **Member 1 (`ui-core`)** | 异常体系、纯标准库 TUI 工具、泛型模板 | `include/Exceptions.h`、`include/ConsoleUI.h`、`src/ConsoleUI.cpp`、`include/Templates.h` |
| **Member 2 (`inventory-dev`)** | 商品基类、3 层多态商品子类、库存与统计 | `include/Product.h`、`src/Product.cpp`、`include/ProductTypes.h`、`src/ProductTypes.cpp`、`include/Inventory.h`、`src/Inventory.cpp` |
| **Member 3 (`user-trade-dev`)** | 3 层用户体系、账户管理、购物车、订单流水 | `include/User.h`、`src/User.cpp`、`include/AccountManager.h`、`src/AccountManager.cpp`、`include/CartItem.h`、`include/ShoppingCart.h`、`src/ShoppingCart.cpp`、`include/Order.h`、`src/Order.cpp` |
| **Member 4 (`app-integrator`)** | 应用主控整合、构建配置、文档验收与 Git 管理 | `include/SupermarketApp.h`、`src/SupermarketApp.cpp`、`src/main.cpp`、`Makefile`、`README.md`、`ROADMAP.md`、`ACCEPTANCE_CHECKLIST.md` |

- 架构演进与分步计划请参阅：[ROADMAP.md](./ROADMAP.md)
- 课程考核指标逐项核对与 `wc -l` 代码量报告请参阅：[ACCEPTANCE_CHECKLIST.md](./ACCEPTANCE_CHECKLIST.md)
