#include "calendar.h"
static bool valid_year(int year) { return year >= 1 && year <= 9999; }
bool calendar_leap_year(int year) {
  return valid_year(year) && year % 4 == 0 &&
         (year % 100 != 0 || year % 400 == 0);
}
int calendar_month_days(int year, int month) {
  static const unsigned char days[] = {31, 28, 31, 30, 31, 30,
                                       31, 31, 30, 31, 30, 31};
  if (!valid_year(year) || month < 1 || month > 12)
    return 0;
  return days[month - 1] + (month == 2 && calendar_leap_year(year));
}
int calendar_weekday(int year, int month, int day) {
  int count = calendar_month_days(year, month);
  if (day < 1 || day > count)
    return -1;
  /* Days preceding this date; 0001-01-01 was Monday. */
  int prior = year - 1;
  int days = 365 * prior + prior / 4 - prior / 100 + prior / 400 + day;
  for (int m = 1; m < month; m++)
    days += calendar_month_days(year, m);
  return days % 7;
}
bool calendar_shift_month(int *year, int *month, int direction) {
  if (!year || !month || year == month || !calendar_month_days(*year, *month) ||
      (direction != -1 && direction != 1))
    return false;
  int y = *year, m = *month + direction;
  if (m == 0) {
    m = 12;
    y--;
  } else if (m == 13) {
    m = 1;
    y++;
  }
  if (!valid_year(y))
    return false;
  *year = y;
  *month = m;
  return true;
}
