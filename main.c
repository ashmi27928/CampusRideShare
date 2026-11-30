/*
 * main.c - Campus Ride-Sharing System: menus
 *
 *   00. Starting Menu  ->  1. Login     -> Main Menu
 *                      ->  2. Register  -> Login
 *                      ->  3. Exit
 *
 *   0. Main Menu       ->  1. Create a Ride   2. Find Rides
 *                          3. My Rides        4. Logout -> Starting Menu
 */
#include <stdio.h>
#include "ride.h"

void main_menu(User *u);

/* ===================== 00. STARTING MENU ===================== */
int main(void)
{
    User user;
    int choice;

    create_files();

    while (1) {
        clear_screen();
        printf("\n");
        printf("        =========================================\n");
        printf("               CAMPUS RIDE-SHARING SYSTEM\n");
        printf("        =========================================\n\n");
        printf("                    Welcome, Student!\n\n");
        printf("                   1. Login\n");
        printf("                   2. Register\n");
        printf("                   3. Exit\n\n");
        printf("        -----------------------------------------\n");

        choice = read_choice(1, 3);

        switch (choice) {
        case 1:                                     /* 01. Login    */
            if (login_user(&user))
                main_menu(&user);
            break;

        case 2:                                     /* 02. Register */
            if (register_user() && login_user(&user))
                main_menu(&user);
            break;

        case 3:                                     /* 03. Exit     */
            clear_screen();
            printf("\n");
            printf("        =========================================\n\n");
            printf("                 Thank you for using the\n");
            printf("               CAMPUS RIDE-SHARING SYSTEM!\n\n");
            printf("                        Goodbye!\n\n");
            printf("        =========================================\n\n");
            return 0;
        }
    }
}

/* ======================= 0. MAIN MENU ======================= */
void main_menu(User *u)
{
    char first[NAME_LEN];
    int choice;

    first_name(u->name, first);

    while (1) {
        clear_screen();
        printf("\n");
        printf("        =========================================\n");
        printf("               CAMPUS RIDE-SHARING SYSTEM\n");
        printf("        =========================================\n\n");
        printf("                    Welcome, %s!\n\n", first);
        printf("        -----------------------------------------\n");
        printf("                        MAIN MENU\n");
        printf("        -----------------------------------------\n\n");
        printf("                   1. Create a Ride\n");
        printf("                   2. Find Rides\n");
        printf("                   3. My Rides\n");
        printf("                   4. Logout\n\n");
        printf("        -----------------------------------------\n");

        choice = read_choice(1, 4);

        switch (choice) {
        case 1:
            create_ride(u);
            break;
        case 2:
            find_rides(u);
            break;
        case 3:
            my_rides(u);
            break;
        case 4:
            clear_screen();
            printf("\n");
            printf("        =========================================\n");
            printf("                       LOGGED OUT\n");
            printf("        =========================================\n\n");
            printf("        You have been logged out successfully.\n");
            press_enter("return to Starting Menu");
            return;                                 /* back to Starting Menu */
        }
    }
}
