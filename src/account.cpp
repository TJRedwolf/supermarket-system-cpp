#include "account.h"

int register_user(void) {
    FILE *fp;
    char username[TEXT_LEN];
    char password[TEXT_LEN];
    char file_user[TEXT_LEN];
    char file_password[TEXT_LEN];
    printf("\n===== 用户注册 =====\n");
    input_string("请输入用户名：", username);
    fp = fopen("users.txt", "r");
    if (fp != NULL) {
        while (fscanf(fp, "%99s %99s", file_user, file_password) == 2) {
            if (strcmp(file_user, username) == 0) {
                printf("该用户名已存在！\n");
                fclose(fp);
                return 0;
            }
        }
        fclose(fp);
    }
    input_string("请输入密码：", password);
    fp = fopen("users.txt", "a");
    if (fp == NULL) {
        printf("文件打开失败！\n");
        return 0;
    }
    fprintf(fp, "%s %s\n", username, password);
    fclose(fp);
    printf("注册成功！请登录。\n");
    loading();
    clear_console();
    return 1;
}

int login_user(void) {
    FILE *fp;
    char username[TEXT_LEN];
    char password[TEXT_LEN];
    char file_user[TEXT_LEN];
    char file_password[TEXT_LEN];
    printf("\n===== 用户登录 =====\n");
    input_string("请输入用户名：", username);
    input_string("请输入密码：", password);
    fp = fopen("users.txt", "r");
    if (fp == NULL) {
        printf("用户文件不存在，请先注册！\n");
        return 0;
    }
    while (fscanf(fp, "%99s %99s", file_user, file_password) == 2) {
        if (strcmp(file_user, username) == 0 &&
            strcmp(file_password, password) == 0) {
            fclose(fp);
            strcpy(current_user, username);
            load_cart();
            printf("登录成功，欢迎 %s！\n", username);
            loading();
            clear_console();
            return 1;
        }
    }
    fclose(fp);
    printf("用户名或密码错误！\n");
    return 0;
}

void change_password(void) {
    FILE *fp;
    char old_password[TEXT_LEN];
    char new_password[TEXT_LEN];
    char confirm_password[TEXT_LEN];
    char users[100][TEXT_LEN];
    char passwords[100][TEXT_LEN];
    int user_count = 0;
    int found = 0;
    int i;
    if (current_user[0] == '\0') {
        printf("请先登录用户账号！\n");
        return;
    }
    printf("\n===== 修改密码 =====\n");
    input_string("请输入旧密码：", old_password);
    input_string("请输入新密码：", new_password);
    input_string("请再次输入新密码：", confirm_password);
    if (strcmp(new_password, confirm_password) != 0) {
        printf("两次输入不一致！\n");
        return;
    }
    fp = fopen("users.txt", "r");
    if (fp == NULL) {
        printf("用户文件不存在！\n");
        return;
    }
    while (user_count < 100 &&
           fscanf(fp, "%99s %99s",
                  users[user_count],
                  passwords[user_count]) == 2) {
        if (strcmp(users[user_count], current_user) == 0 &&
            strcmp(passwords[user_count], old_password) == 0) {
            strcpy(passwords[user_count], new_password);
            found = 1;
        }
        user_count++;
    }
    fclose(fp);
    if (!found) {
        printf("旧密码错误！\n");
        return;
    }
    fp = fopen("users.txt", "w");
    if (fp == NULL) {
        printf("文件打开失败！\n");
        return;
    }
    for (i = 0; i < user_count; i++) {
        fprintf(fp, "%s %s\n", users[i], passwords[i]);
    }
    fclose(fp);
    printf("密码修改成功！\n");
}

void load_inventory(void) {
    FILE *fp = fopen("inventory.txt", "r");
    count = 0;
    if (fp == NULL) {
        return;
    }
    while (count < NUM &&
           fscanf(fp, "%99s %d %f %f %d %d",
                  goods[count].brand,
                  &goods[count].id,
                  &goods[count].in_price,
                  &goods[count].out_price,
                  &goods[count].storage,
                  &goods[count].sold) == 6) {
        count++;
    }
    fclose(fp);
}
void save_inventory(void) {
    FILE *fp = fopen("inventory.txt", "w");
    int i;
    if (fp == NULL) {
        printf("保存失败！\n");
        return;
    }
    for (i = 0; i < count; i++) {
        fprintf(fp, "%s %d %.2f %.2f %d %d\n",
                goods[i].brand,
                goods[i].id,
                goods[i].in_price,
                goods[i].out_price,
                goods[i].storage,
                goods[i].sold);
    }
    fclose(fp);
    printf("库存已保存到 inventory.txt\n");
}
