#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "base.h"
#include "cart.h"

int register_user(void);//用户注册
int login_user(void);//用户登录
void change_password(void);//修改密码
void load_inventory(void);//加载商品信息
void save_inventory(void);//保存商品信息

#endif
