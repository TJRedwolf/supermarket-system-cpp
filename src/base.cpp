#include "base.h"
void sleep_ms(unsigned int ms) {
    clock_t start = clock();
    while ((clock() - start) * 1000 / CLOCKS_PER_SEC < ms);
}
void clear_console(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
void pause_console(void) {
    int ch;
    printf("按回车键继续...");
    fflush(stdout);
    while ((ch = getchar()) != '\n' && ch != EOF);
}
static int read_line(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) {
        return 0;
    }
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}
int input_int(const char *tip) {
    char line[128];
    char *end;
    long x;
    while (1) {
        printf("%s", tip);
        if (!read_line(line, sizeof(line))) {
            return 0;
        }
        x = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t') end++;
        if (end != line && (*end == '\0')) {
            return (int)x;
        }
        printf("输入错误，请重新输入：");
    }
}
float input_float(const char *tip) {
    char line[128];
    char *end;
    float x;
    while (1) {
        printf("%s", tip);
        if (!read_line(line, sizeof(line))) {
            return 0.0f;
        }
        x = strtof(line, &end);
        while (*end == ' ' || *end == '\t') end++;
        if (end != line && (*end == '\0')) {
            return x;
        }
        printf("输入错误，请重新输入：");
    }
}
void input_string(const char *tip, char s[]) {
    printf("%s", tip);
    read_line(s, TEXT_LEN);
}
char input_char(const char *tip) {
    char line[32];
    printf("%s", tip);
    if (!read_line(line, sizeof(line))) {
        return '\0';
    }
    return line[0];
}
void print_text(const char *s, int width) {
    int i = 0;
    int used = 0;
    int space;
    while (s[i] != '\0') {
        if ((unsigned char)s[i] < 128) {
            used++;
            i++;
        } else {
            used += 2;
            i += 3;
        }
    }
    printf("%s", s);
    space = width - used;
    while (space-- > 0) putchar(' ');
}
void loading(void) {
    int i;
    printf("--- 加载中");
    for (i = 0; i < 6; i++) {
        printf(".");
        fflush(stdout);
        sleep_ms(75);
    }
    printf("\n");
}
int select_role(void) {
    int select;
    printf("\n请选择操作：\n");
    printf("用户名和密码最长 %d 个字符。请输入时尽量不要超过。\n", TEXT_LEN - 1);
    printf("1.用户注册\n");
    printf("2.用户登录\n");
    printf("3.管理员登录\n");
    printf("4.退出系统\n");
    printf(">>>-------------------------------------\n");
    while (1) {
        select = input_int("请选择对应数字1-4：");
        if (select >= 1 && select <= 4) return select;
        printf("输入错误，请重新输入。\n");
    }
}//选择角色
int admin_menu(void) {
    int select;
    printf("\n===== 管理员菜单 =====\n");
    printf("1.建立库存信息\n");
    printf("2.显示库存信息\n");
    printf("3.查询商品\n");
    printf("4.修改商品信息\n");
    printf("5.删除商品\n");
    printf("6.销售统计\n");
    printf("7.返回上级\n");
    printf(">>>-------------------------------------\n");
    while (1) {
        select = input_int("请选择对应数字1-7：");
        if (select >= 1 && select <= 7) return select;
        printf("输入错误，请重新输入。\n");
    }
}//管理员菜单
int user_menu(void) {
    int select;
    printf("\n===== 用户菜单 =====\n");
    printf("1.显示库存信息\n");
    printf("2.查询商品\n");
    printf("3.购物车\n");
    printf("4.结算\n");
    printf("5.修改密码\n");
    printf("6.返回上级\n");
    printf(">>>-------------------------------------\n");
    while (1) {
        select = input_int("请选择对应数字1-6：");
        if (select >= 1 && select <= 6) return select;
        printf("输入错误，请重新输入。\n");
    }
}
