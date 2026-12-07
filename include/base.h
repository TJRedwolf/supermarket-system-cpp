#ifndef BASE_H
#define BASE_H
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define NUM 1000//最大商品数量
#define TEXT_LEN 100//最大文本长度
struct item {
    char brand[TEXT_LEN];
    int id;
    float in_price;
    float out_price;
    int storage;
    int sold;
};//商品结构体
struct cart {
    char brand[TEXT_LEN];
    int id;
    float price;
    int num;
};//购物车结构体
extern struct item goods[NUM];//库存商品数组
extern struct cart shopping_cart[NUM];//购物车数组
extern int count;//库存商品数量
extern int cart_count;//购物车商品数量
extern char current_user[TEXT_LEN];//当前用户
void sleep_ms(unsigned int ms);//睡眠
void clear_console(void);//清屏
void pause_console(void);//暂停
void input_string(const char *tip, char s[]);//输入字符串
int input_int(const char *tip);//输入整数
float input_float(const char *tip);//输入浮点数
char input_char(const char *tip);//输入字符
void print_text(const char *s, int width);//打印文本
void loading(void);//加载动画
int select_role(void);//选择角色
int admin_menu(void);//管理员菜单
int user_menu(void);//用户菜单
#endif
