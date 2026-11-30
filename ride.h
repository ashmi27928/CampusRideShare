/*
 * ride.h - Header file for the Campus Ride-Sharing System
 *
 * Holds the #define constants, the structures and the prototypes
 * of every function in the library (users.c, rides.c, bookings.c).
 */
#ifndef RIDE_H
#define RIDE_H

/* ---------------- Data files ---------------- */
#define USERS_FILE     "users.txt"
#define RIDES_FILE     "rides.txt"
#define BOOKINGS_FILE  "bookings.txt"

/* ---------------- Sizes ---------------- */
#define NAME_LEN    51      /* full name   (max 50 characters)   */
#define ID_LEN      16      /* reg. ID     (max 15 characters)   */
#define EMAIL_LEN   64
#define PHONE_LEN   11      /* 10 digits + '\0'                  */
#define PASS_LEN    33
#define PLACE_LEN   41      /* location    (max 40 characters)   */
#define DESC_LEN    81      /* description (max 80 characters)   */
#define MSG_LEN     100
#define MAX_RIDES   500

/* One student.
 * users.txt line:  reg_id|name|email|phone|password */
typedef struct {
    char reg_id[ID_LEN];
    char name[NAME_LEN];
    char email[EMAIL_LEN];
    char phone[PHONE_LEN];
    char password[PASS_LEN];
} User;

/* One ride.
 * rides.txt line:  R101|SRM2402|SRM AP Campus|Vijayawada|28-11-2026|10:00|Car|4|2|400|ACTIVE|None
 *   total_seats includes the ride creator
 *   seats_left  = seats other students can still book
 *   status      = ACTIVE or CANCELLED                                   */
typedef struct {
    int  id;
    char creator[ID_LEN];
    char from[PLACE_LEN];
    char to[PLACE_LEN];
    char date[11];          /* DD-MM-YYYY */
    char time[6];           /* HH:MM      */
    char vehicle[10];
    int  total_seats;
    int  seats_left;
    int  fare;
    char status[10];
    char desc[DESC_LEN];
} Ride;

/* One booked seat.
 * bookings.txt line:  R101|SRM2401 */
typedef struct {
    int  ride_id;
    char reg_id[ID_LEN];
} Booking;

/* ---------- users.c : keyboard input (used by every file) ---------- */
void clear_screen(void);
void get_line(char text[], int size);
int  read_choice(int min, int max);
int  ask_field(char prompt[], char text[], int size);
int  ask_number(char prompt[], int min, int max);
int  yes_no(char prompt[]);
void press_enter(char what[]);

/* ---------- users.c : string functions ---------- */
void make_upper(char text[]);
int  same_text(char a[], char b[]);
int  has_text(char text[], char part[]);
void first_name(char name[], char first[]);

/* ---------- users.c : accounts ---------- */
void create_files(void);
int  find_user(char reg_id[], User *u);
int  register_user(void);
int  login_user(User *u);

/* ---------- rides.c : Main Menu options ---------- */
void create_ride(User *u);
void find_rides(User *u);
void my_rides(User *u);

/* ---------- bookings.c ---------- */
int  has_booking(int ride_id, char reg_id[]);
int  add_booking(int ride_id, char reg_id[]);
int  remove_booking(int ride_id, char reg_id[]);
void show_passengers(int ride_id);

#endif
