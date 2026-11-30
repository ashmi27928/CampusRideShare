/*
 * bookings.c - Which student booked which ride (bookings.txt)
 * One line = one booked seat:   R101|SRM2401
 */
#include <stdio.h>
#include <string.h>
#include "ride.h"

#define MAX_BOOKINGS 2000

/* 1 if this student has booked this ride, else 0 */
int has_booking(int ride_id, char reg_id[])
{
    FILE *fp;
    Booking b;
    int found = 0;

    fp = fopen(BOOKINGS_FILE, "r");
    if (fp == NULL)
        return 0;

    while (fscanf(fp, " R%d|%15[^\n]", &b.ride_id, b.reg_id) == 2)
        if (b.ride_id == ride_id && strcmp(b.reg_id, reg_id) == 0)
            found = 1;

    fclose(fp);
    return found;
}

/* Add one line to bookings.txt */
int add_booking(int ride_id, char reg_id[])
{
    FILE *fp = fopen(BOOKINGS_FILE, "a");
    if (fp == NULL)
        return 0;
    fprintf(fp, "R%d|%s\n", ride_id, reg_id);
    fclose(fp);
    return 1;
}

/* Read all bookings into an array, then write them back
 * without the one we want to remove. */
int remove_booking(int ride_id, char reg_id[])
{
    static Booking list[MAX_BOOKINGS];
    FILE *fp;
    int count = 0, i;

    fp = fopen(BOOKINGS_FILE, "r");
    if (fp == NULL)
        return 0;
    while (count < MAX_BOOKINGS &&
           fscanf(fp, " R%d|%15[^\n]", &list[count].ride_id, list[count].reg_id) == 2)
        count++;
    fclose(fp);

    fp = fopen(BOOKINGS_FILE, "w");
    if (fp == NULL)
        return 0;
    for (i = 0; i < count; i++) {
        if (list[i].ride_id == ride_id && strcmp(list[i].reg_id, reg_id) == 0)
            continue;                       /* skip it = delete it */
        fprintf(fp, "R%d|%s\n", list[i].ride_id, list[i].reg_id);
    }
    fclose(fp);
    return 1;
}

/* Shows the ride creator who booked their ride, with phone numbers */
void show_passengers(int ride_id)
{
    FILE *fp;
    Booking b;
    User p;
    int count = 0;

    fp = fopen(BOOKINGS_FILE, "r");
    if (fp != NULL) {
        while (fscanf(fp, " R%d|%15[^\n]", &b.ride_id, b.reg_id) == 2) {
            if (b.ride_id != ride_id)
                continue;
            if (count == 0)
                printf("        Booked By:          ");
            else
                printf("                            ");
            if (find_user(b.reg_id, &p))
                printf("%s (%s)\n", p.name, p.phone);
            else
                printf("%s\n", b.reg_id);
            count++;
        }
        fclose(fp);
    }
    if (count == 0)
        printf("        Booked By:          No bookings yet\n");
}
