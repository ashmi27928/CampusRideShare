/*
 * users.c - Keyboard input, string functions, Register (02) and Login (01)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ride.h"

/* ================================================================ */
/*                 KEYBOARD INPUT (used by every file)              */
/* ================================================================ */

void clear_screen(void)
{
#ifdef _WIN32
    system("cls");          /* Windows */
#else
    system("clear");        /* Linux   */
#endif
}

/* Reads one line from the keyboard into text (like fgets, but cleaner). */
void get_line(char text[], int size)
{
    int i, c;

    if (fgets(text, size, stdin) == NULL)       /* Ctrl+D / Ctrl+Z: quit */
        exit(0);

    if (strchr(text, '\n') == NULL)             /* line too long:        */
        while ((c = getchar()) != '\n' && c != EOF)
            ;                                   /* throw away the rest   */

    text[strcspn(text, "\n")] = '\0';           /* remove the newline    */

    /* '|' separates the fields in our .txt files, so it is not allowed */
    for (i = 0; text[i] != '\0'; i++)
        if (text[i] == '|')
            text[i] = '/';

    /* remove spaces at the end */
    i = strlen(text);
    while (i > 0 && text[i - 1] == ' ') {
        text[i - 1] = '\0';
        i--;
    }
}

/* 1 if text is a whole number like "42", else 0 */
static int is_number(char text[])
{
    int i;
    if (strlen(text) == 0 || strlen(text) > 6)
        return 0;
    for (i = 0; text[i] != '\0'; i++)
        if (!isdigit(text[i]))
            return 0;
    return 1;
}

/* Menu choice between min and max */
int read_choice(int min, int max)
{
    char text[20];

    while (1) {
        printf("        Enter your choice: ");
        get_line(text, 20);
        if (is_number(text) && atoi(text) >= min && atoi(text) <= max)
            return atoi(text);
        printf("          >> Invalid choice. Enter a number from %d to %d.\n", min, max);
    }
}

/* Form field. Empty answer -> "Confirm cancellation? (Y/N)".
 * Returns 1 if something was typed, 0 if the user cancelled. */
int ask_field(char prompt[], char text[], int size)
{
    while (1) {
        printf("        %s", prompt);
        get_line(text, size);
        if (strlen(text) > 0)
            return 1;
        if (yes_no("Confirm cancellation? (Y/N): "))
            return 0;
    }
}

/* Form field for a number between min and max. Returns -1 if cancelled. */
int ask_number(char prompt[], int min, int max)
{
    char text[20];

    while (1) {
        if (!ask_field(prompt, text, 20))
            return -1;
        if (is_number(text) && atoi(text) >= min && atoi(text) <= max)
            return atoi(text);
        printf("          >> Enter a number from %d to %d.\n", min, max);
    }
}

/* Returns 1 for Y, 0 for N.
 * If prompt is "" the question was already printed by the caller. */
int yes_no(char prompt[])
{
    char text[10];

    while (1) {
        if (strlen(prompt) > 0)
            printf("        %s", prompt);
        get_line(text, 10);
        if (strlen(text) == 1) {
            switch (toupper(text[0])) {
            case 'Y': return 1;
            case 'N': return 0;
            }
        }
        printf("          >> Please type Y or N.\n");
        if (strlen(prompt) == 0)
            printf("        Your answer (Y/N): ");
    }
}

void press_enter(char what[])
{
    char text[10];
    printf("\n        Press Enter to %s...", what);
    get_line(text, 10);
}

/* ================================================================ */
/*                        STRING FUNCTIONS                          */
/* ================================================================ */

/* "srm2401" -> "SRM2401" */
void make_upper(char text[])
{
    int i;
    for (i = 0; text[i] != '\0'; i++)
        text[i] = toupper(text[i]);
}

/* Like strcmp, but ignores capital letters: "guntur" == "Guntur" */
int same_text(char a[], char b[])
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (toupper(a[i]) != toupper(b[i]))
            return 0;
        i++;
    }
    return a[i] == b[i];        /* 1 only if both ended together */
}

/* Is part inside text, ignoring capital letters? ("Vijayawada", "vij") -> 1 */
int has_text(char text[], char part[])
{
    char a[100], b[100];
    strcpy(a, text);
    strcpy(b, part);
    make_upper(a);
    make_upper(b);
    return strstr(a, b) != NULL;
}

/* "Mahati Rao" -> "Mahati" */
void first_name(char name[], char first[])
{
    int i;
    strcpy(first, name);
    for (i = 0; first[i] != '\0'; i++)
        if (first[i] == ' ') {
            first[i] = '\0';
            break;
        }
}

/* ================================================================ */
/*                            ACCOUNTS                              */
/* ================================================================ */

/* Create the data files if they don't exist yet */
void create_files(void)
{
    FILE *fp;

    fp = fopen(USERS_FILE, "a");
    if (fp != NULL) fclose(fp);
    fp = fopen(RIDES_FILE, "a");
    if (fp != NULL) fclose(fp);
    fp = fopen(BOOKINGS_FILE, "a");
    if (fp != NULL) fclose(fp);
}

/* Look for a student by Registration ID.
 * Returns 1 and fills *u if found (u may be NULL), else 0. */
int find_user(char reg_id[], User *u)
{
    FILE *fp;
    User temp;

    fp = fopen(USERS_FILE, "r");
    if (fp == NULL)
        return 0;

    while (fscanf(fp, " %15[^|]|%50[^|]|%63[^|]|%10[^|]|%32[^\n]",
                  temp.reg_id, temp.name, temp.email, temp.phone, temp.password) == 5) {
        if (strcmp(temp.reg_id, reg_id) == 0) {
            if (u != NULL)
                *u = temp;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

/* ======================= 02. REGISTER ======================= */
/* Returns 1 if the account was created, 0 if cancelled. */
int register_user(void)
{
    User u;
    FILE *fp;
    char phone[20], confirm[PASS_LEN], first[NAME_LEN];
    int i, ok;

    clear_screen();
    printf("\n");
    printf("        =========================================\n");
    printf("                      REGISTRATION\n");
    printf("        =========================================\n\n");
    printf("        Press Enter on an empty field to cancel\n");
    printf("        registration and return to Starting Menu.\n\n");

    /* Each field is checked right away; only a wrong field is asked again. */
    if (!ask_field("Enter Full Name: ", u.name, NAME_LEN))
        return 0;

    while (1) {
        if (!ask_field("University Registration ID: ", u.reg_id, ID_LEN))
            return 0;
        make_upper(u.reg_id);
        if (strchr(u.reg_id, ' ') != NULL)
            printf("          >> Registration ID cannot have spaces.\n");
        else if (find_user(u.reg_id, NULL))
            printf("          >> This Registration ID is already registered.\n");
        else
            break;
    }

    while (1) {
        if (!ask_field("University Email ID: ", u.email, EMAIL_LEN))
            return 0;
        if (strchr(u.email, '@') != NULL && strchr(u.email, '.') != NULL)
            break;
        printf("          >> Invalid email. Example: name@srmap.edu.in\n");
    }

    while (1) {
        if (!ask_field("Mobile Contact Number: ", phone, 20))
            return 0;
        ok = (strlen(phone) == 10);
        for (i = 0; phone[i] != '\0'; i++)
            if (!isdigit(phone[i]))
                ok = 0;
        if (ok) {
            strcpy(u.phone, phone);
            break;
        }
        printf("          >> Mobile number must be exactly 10 digits.\n");
    }

    while (1) {
        if (!ask_field("Create Password: ", u.password, PASS_LEN))
            return 0;
        if (strlen(u.password) < 6) {
            printf("          >> Password must be at least 6 characters.\n");
            continue;
        }
        if (!ask_field("Confirm Password: ", confirm, PASS_LEN))
            return 0;
        if (strcmp(u.password, confirm) == 0)
            break;
        printf("          >> Passwords do not match. Create it again.\n");
    }

    /* ---------- Save the new student ---------- */
    fp = fopen(USERS_FILE, "a");
    if (fp == NULL) {
        clear_screen();
        printf("\n");
        printf("        =========================================\n");
        printf("                   REGISTRATION FAILED\n");
        printf("        =========================================\n\n");
        printf("        Could not save your account (file error).\n");
        printf("        Please try again.\n");
        press_enter("return to Starting Menu");
        return 0;
    }
    fprintf(fp, "%s|%s|%s|%s|%s\n", u.reg_id, u.name, u.email, u.phone, u.password);
    fclose(fp);

    first_name(u.name, first);
    clear_screen();
    printf("\n");
    printf("        =========================================\n");
    printf("                REGISTRATION SUCCESSFUL!\n");
    printf("        =========================================\n\n");
    printf("        Welcome, %s!\n\n", first);
    printf("        Your account has been created.\n");
    printf("        Log in with your Registration ID.\n");
    press_enter("go to Login");
    return 1;
}

/* ========================= 01. LOGIN ========================= */
/* Returns 1 if logged in (student stored in *u), 0 to go back. */
int login_user(User *u)
{
    char reg_id[ID_LEN], password[PASS_LEN];
    int attempt;

    for (attempt = 1; attempt <= 3; attempt++) {
        clear_screen();
        printf("\n");
        printf("        =========================================\n");
        printf("                          LOGIN\n");
        printf("        =========================================\n\n");
        printf("        Press Enter on an empty field to return\n");
        printf("        to Starting Menu.\n\n");

        printf("        University Registration ID: ");
        get_line(reg_id, ID_LEN);
        if (strlen(reg_id) == 0)
            return 0;
        make_upper(reg_id);

        printf("        Password: ");
        get_line(password, PASS_LEN);
        if (strlen(password) == 0)
            return 0;

        if (find_user(reg_id, u) && strcmp(u->password, password) == 0)
            return 1;

        /* Same message for a wrong ID or a wrong password (safer). */
        clear_screen();
        printf("\n");
        printf("        =========================================\n");
        printf("                      LOGIN FAILED\n");
        printf("        =========================================\n\n");
        printf("        Incorrect Registration ID or password.\n\n");
        if (attempt < 3) {
            printf("        Attempts left: %d\n", 3 - attempt);
            printf("        New user? Go back and choose Register.\n");
            press_enter("try again");
        } else {
            printf("        Too many failed attempts.\n");
            press_enter("return to Starting Menu");
        }
    }
    return 0;
}
