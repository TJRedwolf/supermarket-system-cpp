#include "shop.h"

void dispatch_admin(int choice) {
    if (choice == 1) {
        add_goods();
    } else if (choice == 2) {
        show_admin_goods();
    } else if (choice == 3) {
        query_admin_goods();
    } else if (choice == 4) {
        change_goods();
    } else if (choice == 5) {
        delete_goods();
    } else if (choice == 6) {
        sales_count();
    }
}

void dispatch_user(int choice) {
    if (choice == 1) {
        show_user_goods();
    } else if (choice == 2) {
        query_user_goods();
    } else if (choice == 3) {
        cart_menu();
    } else if (choice == 4) {
        checkout();
    } else if (choice == 5) {
        change_password();
    }
}
