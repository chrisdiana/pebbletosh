#pragma once
#include <stdbool.h>
/* Gregorian civil calendar, years 1..9999 and months 1..12. */
bool calendar_leap_year(int year);
/* Invalid input returns zero days or -1 weekday. Sunday is weekday zero. */
int calendar_month_days(int year, int month);
int calendar_weekday(int year, int month, int day);
/* On invalid input or range overflow, leave both values unchanged. */
bool calendar_shift_month(int *year, int *month, int direction);
