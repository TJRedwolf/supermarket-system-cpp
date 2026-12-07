#include "cart.h"

static int cart_item_count(int id) {
    int i, total = 0;
    for (i = 0; i < cart_count; i++) {
        if (shopping_cart[i].id == id) total += shopping_cart[i].num;
    }
    return total;
}

static int find_cart_item(int id) {
    int i;
    for (i = 0; i < cart_count; i++) {
        if (shopping_cart[i].id == id) return i;
    }
    return -1;
}

void load_cart(void) {
    FILE *fp;
    char file_user[TEXT_LEN];
    int i;
    cart_count = 0;
    fp = fopen("cart.txt", "r");
    if (fp == NULL) return;
    while (cart_count < NUM &&
           fscanf(fp, "%99s %d %99s %f %d",
                  file_user,
                  &shopping_cart[cart_count].id,
                   shopping_cart[cart_count].brand,
                  &shopping_cart[cart_count].price,
                  &shopping_cart[cart_count].num) == 5) {
        if (strcmp(file_user, current_user) != 0) continue;
        for (i = 0; i < cart_count; i++) {
            if (shopping_cart[i].id == shopping_cart[cart_count].id) {
                shopping_cart[i].num += shopping_cart[cart_count].num;
                break;
            }
        }
        if (i == cart_count) cart_count++;
    }
    fclose(fp);
}

void save_cart(void) {
    FILE *fp;
    FILE *tmp;
    char file_user[TEXT_LEN];
    char name[TEXT_LEN];
    int id;
    float price;
    int num;
    int i;
    if (current_user[0] == '\0') return;
    fp = fopen("cart.txt", "r");
    tmp = fopen("cart.tmp", "w");
    if (tmp == NULL) {
        printf("购物车保存失败！\n");
        if (fp != NULL) fclose(fp);
        return;
    }
    if (fp != NULL) {
        while (fscanf(fp, "%99s %d %99s %f %d",
                      file_user, &id, name, &price, &num) == 5) {
            if (strcmp(file_user, current_user) != 0) {
                fprintf(tmp, "%s %d %s %.2f %d\n", file_user, id, name, price, num);
            }
        }
        fclose(fp);
    }
    for (i = 0; i < cart_count; i++) {
        fprintf(tmp, "%s %d %s %.2f %d\n",
                current_user,
                shopping_cart[i].id,
                shopping_cart[i].brand,
                shopping_cart[i].price,
                shopping_cart[i].num);
    }
    fclose(tmp);
    remove("cart.txt");
    rename("cart.tmp", "cart.txt");
}

static void add_cart(void) {
    int id, index, num, old_cart_index, can_buy;
    char again = 'y';
    while (again == 'y' || again == 'Y') {
        show_user_goods();
        id = input_int("请选择商品货号：");
        index = -1;
        for (int i = 0; i < count; i++) {
            if (goods[i].id == id) {
                index = i;
                break;
            }
        }
        if (index == -1) {
            printf("货号不存在！\n");
            again = input_char("是否继续购物？(y/n)：");
            continue;
        }
        can_buy = goods[index].storage - cart_item_count(id);
        if (can_buy <= 0) {
            printf("库存不足！\n");
            again = input_char("是否继续购物？(y/n)：");
            continue;
        }
        printf("当前最多可购买：%d\n", can_buy);
        num = input_int("请输入购买数量：");
        if (num <= 0 || num > can_buy) {
            printf("购买数量不合法！\n");
            again = input_char("是否继续购物？(y/n)：");
            continue;
        }
        old_cart_index = find_cart_item(id);
        if (old_cart_index != -1) {
            shopping_cart[old_cart_index].num += num;
        } else {
            if (cart_count >= NUM) {
                printf("购物车已满！\n");
                return;
            }
            shopping_cart[cart_count].id = goods[index].id;
            strcpy(shopping_cart[cart_count].brand, goods[index].brand);
            shopping_cart[cart_count].price = goods[index].out_price;
            shopping_cart[cart_count].num = num;
            cart_count++;
        }
        printf("已加入购物车！\n");
        again = input_char("是否继续购物？(y/n)：");
    }
}

static void delete_cart(void) {
    int num, i;
    if (cart_count == 0) {
        printf("购物车为空！\n");
        return;
    }
        {
            int i;
            if (cart_count == 0) {
                printf("购物车为空！\n");
                return;
            }
            printf("\n========== 购物车 ==========\n");
            printf("+------+------+--------------+----------+--------+----------+\n");
            printf("| 序号 | 货号 | ");
            print_text("品名", 12);
            printf(" | 单价     | 数量   | 小计     |\n");
            printf("+------+------+--------------+----------+--------+----------+\n");
            for (i = 0; i < cart_count; i++) {
                printf("| %-4d | %-4d | ", i + 1, shopping_cart[i].id);
                print_text(shopping_cart[i].brand, 12);
                printf(" | %-8.2f | %-6d | %-8.2f |\n",
                       shopping_cart[i].price,
                       shopping_cart[i].num,
                       shopping_cart[i].price * shopping_cart[i].num);
            }
            printf("+------+------+--------------+----------+--------+----------+\n");
        }
    num = input_int("请输入要删除的商品序号：");
    if (num < 1 || num > cart_count) {
        printf("序号无效！\n");
        return;
    }
    for (i = num - 1; i < cart_count - 1; i++) {
        shopping_cart[i] = shopping_cart[i + 1];
    }
    cart_count--;
    printf("删除成功！\n");
}

static void change_cart_num(void) {
    int num, new_num, index, good_index;
    if (cart_count == 0) {
        printf("购物车为空！\n");
        return;
    }
    {
        int i;
        if (cart_count == 0) {
            printf("购物车为空！\n");
            return;
        }
        printf("\n========== 购物车 ==========\n");
        printf("+------+------+--------------+----------+--------+----------+\n");
        printf("| 序号 | 货号 | ");
        print_text("品名", 12);
        printf(" | 单价     | 数量   | 小计     |\n");
        printf("+------+------+--------------+----------+--------+----------+\n");
        for (i = 0; i < cart_count; i++) {
            printf("| %-4d | %-4d | ", i + 1, shopping_cart[i].id);
            print_text(shopping_cart[i].brand, 12);
            printf(" | %-8.2f | %-6d | %-8.2f |\n",
                   shopping_cart[i].price,
                   shopping_cart[i].num,
                   shopping_cart[i].price * shopping_cart[i].num);
        }
        printf("+------+------+--------------+----------+--------+----------+\n");
    }
    num = input_int("请输入要修改的商品序号：");
    if (num < 1 || num > cart_count) {
        printf("序号无效！\n");
        return;
    }
    index = num - 1;
    good_index = -1;
    for (int i = 0; i < count; i++) {
        if (goods[i].id == shopping_cart[index].id) {
            good_index = i;
            break;
        }
    }
    if (good_index == -1) {
        printf("该商品已不存在，无法修改。\n");
        return;
    }
    printf("当前库存：%d\n", goods[good_index].storage);
    new_num = input_int("请输入新的购买数量：");
    if (new_num <= 0 || new_num > goods[good_index].storage) {
        printf("数量不合法！\n");
        return;
    }
    shopping_cart[index].num = new_num;
    printf("修改成功！\n");
}

void cart_menu(void) {
    int choice;
    while (1) {
        printf("\n===== 购物车 =====\n");
        printf("1.购物\n");
        printf("2.查看当前购物车\n");
        printf("3.删除商品\n");
        printf("4.修改数量\n");
        printf("5.清空购物车\n");
        printf("6.退出购物车\n");
        choice = input_int("请选择对应数字1-6：");
        if (choice == 1) {
            add_cart();
        } else if (choice == 2) {
            {
            int i;
            if (cart_count == 0) {
                printf("购物车为空！\n");
                return;
            }
            printf("\n========== 购物车 ==========\n");
            printf("+------+------+--------------+----------+--------+----------+\n");
            printf("| 序号 | 货号 | ");
            print_text("品名", 12);
            printf(" | 单价     | 数量   | 小计     |\n");
            printf("+------+------+--------------+----------+--------+----------+\n");
            for (i = 0; i < cart_count; i++) {
                printf("| %-4d | %-4d | ", i + 1, shopping_cart[i].id);
                print_text(shopping_cart[i].brand, 12);
                printf(" | %-8.2f | %-6d | %-8.2f |\n",
                       shopping_cart[i].price,
                       shopping_cart[i].num,
                       shopping_cart[i].price * shopping_cart[i].num);
            }
            printf("+------+------+--------------+----------+--------+----------+\n");
        }
        } else if (choice == 3) {
            delete_cart();
        } else if (choice == 4) {
            change_cart_num();
        } else if (choice == 5) {
            char confirm;
            if (cart_count == 0) {
                printf("购物车为空！\n");
                continue;
            }
            confirm = input_char("确认清空购物车？(y/n)：");
            if (confirm == 'y' || confirm == 'Y') {
                cart_count = 0;
                printf("购物车已清空！\n");
            } else {
                printf("已取消清空。\n");
            }
        } else if (choice == 6) {
            break;
        } else {
            printf("选择无效！\n");
        }
    }
}

void checkout(void) {
    int i, index;
    float total = 0;
    float pay;
    if (cart_count == 0) {
        printf("购物车为空，无法结算！\n");
        return;
    }
    for (i = 0; i < cart_count; i++) {
        index = -1;
        for (int j = 0; j < count; j++) {
            if (goods[j].id == shopping_cart[i].id) {
                index = j;
                break;
            }
        }
        if (index == -1 || shopping_cart[i].num > goods[index].storage) {
            printf("购物车中有商品库存不足，无法结算！\n");
            return;
        }
    }
    printf("\n========== 结算清单 ==========\n");
    printf("+------+------+--------------+----------+--------+----------+\n");
    printf("| 序号 | 货号 | ");
    print_text("品名", 12);
    printf(" | 单价     | 数量   | 小计     |\n");
    printf("+------+------+--------------+----------+--------+----------+\n");
    for (i = 0; i < cart_count; i++) {
        printf("| %-4d | %-4d | ", i + 1, shopping_cart[i].id);
        print_text(shopping_cart[i].brand, 12);
        printf(" | %-8.2f | %-6d | %-8.2f |\n",
               shopping_cart[i].price,
               shopping_cart[i].num,
               shopping_cart[i].price * shopping_cart[i].num);
        total += shopping_cart[i].price * shopping_cart[i].num;
    }
    printf("+------+------+--------------+----------+--------+----------+\n");
    printf("应付金额：%.2f 元\n", total);
    pay = input_float("请输入实付金额：");
    if (pay < total) {
        printf("金额不足，交易取消，购物车保留。\n");
        return;
    }
    for (i = 0; i < cart_count; i++) {
        index = -1;
        for (int j = 0; j < count; j++) {
            if (goods[j].id == shopping_cart[i].id) {
                index = j;
                break;
            }
        }
        goods[index].storage -= shopping_cart[i].num;
        goods[index].sold += shopping_cart[i].num;
    }
    printf("找零：%.2f 元\n", pay - total);
    printf("结算成功，感谢您的光临！\n");
    cart_count = 0;
    save_cart();
    save_inventory();
}
