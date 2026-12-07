#include "base.h"
#include "shop.h"
struct item goods[NUM]; 
struct cart shopping_cart[NUM]; 
int count = 0; 
int cart_count = 0; 
char current_user[TEXT_LEN] = ""; 
int main(void) {
    int role;
    load_inventory(); 
    if (count > 0) {
        printf("已加载%d种商品\n\n", count);
    }
    printf("*************************************\n");
    printf("\t欢迎进入超市管理系统\n");
    printf("*************************************\n");
    loading();
    clear_console();
    while (1) { 
        role = select_role();
        if (role == 1) {
            register_user();
        } 
        else if (role == 2) {
            if (login_user()) {
                while (1) { 
                    int choice = user_menu();
                    if (choice == 6) {
                        char confirm;
                        confirm = input_char("确认返回上级吗？(y/n)：");
                        if (confirm != 'y' && confirm != 'Y') {
                            continue;
                        }
                        save_cart(); 
                        current_user[0] = '\0'; 
                        clear_console(); 
                        break; 
                    }
                    dispatch_user(choice); 
                }
            }
        } 
        else if (role == 3) {
            char password[TEXT_LEN];
            input_string("请输入管理员密码：", password);
            if (strcmp(password, "admin") != 0) {
                printf("密码错误！\n");
                continue;
            }
            printf("管理员登录成功！\n");
            loading();
            clear_console();
            while (1) { 
                int choice = admin_menu();
                if (choice == 7) {
                    clear_console(); 
                    break; 
                }
                dispatch_admin(choice); 
            }
        } else if (role == 4) {
            char confirm;
            confirm = input_char("确认退出系统吗？(y/n)：");
            if (confirm == 'y' || confirm == 'Y') {
                save_cart(); 
                save_inventory(); 
                printf("欢迎下次使用\n"); 
                pause_console(); 
                return 0; 
            }
        }
    }
}
