# 超市管理系统（C++17 面向对象版）

本项目是把上学期 C 语言版超市管理系统按面向对象思想重写的 **C++17 控制台程序**：不使用全局变量，只依赖 C++ 标准库，`g++ -std=c++17 -Wall -Wextra` 编译 0 警告。功能包括商品库存管理、顾客 / VIP 会员、购物车与结算、订单记录与营收统计，以及彩色表格的字符界面。

---

## 1. 编译与运行

### 1.1 使用 Makefile

```bash
# Linux / macOS / Windows (MSYS2 / Git Bash)
make            # 编译，生成 build/supermarket
make run        # 运行
make test       # 在临时目录里跑一次冒烟测试（不会改动仓库里的数据文件）
make asan       # 编译带内存检查（ASan + UBSan）的版本
make clean
```

```powershell
# Windows 原生 CMD / PowerShell + MinGW（PowerShell 5.1 请分行执行）
mingw32-make
mingw32-make run
```

### 1.2 没有 make 时直接编译

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o supermarket
./supermarket
```

Windows 下把输出文件名改成 `supermarket.exe` 即可。程序启动时会调用 `ConsoleUI::initConsole()` 开启 Windows 控制台的 UTF-8 和颜色支持。

> 程序运行时会改写 `inventory.txt`、`users.txt`、`cart.txt`，并生成 `orders.txt`。演示前如需恢复初始数据：`git checkout -- inventory.txt users.txt cart.txt && rm -f orders.txt`。

---

## 2. 默认账号与演示数据

- **管理员**（主菜单 `3`）：账号 `admin`，密码 `admin`（账号处直接回车默认为 `admin`）。
- **顾客**（主菜单 `2`）：`user1` / `123456`、`user2` / `123456`、`user3` / `123456`、`user4` / `789789`。

`inventory.txt` 预置 14 种商品，覆盖全部演示场景：
- **食品**：`面包` 为临期 8 折商品，且库存 8 件（低于预警线 15），登录管理员即可看到低库存预警；
- **饮品**：单次购买满 5 件自动 9 折；
- **日用品**：`纸巾`（库存 10，同样触发预警）、`洗发水`、`牙膏`。买 4 瓶洗发水（119.6 元）即可演示"累计消费满 100 元自动升级 VIP"。

---

## 3. 程序结构

### 3.1 模块与分层

```text
main.cpp
  └── SupermarketApp            界面层：所有菜单与键盘输入都在这里
        ├── Inventory           库存：商品增删改查、排序统计、inventory.txt
        ├── AccountManager      账户：注册登录、改密、VIP 升级、users.txt
        ├── ShoppingCart        购物车：std::list<CartItem>、cart.txt
        └── OrderManager        订单：生成订单、历史查询、营收统计、orders.txt

ConsoleUI / Templates / Exceptions   被各模块共用的工具（界面输出、输入模板、异常类）
```

**分层约定**：`Inventory`、`AccountManager`、`ShoppingCart`、`OrderManager` 只负责数据和文件读写，可以把结果打印成表格，但**不读取键盘输入**；"提示用户输入 → 调用数据类 → 显示结果"的流程统一写在 `SupermarketApp` 中。

### 3.2 两套三层继承体系

```text
Product（抽象基类：货号 / 品名 / 进价 / 售价 / 库存 / 销量）
 ├── ConsumableProduct（第 2 层：增加保质期）
 │    ├── FoodProduct（第 3 层：食品，临期 8 折）
 │    └── BeverageProduct（第 3 层：饮品，满 5 件 9 折）
 └── DailyProduct（第 2 层：日用品，增加规格 / 材质）

User（抽象基类：用户名 / 密码）
 ├── Customer（第 2 层：普通顾客，记录累计消费）
 │    └── VipCustomer（第 3 层：VIP 会员，按等级享 95 / 90 / 85 折）
 └── Admin（第 2 层：管理员）
```

### 3.3 课程考核要点在代码中的位置

| 考核点 | 实现 |
| :--- | :--- |
| 封装、无全局变量 | 全部数据都是类的私有成员；`ConsoleUI` 只有静态函数，没有状态 |
| 继承与派生 | 见 3.2，两套各三层 |
| 虚函数与多态 | `Product::calcSalePrice()` 按商品类型计算折扣价，`User::getDiscountRate()` 按身份返回折扣，`serialize()` / `clone()` 等均为虚函数；容器中存放基类智能指针 `std::unique_ptr<Product>` / `std::unique_ptr<User>` |
| 函数重载 | `Inventory::findProduct(int)` / `findProduct(const std::string&)`；`Inventory::listProducts(bool)` / `listProducts(const std::string&, bool)` |
| 运算符重载 | `Product`：`<`（排序时按货号比较）、`<<`（删除商品前输出商品信息）；`CartItem`：`==`（`std::find` 查找同一商品）；`ShoppingCart`：`+=`（加购）、`-=`（移除商品） |
| 函数模板 | `inputNumber<T>`：通用数值输入与范围校验，`int` / `double` / `size_t` 共用；`filterItems<T, Pred>`：按条件筛选，用于关键字查询、类别筛选与低库存预警 |
| 类模板 | `PagedView<T>`：通用分页浏览，用于商品列表（`PagedView<const Product*>`）和历史订单（`PagedView<Order>`） |
| STL 容器与算法 | `std::vector`、`std::list`、`std::map`；`std::find_if`、`std::count_if`、`std::sort`、`std::accumulate`、`std::copy_if` |
| 异常处理 | `SupermarketException` 派生出 `FileIOException`、`InvalidInputException`、`InsufficientStockException`；菜单循环中由 `SupermarketApp::runSafely()` 统一捕获并提示；数据文件中格式错误的行会被跳过并给出行号提示 |
| 文件操作 | 4 个文本文件的读写，均使用 `std::fstream` |
| 界面美化 | 纯标准库实现的彩色状态栏、Unicode 边框表格（中英文混排对齐）、分页浏览 |

---

## 4. 目录与数据文件

```text
supermarket/
├── Makefile
├── README.md
├── ACCEPTANCE_CHECKLIST.md   # 验收自查清单与代码量统计
├── include/                  # 12 个头文件
├── src/                      # 10 个源文件
├── inventory.txt             # 商品：品名 货号 进价 售价 库存 销量 类型 扩展字段...
├── users.txt                 # 用户：用户名 密码 角色 累计消费 VIP等级 积分
├── cart.txt                  # 购物车：用户名 货号 品名 单价 数量
└── orders.txt                # 订单（首次结算后自动生成，不提交到 git）
```

订单号格式为 `ORD-YYYYMMDD-0001`。管理员"订单流水与分类营收统计"按实付金额统计（已扣除商品活动折扣和 VIP 折扣），各品类营收之和等于全店总流水；"销售统计"则按商品现行标价估算，两者口径不同，界面上有说明。

---

## 5. 小组分工

| 成员 | 负责模块 | 负责文件 |
| :--- | :--- | :--- |
| Member 1 | 异常类、界面工具、模板 | `Exceptions.h`、`ConsoleUI.h/.cpp`、`Templates.h` |
| Member 2 | 商品继承体系、库存管理 | `Product.h/.cpp`、`ProductTypes.h/.cpp`、`Inventory.h/.cpp` |
| Member 3 | 用户继承体系、账户、购物车、订单 | `User.h/.cpp`、`AccountManager.h/.cpp`、`CartItem.h`、`ShoppingCart.h/.cpp`、`Order.h/.cpp` |
| Member 4 | 主控界面与流程整合、构建与文档 | `SupermarketApp.h/.cpp`、`main.cpp`、`Makefile`、文档 |

各成员代码量见 [ACCEPTANCE_CHECKLIST.md](./ACCEPTANCE_CHECKLIST.md)。
