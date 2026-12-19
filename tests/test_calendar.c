#include "calendar.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
int main(void) {
  assert(!calendar_leap_year(1900));
  assert(calendar_leap_year(2000));
  assert(!calendar_leap_year(2100));
  assert(calendar_month_days(1900, 2) == 28 &&
         calendar_month_days(2000, 2) == 29 &&
         calendar_month_days(2100, 2) == 28);
  assert(calendar_month_days(2026, 4) == 30 &&
         calendar_month_days(2026, 12) == 31);
  assert(calendar_weekday(1, 1, 1) == 1 && calendar_weekday(1970, 1, 1) == 4);
  assert(calendar_weekday(2000, 1, 1) == 6 &&
         calendar_weekday(2026, 12, 16) == 3);
  assert(calendar_weekday(1900, 2, 29) == -1 &&
         calendar_weekday(2000, 2, 29) == 2);
  assert(calendar_weekday(INT_MIN, 1, 1) == -1 &&
         calendar_weekday(INT_MAX, 1, 1) == -1);
  assert(calendar_month_days(0, 1) == 0 && calendar_month_days(10000, 1) == 0);
  assert(calendar_month_days(2026, 0) == 0 &&
         calendar_month_days(2026, 13) == 0);
  assert(calendar_weekday(2026, 1, 0) == -1 &&
         calendar_weekday(2026, 4, 31) == -1);
  int y = 2026, m = 12;
  assert(calendar_shift_month(&y, &m, 1) && y == 2027 && m == 1);
  assert(calendar_shift_month(&y, &m, -1) && y == 2026 && m == 12);
  y = 1;
  m = 1;
  assert(!calendar_shift_month(&y, &m, -1) && y == 1 && m == 1);
  y = 9999;
  m = 12;
  assert(!calendar_shift_month(&y, &m, 1) && y == 9999 && m == 12);
  assert(!calendar_shift_month(NULL, &m, 1));
  assert(!calendar_shift_month(&y, &m, INT_MAX));
  /* Every date advances the weekday exactly once, including century edges. */
  int previous = calendar_weekday(1600, 1, 1);
  for (y = 1600; y <= 2400; y++)
    for (m = 1; m <= 12; m++)
      for (int d = 1; d <= calendar_month_days(y, m); d++) {
        int next = calendar_weekday(y, m, d);
        if (y != 1600 || m != 1 || d != 1)
          assert(next == (previous + 1) % 7);
        previous = next;
      }
  puts("Gregorian dates, weekday continuity, leap centuries, month rollover "
       "and range validation passed.");
}
