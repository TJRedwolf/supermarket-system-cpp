# 超市管理系统 C++17 面向对象重构路线图 (ROADMAP)

本项目将原有的 C 风格超市管理系统（`base` / `account` / `inventory` / `cart` / `shop` / `main`）按 **7 个阶段、22 个步骤** 重构为纯正的 **C++17 面向对象架构**。

---

## 一、技术约束与质量标准

- **编译标准**：`g++ -std=c++17 -Wall -Wextra -Iinclude`，全过程保持 **0 警告、0 错误**。
- **依赖限制**：仅使用 C++17 标准库，禁止引入任何第三方库。
- **全局状态**：禁止全局变量（`main` 或局部静态/常量除外）。
- **数据兼容**：向后兼容现有 `inventory.txt`、`users.txt`、`cart.txt` 数据格式。
- **代码规模**：4 名开发成员每人有效代码行数 **>= 350 行**，项目总有效代码行数 **>= 1000 行**。
- **内存安全**：通过 `-fsanitize=address` 内存检测，无泄漏与越界访问。
- **Git 规范**：所有提交信息使用中文；禁止提交 `build/` 产物；未经协调者或用户明确指示禁止 `git push`。

---

## 二、4 人小组模块分工与文件所有权

| 成员角色 | 负责模块 | 严格文件所有权 |
| :--- | :--- | :--- |
| **Member 1 (`ui-core`)** | 终端 UI 工具、异常体系、泛型模板 | `include/Exceptions.h`<br>`include/ConsoleUI.h`<br>`src/ConsoleUI.cpp`<br>`include/Templates.h` |
| **Member 2 (`inventory-dev`)** | 商品实体、商品多态子类、库存管理 | `include/Product.h`<br>`src/Product.cpp`<br>`include/ProductTypes.h`<br>`src/ProductTypes.cpp`<br>`include/Inventory.h`<br>`src/Inventory.cpp` |
| **Member 3 (`user-trade-dev`)** | 用户体系、账户管理、购物车、订单记录 | `include/User.h`<br>`src/User.cpp`<br>`include/AccountManager.h`<br>`src/AccountManager.cpp`<br>`include/CartItem.h`<br>`include/ShoppingCart.h`<br>`src/ShoppingCart.cpp`<br>`include/Order.h`<br>`src/Order.cpp` |
| **Member 4 (`app-integrator`)** | 应用主控、构建配置、文档验收、旧文件清理与 Git 提交 | `include/SupermarketApp.h`<br>`src/SupermarketApp.cpp`<br>`src/main.cpp`<br>`Makefile`<br>`ROADMAP.md`<br>`ACCEPTANCE_CHECKLIST.md`<br>旧 C 文件清理及全部 `git add / commit` |

> **协作规则**：每位成员仅修改自己名下的文件；新增头文件统一使用**首字母大写命名**（如 `Product.h`、`Inventory.h`、`AccountManager.h`、`ShoppingCart.h`），避免在 Step 1.4 清理旧文件前与旧小写头文件发生冲突。

---

## 三、7 阶段 22 步重构计划

### 阶段 0：基线准备与规划 (Wave 0)
- **Step 0**：确认 C++17 可编译的 C 基线代码（`Makefile`、`inventory.txt`、`users.txt`、`cart.txt`），建立 `ROADMAP.md` 明确 4 人职责与分支/提交规范。

### 阶段 1：核心基础设施与数据层面向对象化 (Steps 1.1 – 1.4)
- **Step 1.1 (`ui-core`)**：建立 `Exceptions.h`（`SupermarketException` 及其子类 `FileIOException`、`InvalidInputException`、`InsufficientStockException`）与 `ConsoleUI` 终端工具类（清屏、暂停、延时、加载动画、UTF-8 宽度计算与对齐、基于 `std::cin` 的安全输入与校验）。
- **Step 1.2 (`inventory-dev`)**：实现 `Product` 与 `Inventory` 类，使用 `std::vector` 与 `std::fstream` 替代固定数组与 `FILE*`，保持对 `inventory.txt` 的读写兼容。
- **Step 1.3 (`user-trade-dev`)**：实现 `CartItem`、`ShoppingCart`（基于 `std::list`）以及 `AccountManager`，替代旧链表的手动内存管理，保持对 `users.txt` 与 `cart.txt` 的读写兼容。
- **Step 1.4 (`app-integrator`)**：实现 `SupermarketApp` 与新 `main.cpp` 串联各模块，移除旧版 C 风格文件（`include/base.h`、`account.h`、`inventory.h`、`cart.h`、`shop.h` 与 `src/base.cpp`、`account.cpp`、`inventory.cpp`、`cart.cpp`、`shop.cpp`），更新 `Makefile` 并完成 Gate 1 验收。

### 阶段 2：商品与用户体系多态扩展 (Steps 2.1 – 2.4)
- **Step 2.1 (`inventory-dev`)**：设计 `Product` 虚基类接口（如虚析构、品类标识、折扣/保质期/扩展属性格式化与序列化），为多态商品奠定基础。
- **Step 2.2 (`inventory-dev`)**：在 `ProductTypes.h/.cpp` 中实现具体派生商品类（如生鲜食品、日用品、电子产品等），覆盖差异化定价/展示/持久化逻辑，并在 `Inventory` 中通过智能指针（`std::unique_ptr` / `std::shared_ptr`）统一管理。
- **Step 2.3 (`user-trade-dev`)**：抽离 `User` 实体基类与角色派生体系（普通顾客、VIP/会员、管理员等），完善权限判定与折扣策略，重构 `AccountManager` 管理多态或角色化用户集合。
- **Step 2.4 (`app-integrator`)**：在 `SupermarketApp` 中接入多态商品录入/展示与角色菜单路由，确保新增品类与用户角色全流程可用。

### 阶段 3：泛型模板与容器算法升级 (Steps 3.1 – 3.3)
- **Step 3.1 (`ui-core`)**：创建 `include/Templates.h`，提供通用分页展示、条件筛选、排序比较器或通用输入/查找模板工具函数，减少各模块重复的遍历与表格渲染代码。
- **Step 3.2 (`inventory-dev` & `user-trade-dev`)**：在 `Inventory`、`AccountManager`、`ShoppingCart` 中应用 `Templates.h` 与 `<algorithm>` 标准算法（`std::find_if`、`std::sort`、`std::accumulate` 等）重构检索、排序与统计逻辑。
- **Step 3.3 (`app-integrator`)**：在 `SupermarketApp` 中集成排序浏览、关键字搜索与分页菜单交互。

### 阶段 4：订单系统、结算事务与异常安全 (Steps 4.1 – 4.3)
- **Step 4.1 (`user-trade-dev`)**：实现 `Order.h/.cpp`，封装订单编号、时间戳、用户信息、明细快照与总金额，支持订单历史持久化与查询。
- **Step 4.2 (`inventory-dev` & `user-trade-dev`)**：强化结账事务与异常边界——库存不足时抛出 `InsufficientStockException`，文件读写失败时抛出 `FileIOException`，确保扣减库存与生成订单的原子性与状态一致性。
- **Step 4.3 (`app-integrator`)**：在 `SupermarketApp` 顶层及各业务入口完善 `try-catch` 异常捕获与友好提示，配合 `verifier` 完成 `-fsanitize=address` 内存安全与代码行数检查。

### 阶段 5：用户体验增强与管理员运营功能 (Steps 5.1 – 5.3)
- **Step 5.1 (`ui-core`)**：增强 `ConsoleUI` 表格边框、进度反馈与多语言/中文对齐细节，统一各界面视觉风格。
- **Step 5.2 (`inventory-dev` & `user-trade-dev`)**：补充管理员库存预警（低库存提示）、商品上下架/调价、销售与订单统计汇总功能。
- **Step 5.3 (`app-integrator`)**：整合管理员驾驶舱与顾客购物全流程导航，优化返回/退出与错误恢复路径。

### 阶段 6：构建规范化与全量自动化测试 (Steps 6.1 – 6.3)
- **Step 6.1 (`app-integrator`)**：完善 `Makefile`（支持 `all`、`run`、`clean` 及 ASan 调试目标），确保增量编译依赖正确。
- **Step 6.2 (`verifier` 协同全员)**：执行管道化端到端功能测试、边界输入测试（非法字符、负数、超库存、空购物车、并发文件恢复）及 `-fsanitize=address` 全流程回归。
- **Step 6.3 (`app-integrator`)**：修复回归阶段发现的所有编译警告、逻辑缺陷或内存问题，确保数据文件恢复洁净。

### 阶段 7：终验清单与交付收尾 (Steps 7.1 – 7.2)
- **Step 7.1 (`app-integrator`)**：编写 `ACCEPTANCE_CHECKLIST.md`，逐项核对编译、零全局变量、有效代码行数（各成员 >= 350 行、总计 >= 1000 行）、ASan 检测与全部核心业务场景。
- **Step 7.2 (`app-integrator` & `coordinator`)**：完成最终 Git 提交整理与工作区状态核查，向协调者提交最终验收报告。
