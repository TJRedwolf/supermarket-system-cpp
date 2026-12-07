#include "inventory.h"

static int find_item(int id) {
    int i;
    for (i = 0; i < count; i++) {
        if (goods[i].id == id) return i;
    }
    return -1;
}

static void reset_id(void) {
    int i;
    for (i = 0; i < count; i++) goods[i].id = i + 1;
}


static int inventory_is_empty(void) {
    if (count == 0) {
        printf("暂无库存信息！\n");
        return 1;
    }
    return 0;
}

static int choose_sort(void) {
    int choice;
    printf(">>>-------------------------------------\n");
    printf("请选择排序方式：\n");
    printf("1.默认(按货号)\n");
    printf("2.按售价升序\n");
    while (1) {
        choice = input_int("请选择对应数字1-2：");
        if (choice >= 1 && choice <= 2) return choice;
        printf("输入错误，请重新输入。\n");
    }
}

static int need_swap(struct item a, struct item b, int mode) {
    if (mode == 2) return a.out_price > b.out_price;
    return a.id > b.id;
}

static void sort_goods(int mode) {
    int i, j;
    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - 1 - i; j++) {
            if (need_swap(goods[j], goods[j + 1], mode)) {
                struct item temp = goods[j];
                goods[j] = goods[j + 1];
                goods[j + 1] = temp;
            }
        }
    }
}

void show_admin_goods(void) {
    int i;
    if (inventory_is_empty()) return;
    sort_goods(choose_sort());
    printf("+------+--------------+----------+----------+--------+\n");
    printf("| 货号 | ");
    print_text("品名", 12);
    printf(" | 进价     | 售价     | 库存   |\n");
    printf("+------+--------------+----------+----------+--------+\n");
    for (i = 0; i < count; i++) {
        printf("| %-4d | ", goods[i].id);
        print_text(goods[i].brand, 12);
        printf(" | %-8.2f | %-8.2f | %-6d |\n", goods[i].in_price, goods[i].out_price, goods[i].storage);
    }
    printf("+------+--------------+----------+----------+--------+\n");
}

void show_user_goods(void) {
    int i;
    if (inventory_is_empty()) return;
    sort_goods(choose_sort());
    printf("+------+--------------+----------+--------+\n");
    printf("| 货号 | ");
    print_text("品名", 12);
    printf(" | 售价     | 库存   |\n");
    printf("+------+--------------+----------+--------+\n");
    for (i = 0; i < count; i++) {
        printf("| %-4d | ", goods[i].id);
        print_text(goods[i].brand, 12);
        printf(" | %-8.2f | %-6d |\n", goods[i].out_price, goods[i].storage);
    }
    printf("+------+--------------+----------+--------+\n");
}

static void show_admin_goods_no_sort(void) {
    int i;
    printf("+------+--------------+----------+----------+--------+\n");
    printf("| 货号 | ");
    print_text("品名", 12);
    printf(" | 进价     | 售价     | 库存   |\n");
    printf("+------+--------------+----------+----------+--------+\n");
    for (i = 0; i < count; i++) {
        printf("| %-4d | ", goods[i].id);
        print_text(goods[i].brand, 12);
        printf(" | %-8.2f | %-8.2f | %-6d |\n", goods[i].in_price, goods[i].out_price, goods[i].storage);
    }
    printf("+------+--------------+----------+----------+--------+\n");
}

void add_goods(void) {
    char name[TEXT_LEN];
    printf("\n===== 建立库存信息 =====\n");
    printf("输入商品名为0时停止添加。\n");
    while (count < NUM) {
        input_string("\n请输入品名：", name);
        if (strcmp(name, "0") == 0) break;
        strcpy(goods[count].brand, name);
        goods[count].id = count + 1;
        goods[count].in_price = input_float("请输入进价：");
        goods[count].out_price = input_float("请输入售价：");
        goods[count].storage = input_int("请输入库存数量：");
        goods[count].sold = 0;
        if (goods[count].in_price < 0 ||
            goods[count].out_price < 0 ||
            goods[count].storage < 0) {
            printf("价格和数量不能为负，添加失败。\n");
            continue;
        }
        count++;
        printf("添加成功！\n");
    }
}

void query_admin_goods(void) {
    int choice, id, index, i, found = 0;
    char name[TEXT_LEN];
    if (inventory_is_empty()) return;
    printf("1.按货号查询\n");
    printf("2.按品名查询\n");
    choice = input_int("请选择查询方式：");
    if (choice == 1) {
        id = input_int("请输入商品货号：");
        index = find_item(id);
        if (index == -1) {
            printf("货号不存在！\n");
            return;
        }
        printf("+------+--------------+----------+----------+--------+\n");
        printf("| 货号 | ");
        print_text("品名", 12);
        printf(" | 进价     | 售价     | 库存   |\n");
        printf("+------+--------------+----------+----------+--------+\n");
        printf("| %-4d | ", goods[index].id);
        print_text(goods[index].brand, 12);
        printf(" | %-8.2f | %-8.2f | %-6d |\n", goods[index].in_price, goods[index].out_price, goods[index].storage);
        printf("+------+--------------+----------+----------+--------+\n");
    } else if (choice == 2) {
        input_string("请输入商品品名：", name);
        for (i = 0; i < count; i++) {
            if (strcmp(goods[i].brand, name) == 0) {
                if (!found) {
                    printf("+------+--------------+----------+----------+--------+\n");
                    printf("| 货号 | ");
                    print_text("品名", 12);
                    printf(" | 进价     | 售价     | 库存   |\n");
                    printf("+------+--------------+----------+----------+--------+\n");
                }
                printf("| %-4d | ", goods[i].id);
                print_text(goods[i].brand, 12);
                printf(" | %-8.2f | %-8.2f | %-6d |\n", goods[i].in_price, goods[i].out_price, goods[i].storage);
                found = 1;
            }
        }
        if (found) printf("+------+--------------+----------+----------+--------+\n");
        else printf("未找到该商品！\n");
    } else {
        printf("选择无效！\n");
    }
}

void query_user_goods(void) {
    int choice, id, index, i, found = 0;
    char name[TEXT_LEN];
    if (inventory_is_empty()) return;
    printf("1.按货号查询\n");
    printf("2.按品名查询\n");
    choice = input_int("请选择查询方式：");
    if (choice == 1) {
        id = input_int("请输入商品货号：");
        index = find_item(id);
        if (index == -1) {
            printf("货号不存在！\n");
            return;
        }
        printf("+------+--------------+----------+--------+\n");
        printf("| 货号 | ");
        print_text("品名", 12);
        printf(" | 售价     | 库存   |\n");
        printf("+------+--------------+----------+--------+\n");
        printf("| %-4d | ", goods[index].id);
        print_text(goods[index].brand, 12);
        printf(" | %-8.2f | %-6d |\n", goods[index].out_price, goods[index].storage);
        printf("+------+--------------+----------+--------+\n");
    } else if (choice == 2) {
        input_string("请输入商品品名：", name);
        for (i = 0; i < count; i++) {
            if (strcmp(goods[i].brand, name) == 0) {
                if (!found) {
                    printf("+------+--------------+----------+--------+\n");
                    printf("| 货号 | ");
                    print_text("品名", 12);
                    printf(" | 售价     | 库存   |\n");
                    printf("+------+--------------+----------+--------+\n");
                }
                printf("| %-4d | ", goods[i].id);
                print_text(goods[i].brand, 12);
                printf(" | %-8.2f | %-6d |\n", goods[i].out_price, goods[i].storage);
                found = 1;
            }
        }
        if (found) printf("+------+--------------+----------+--------+\n");
        else printf("未找到该商品！\n");
    } else {
        printf("选择无效！\n");
    }
}

void change_goods(void) {
    int id, index, choice, add_num;
    if (inventory_is_empty()) return;
    id = input_int("请输入要修改的商品货号：");
    index = find_item(id);
    if (index == -1) {
        printf("货号不存在！\n");
        return;
    }
    printf("1.修改进价\n");
    printf("2.修改售价\n");
    printf("3.修改库存\n");
    printf("4.修改品名\n");
    printf("5.补货\n");
    choice = input_int("请选择要修改的内容：");
    if (choice == 1) {
        goods[index].in_price = input_float("请输入新的进价：");
    } else if (choice == 2) {
        goods[index].out_price = input_float("请输入新的售价：");
    } else if (choice == 3) {
        goods[index].storage = input_int("请输入新的库存：");
    } else if (choice == 4) {
        {
            char name[TEXT_LEN];
            input_string("请输入新的商品品名：", name);
            if (name[0] == '\0') {
                printf("商品名不能为空！\n");
                return;
            }
            strcpy(goods[index].brand, name);
        }
    } else if (choice == 5) {
        add_num = input_int("请输入补货数量：");
        if (add_num <= 0) {
            printf("补货数量必须大于0！\n");
            return;
        }
        goods[index].storage += add_num;
    } else {
        printf("选择无效！\n");
        return;
    }
    printf("修改成功！\n");
}

void delete_goods(void) {
    int id, index, i;
    char confirm;
    if (inventory_is_empty()) return;
    show_admin_goods_no_sort();
    id = input_int("请输入要删除的商品货号：");
    index = find_item(id);
    if (index == -1) {
        printf("货号不存在！\n");
        return;
    }
    printf("确认删除 [%s] 吗？", goods[index].brand);
    confirm = input_char("(y/n)：");
    if (confirm != 'y' && confirm != 'Y') {
        printf("已取消删除。\n");
        return;
    }
    for (i = index; i < count - 1; i++) goods[i] = goods[i + 1];
    count--;
    reset_id();
    printf("删除成功！\n");
}

void sales_count(void) {
    int i;
    float stock_cost = 0;
    float stock_value = 0;
    float sales_money = 0;
    float profit = 0;
    if (inventory_is_empty()) return;
    printf("\n========== 销售统计 ==========\n");
    printf("+------+--------------+----------+----------+--------+--------+\n");
    printf("| 货号 | ");
    print_text("品名", 12);
    printf(" | 进价     | 售价     | 库存   | 已售   |\n");
    printf("+------+--------------+----------+----------+--------+--------+\n");
    for (i = 0; i < count; i++) {
        printf("| %-4d | ", goods[i].id);
        print_text(goods[i].brand, 12);
        printf(" | %-8.2f | %-8.2f | %-6d | %-6d |\n",
               goods[i].in_price, goods[i].out_price, goods[i].storage, goods[i].sold);
        stock_cost += goods[i].in_price * goods[i].storage;
        stock_value += goods[i].out_price * goods[i].storage;
        sales_money += goods[i].out_price * goods[i].sold;
        profit += (goods[i].out_price - goods[i].in_price) * goods[i].sold;
    }
    printf("+------+--------------+----------+----------+--------+--------+\n");
    printf("库存总成本：%.2f 元\n", stock_cost);
    printf("库存总价值：%.2f 元\n", stock_value);
    printf("已实现销售额：%.2f 元\n", sales_money);
    printf("已实现利润：%.2f 元\n", profit);
}
