/*
 * rides.c - Main Menu options
 *   1. Create a Ride     2. Find Rides     3. My Rides
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "ride.h"

static Ride rides[MAX_RIDES];       /* all rides, loaded from rides.txt */
static int  ride_count = 0;

/* ================================================================ */
/*                          FILE HANDLING                           */
/* ================================================================ */

static void load_rides(void)
{
    FILE *fp;
    Ride r;

    ride_count = 0;
    fp = fopen(RIDES_FILE, "r");
    if (fp == NULL)
        return;

    while (ride_count < MAX_RIDES &&
           fscanf(fp, " R%d|%15[^|]|%40[^|]|%40[^|]|%10[^|]|%5[^|]|%9[^|]|%d|%d|%d|%9[^|]|%80[^\n]",
                  &r.id, r.creator, r.from, r.to, r.date, r.time, r.vehicle,
                  &r.total_seats, &r.seats_left, &r.fare, r.status, r.desc) == 12) {
        rides[ride_count] = r;
        ride_count++;
    }
    fclose(fp);
}

static int save_rides(void)
{
    FILE *fp;
    int i;

    fp = fopen(RIDES_FILE, "w");
    if (fp == NULL)
        return 0;

    for (i = 0; i < ride_count; i++)
        fprintf(fp, "R%d|%s|%s|%s|%s|%s|%s|%d|%d|%d|%s|%s\n",
                rides[i].id, rides[i].creator, rides[i].from, rides[i].to,
                rides[i].date, rides[i].time, rides[i].vehicle,
                rides[i].total_seats, rides[i].seats_left, rides[i].fare,
                rides[i].status, rides[i].desc);
    fclose(fp);
    return 1;
}

/* Position of a ride in the array, or -1 if there is no such ride */
static int find_ride(int id)
{
    int i;
    for (i = 0; i < ride_count; i++)
        if (rides[i].id == id)
            return i;
    return -1;
}

/* "R101", "r101" or "101"  ->  101      (0 if not a ride ID) */
static int ride_id_from(char text[])
{
    int i = 0;

    while (text[i] == ' ')                  /* skip spaces       */
        i++;
    if (text[i] == 'R' || text[i] == 'r')   /* skip the R        */
        i++;
    if (!isdigit(text[i]))
        return 0;
    return atoi(&text[i]);                  /* number after it   */
}

/* ================================================================ */
/*                          DATE AND TIME                           */
/* ================================================================ */

/* "28-11-2026" -> 20261128  (so two dates can be compared with < >)
 * Returns 0 if the date is not valid. */
static long date_value(char d[])
{
    int days_in_month[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int i, day, month, year;

    if (strlen(d) != 10 || d[2] != '-' || d[5] != '-')
        return 0;
    for (i = 0; i < 10; i++)
        if (i != 2 && i != 5 && !isdigit(d[i]))
            return 0;

    day   = (d[0] - '0') * 10 + (d[1] - '0');
    month = (d[3] - '0') * 10 + (d[4] - '0');
    year  = atoi(&d[6]);

    if (year < 2000 || month < 1 || month > 12 || day < 1 || day > days_in_month[month - 1])
        return 0;
    return year * 10000L + month * 100 + day;
}

/* "10:30" -> 630 (minutes after midnight).  Returns -1 if not valid. */
static int time_value(char t[])
{
    int hour, minute;

    if (strlen(t) != 5 || t[2] != ':' ||
        !isdigit(t[0]) || !isdigit(t[1]) || !isdigit(t[3]) || !isdigit(t[4]))
        return -1;

    hour   = (t[0] - '0') * 10 + (t[1] - '0');
    minute = (t[3] - '0') * 10 + (t[4] - '0');
    if (hour > 23 || minute > 59)
        return -1;
    return hour * 60 + minute;
}

/* Today's date as 20261126 (uses the computer's clock) */
static long today(void)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    return (t->tm_year + 1900) * 10000L + (t->tm_mon + 1) * 100 + t->tm_mday;
}

/* Minutes after midnight right now */
static int now_minutes(void)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    return t->tm_hour * 60 + t->tm_min;
}

/* Prints "17:30" as "05:30 PM" */
static void print_time_12h(char t[])
{
    int hour   = (t[0] - '0') * 10 + (t[1] - '0');
    int minute = (t[3] - '0') * 10 + (t[4] - '0');
    int h12    = hour % 12;

    if (h12 == 0)
        h12 = 12;
    if (hour < 12)
        printf("%02d:%02d AM", h12, minute);
    else
        printf("%02d:%02d PM", h12, minute);
}

/* ================================================================ */
/*                          RIDE HELPERS                            */
/* ================================================================ */

/* People already in the ride (creator + booked + other taken seats) */
static int people_in(Ride *r)
{
    return r->total_seats - r->seats_left;
}

static char *status_text(Ride *r)
{
    if (strcmp(r->status, "CANCELLED") == 0)
        return "Cancelled";
    if (date_value(r->date) < today())
        return "Completed";
    if (r->seats_left == 0)
        return "Confirmed (Full)";
    return "Confirmed";
}

/* Why this student can't join the ride, or NULL if they can */
static char *cannot_join(Ride *r, User *u)
{
    if (strcmp(r->status, "CANCELLED") == 0)  return "This ride has been cancelled.";
    if (date_value(r->date) < today())        return "This ride has already happened.";
    if (strcmp(r->creator, u->reg_id) == 0)   return "This is your own ride.";
    if (has_booking(r->id, u->reg_id))        return "You have already booked this ride.";
    if (r->seats_left <= 0)                   return "This ride is full.";
    return NULL;
}

/* Ride card used in Find Rides and Book a Ride */
static void show_ride(Ride *r)
{
    printf("        Ride ID:            R%d\n", r->id);
    printf("        From:               %s\n", r->from);
    printf("        Destination:        %s\n", r->to);
    printf("        Date:               %s\n", r->date);
    printf("        Departure:          ");
    print_time_12h(r->time);
    printf("\n");
    printf("        Vehicle:            %s\n", r->vehicle);
    printf("        Total Fare:         Rs. %d\n", r->fare);
    printf("        Available Seats:    %d\n", r->seats_left);
    printf("        Fare Per Person:    Rs. %.0f (if you join)\n",
           (float)r->fare / (people_in(r) + 1));
    if (strcmp(r->desc, "None") != 0)
        printf("        Description:        %s\n", r->desc);
    printf("        -----------------------------------------\n");
}

/* ================================================================ */
/*                        1. CREATE A RIDE                          */
/* ================================================================ */

void create_ride(User *u)
{
    Ride r;
    int i, people;

    clear_screen();
    printf("\n");
    printf("              ------- CREATE A RIDE -------\n\n");
    printf("        Press Enter on an empty field to cancel ride\n");
    printf("        creation and return to Main Menu.\n\n");

    if (!ask_field("Enter Starting Location: ", r.from, PLACE_LEN))
        return;

    while (1) {
        if (!ask_field("Enter Destination: ", r.to, PLACE_LEN))
            return;
        if (!same_text(r.from, r.to))
            break;
        printf("          >> Destination must be different from starting location.\n");
    }

    while (1) {
        if (!ask_field("Enter Travel Date (DD-MM-YYYY): ", r.date, 11))
            return;
        if (date_value(r.date) == 0)
            printf("          >> Invalid date. Example: 28-11-2026\n");
        else if (date_value(r.date) < today())
            printf("          >> This date has already passed.\n");
        else
            break;
    }

    while (1) {
        if (!ask_field("Enter Departure Time in 24hr format (HH:MM): ", r.time, 6))
            return;
        if (time_value(r.time) < 0)
            printf("          >> Invalid time. Example: 09:30 or 17:45\n");
        else if (date_value(r.date) == today() && time_value(r.time) <= now_minutes())
            printf("          >> This time has already passed today.\n");
        else
            break;
    }

    while (1) {
        if (!ask_field("Enter Vehicle Type (Car/Bike/Auto/Other): ", r.vehicle, 10))
            return;
        if (same_text(r.vehicle, "Car"))   { strcpy(r.vehicle, "Car");   break; }
        if (same_text(r.vehicle, "Bike"))  { strcpy(r.vehicle, "Bike");  break; }
        if (same_text(r.vehicle, "Auto"))  { strcpy(r.vehicle, "Auto");  break; }
        if (same_text(r.vehicle, "Other")) { strcpy(r.vehicle, "Other"); break; }
        printf("          >> Choose Car, Bike, Auto or Other.\n");
    }

    r.total_seats = ask_number("Enter Total Seats (including yourself): ", 2, 8);
    if (r.total_seats == -1)
        return;

    r.seats_left = ask_number("Enter Available Seats (excluding yourself and any other taken seats): ",
                              1, r.total_seats - 1);
    if (r.seats_left == -1)
        return;

    r.fare = ask_number("Enter Total Estimated Fare (Rs.): ", 1, 100000);
    if (r.fare == -1)
        return;

    /* Description is optional, so Enter here means "None" (not cancel) */
    printf("        Enter a short description (Enter to skip): ");
    get_line(r.desc, DESC_LEN);
    if (strlen(r.desc) == 0)
        strcpy(r.desc, "None");

    /* ---------------- Summary ---------------- */
    people = people_in(&r);

    clear_screen();
    printf("\n");
    printf("              ------- RIDE SUMMARY -------\n\n");
    printf("        Ride Creator:       %s\n", u->name);
    printf("        Student ID:         %s\n", u->reg_id);
    printf("        From:               %s\n", r.from);
    printf("        To:                 %s\n", r.to);
    printf("        Date:               %s\n", r.date);
    printf("        Departure:          ");
    print_time_12h(r.time);
    printf("\n");
    printf("        Vehicle:            %s\n", r.vehicle);
    printf("        Total Seats:        %d\n", r.total_seats);
    printf("        Available Seats:    %d\n", r.seats_left);
    printf("        Total Fare:         Rs. %d\n", r.fare);
    printf("        Current Passengers: %d (including you)\n", people);
    printf("        Current Fare:       Rs. %.0f per person\n", (float)r.fare / people);
    printf("        Fare When Full:     Rs. %.0f per person\n", (float)r.fare / r.total_seats);
    printf("        Description:        %s\n\n", r.desc);
    printf("        -----------------------------------------\n");

    if (!yes_no("Confirm Ride Creation? (Y/N): ")) {
        printf("        Ride creation cancelled.\n");
        press_enter("return to Main Menu");
        return;
    }

    /* ---------------- Save ---------------- */
    load_rides();
    if (ride_count >= MAX_RIDES) {
        printf("          >> Too many rides saved. Could not create ride.\n");
        press_enter("return to Main Menu");
        return;
    }

    r.id = 101;                             /* first ride is R101 */
    for (i = 0; i < ride_count; i++)
        if (rides[i].id >= r.id)
            r.id = rides[i].id + 1;
    strcpy(r.creator, u->reg_id);
    strcpy(r.status, "ACTIVE");

    rides[ride_count] = r;
    ride_count++;
    if (!save_rides()) {
        printf("          >> Could not save the ride (file error).\n");
        press_enter("return to Main Menu");
        return;
    }

    clear_screen();
    printf("\n");
    printf("        =========================================\n");
    printf("               RIDE CREATED SUCCESSFULLY!\n");
    printf("        =========================================\n\n");
    printf("                      Ride ID: R%d\n\n", r.id);
    printf("        Your ride has been published!\n\n");
    printf("        Share this Ride ID with other students\n");
    printf("        so they can book your ride.\n");
    press_enter("return to Main Menu");
}

/* ================================================================ */
/*                          2. FIND RIDES                           */
/* ================================================================ */

/* B <Ride ID>.  Any problem is written into message. */
static void book_ride(User *u, int id, char message[])
{
    Ride *r;
    User creator;
    int i;

    i = find_ride(id);
    if (i == -1) {
        strcpy(message, "There is no ride with that Ride ID.");
        return;
    }
    r = &rides[i];

    if (cannot_join(r, u) != NULL) {
        strcpy(message, cannot_join(r, u));
        return;
    }

    clear_screen();
    printf("\n");
    printf("               ------- BOOK A RIDE -------\n\n");
    show_ride(r);
    if (!yes_no("Confirm booking? (Y/N): ")) {
        strcpy(message, "Booking cancelled.");
        return;
    }

    r->seats_left--;
    if (!add_booking(r->id, u->reg_id) || !save_rides()) {
        strcpy(message, "Could not save the booking (file error).");
        return;
    }

    clear_screen();
    printf("\n");
    printf("        =========================================\n");
    printf("                   BOOKING CONFIRMED!\n");
    printf("        =========================================\n\n");
    printf("        Ride ID:            R%d\n", r->id);
    printf("        Route:              %s to %s\n", r->from, r->to);
    printf("        Date:               %s\n", r->date);
    printf("        Departure:          ");
    print_time_12h(r->time);
    printf("\n");
    if (find_user(r->creator, &creator)) {
        printf("        Ride Creator:       %s\n", creator.name);
        printf("        Contact:            %s\n", creator.phone);
    }
    printf("        Your Share:         Rs. %.0f\n\n", (float)r->fare / people_in(r));
    printf("        Contact the ride creator to plan the pickup.\n");
    press_enter("return to Find Rides");
}

void find_rides(User *u)
{
    char command[60], message[MSG_LEN] = "";
    char search[PLACE_LEN] = "";    /* destination to search for, "" = all */
    int  search_id = 0;             /* ride ID to show,            0 = all */
    int  i, shown, id;
    Ride *r;

    while (1) {
        load_rides();
        clear_screen();
        printf("\n");
        printf("               ------- FIND RIDES -------\n\n");

        if (search_id != 0)
            printf("        Showing: Ride R%d\n", search_id);
        else if (strlen(search) > 0)
            printf("        Showing: rides to \"%s\"\n", search);
        else
            printf("        Showing: all rides you can join\n");
        printf("        -----------------------------------------\n");

        shown = 0;
        for (i = 0; i < ride_count; i++) {
            r = &rides[i];

            if (search_id != 0) {
                /* I <id>: show that ride, and say why if it can't be joined */
                if (r->id != search_id)
                    continue;
                show_ride(r);
                if (cannot_join(r, u) != NULL)
                    printf("          >> %s\n", cannot_join(r, u));
            } else {
                /* normal list: only rides this student can join */
                if (cannot_join(r, u) != NULL)
                    continue;
                if (strlen(search) > 0 && !has_text(r->to, search))
                    continue;
                show_ride(r);
            }
            shown++;
        }
        if (shown == 0)
            printf("        No rides found.\n");

        printf("\n");
        printf("        Commands:\n");
        printf("          B <Ride ID>  - Book a ride\n");
        printf("          I <Ride ID>  - Search by ride ID\n");
        printf("          S <Place>    - Search by destination\n");
        printf("          S            - Show all rides again\n");
        printf("          Enter        - Return to Main Menu\n");
        if (strlen(message) > 0) {
            printf("\n          >> %s\n", message);
            strcpy(message, "");
        }
        printf("\n        Enter command: ");
        get_line(command, 60);

        if (strlen(command) == 0)
            return;                                 /* back to Main Menu */

        switch (toupper(command[0])) {
        case 'B':
            id = ride_id_from(&command[1]);
            if (id == 0)
                strcpy(message, "Type B and a Ride ID, e.g. B R101");
            else
                book_ride(u, id, message);
            break;

        case 'I':
            id = ride_id_from(&command[1]);
            if (id == 0)
                strcpy(message, "Type I and a Ride ID, e.g. I R101");
            else {
                search_id = id;
                strcpy(search, "");
            }
            break;

        case 'S':
            search_id = 0;
            i = 1;
            while (command[i] == ' ')               /* skip spaces after S */
                i++;
            strcpy(search, &command[i]);            /* empty = show all    */
            break;

        default:
            strcpy(message, "Unknown command. Use B, I or S.");
        }
    }
}

/* ================================================================ */
/*                           3. MY RIDES                            */
/* ================================================================ */

static void show_my_ride(Ride *r, User *u)
{
    User creator;
    int i_created = (strcmp(r->creator, u->reg_id) == 0);

    printf("        Ride ID:            R%d\n", r->id);
    if (i_created)
        printf("        Your Role:          Ride Creator\n");
    else
        printf("        Your Role:          Passenger\n");
    printf("        From:               %s\n", r->from);
    printf("        Destination:        %s\n", r->to);
    printf("        Date:               %s\n", r->date);
    printf("        Departure:          ");
    print_time_12h(r->time);
    printf("\n");
    printf("        Total Fare:         Rs. %d\n", r->fare);
    printf("        Passengers:         %d/%d\n", people_in(r), r->total_seats);
    printf("        Your Share:         Rs. %.0f\n", (float)r->fare / people_in(r));
    printf("        Status:             %s\n", status_text(r));

    if (i_created)
        show_passengers(r->id);
    else if (find_user(r->creator, &creator))
        printf("        Ride Creator:       %s (%s)\n", creator.name, creator.phone);
    printf("        -----------------------------------------\n");
}

/* C <Ride ID>.  The result is written into message. */
static void cancel_ride(User *u, int id, char message[])
{
    Ride *r;
    int i, i_created;

    i = find_ride(id);
    if (i == -1) {
        strcpy(message, "There is no ride with that Ride ID.");
        return;
    }
    r = &rides[i];
    i_created = (strcmp(r->creator, u->reg_id) == 0);

    if (!i_created && !has_booking(r->id, u->reg_id)) {
        strcpy(message, "That ride is not one of your rides.");
        return;
    }
    if (strcmp(r->status, "CANCELLED") == 0) {
        strcpy(message, "That ride is already cancelled.");
        return;
    }
    if (date_value(r->date) < today()) {
        strcpy(message, "Completed rides cannot be cancelled.");
        return;
    }

    printf("\n        Are you sure you want to cancel Ride R%d? (Y/N): ", id);
    if (!yes_no(""))
        return;

    if (i_created) {
        /* Creator cancels the whole ride; passengers will see "Cancelled" */
        strcpy(r->status, "CANCELLED");
        save_rides();
        strcpy(message, "Your ride has been cancelled.");
    } else {
        /* Passenger cancels only their booking; the seat opens up again */
        remove_booking(r->id, u->reg_id);
        r->seats_left++;
        save_rides();
        strcpy(message, "Your booking has been cancelled.");
    }
}

void my_rides(User *u)
{
    char command[60], message[MSG_LEN] = "";
    int i, shown, id;

    while (1) {
        load_rides();
        clear_screen();
        printf("\n");
        printf("                ------- MY RIDES -------\n\n");

        shown = 0;
        for (i = 0; i < ride_count; i++) {
            if (strcmp(rides[i].creator, u->reg_id) == 0 || has_booking(rides[i].id, u->reg_id)) {
                show_my_ride(&rides[i], u);
                shown++;
            }
        }
        if (shown == 0) {
            printf("        You have not created or booked any rides yet.\n");
            printf("        -----------------------------------------\n");
        }

        printf("\n");
        printf("        Commands:\n");
        printf("          C <Ride ID>  - Cancel a ride/booking\n");
        printf("          Enter        - Return to Main Menu\n");
        if (strlen(message) > 0) {
            printf("\n          >> %s\n", message);
            strcpy(message, "");
        }
        printf("\n        Enter command: ");
        get_line(command, 60);

        if (strlen(command) == 0)
            return;                                 /* back to Main Menu */

        switch (toupper(command[0])) {
        case 'C':
            id = ride_id_from(&command[1]);
            if (id == 0)
                strcpy(message, "Type C and a Ride ID, e.g. C R101");
            else
                cancel_ride(u, id, message);
            break;

        default:
            strcpy(message, "Unknown command. Use C <Ride ID>.");
        }
    }
}
