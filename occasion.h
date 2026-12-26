// Special-day logic for LabPanel. TRACKED FILE: never put personal dates or names in here.
// Private dates live only in the gitignored config file personal_dates.h (copy
// personal_dates.h.example and fill it in):
//   #define PD_BDAY_A_M <month number>   #define PD_BDAY_A_D <day number>
//   #define PD_BDAY_A_NAME "<first name shown on the page>"
//   #define PD_BDAY_B_M <month number>   #define PD_BDAY_B_D <day number>
//   #define PD_BDAY_B_NAME "<first name shown on the page>"
//   #define PD_ANNIV_M <month number>    #define PD_ANNIV_D <day number>
// Any block whose date macro is undefined is simply skipped.
#pragma once
#include <stdint.h>
#include <stddef.h>

#if defined(__has_include)
#  if __has_include("personal_dates.h")
#    include "personal_dates.h"
#  endif
#endif

enum Occasion {
  OCC_NONE = 0, OCC_NEWYEAR, OCC_AUSTRALIA, OCC_LABOUR, OCC_GOODFRIDAY, OCC_EASTER_SAT,
  OCC_EASTER_SUN, OCC_EASTER_MON, OCC_ANZAC, OCC_KINGS, OCC_CUP, OCC_CHRISTMAS, OCC_BOXING,
  OCC_BDAY_A, OCC_BDAY_B, OCC_ANNIV
};

enum OccEffect { FX_NONE = 0, FX_XMAS, FX_EASTER, FX_NEWYEAR, FX_BDAY, FX_ANNIV, FX_HOLIDAY };

struct OccInfo {
  const char *line[3];
  int nlines;
  int effect;   // accent colour + LED effect
  int occ;      // Occasion: picks the greeting icon (each event has its own pixel-art icon)
};

// Anonymous Gregorian computus: returns day-of-month, sets month (3 or 4).
inline void easter_date(int y, int *month, int *day) {
  int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4;
  int f = (b + 8) / 25, g = (b - f + 1) / 3;
  int h = (19 * a + b - d - g + 15) % 30;
  int i = c / 4, k = c % 4;
  int l = (32 + 2 * e + 2 * i - h - k) % 7;
  int m = (a + 11 * h + 22 * l) / 451;
  int mo = (h + l - 7 * m + 114) / 31;
  int da = ((h + l - 7 * m + 114) % 31) + 1;
  *month = mo; *day = da;
}

// Day-of-month of the n-th weekday (0=Sunday) in month m of year y.
inline int nth_weekday(int y, int m, int wday, int n) {
  // Sakamoto: weekday of the 1st of month
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  int yy = y - (m < 3 ? 1 : 0);
  int first = (yy + yy / 4 - yy / 100 + yy / 400 + t[m - 1] + 1) % 7;
  int delta = (wday - first + 7) % 7;
  return 1 + delta + (n - 1) * 7;
}

inline OccInfo occasion_for(int y, int m, int d) {
  OccInfo none = {{"", "", ""}, 0, FX_NONE, OCC_NONE};
  int em = 0, ed = 0;
  easter_date(y, &em, &ed);
  static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  auto is_easter = [&](int off) {  // off days from Easter Sunday, with month rollover
    int mm = em, dd = ed + off;
    while (dd < 1) { mm--; if (mm < 1) { mm = 12; } dd += dim[mm - 1] + ((mm == 2 && (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0))) ? 1 : 0); }
    while (dd > dim[mm - 1] + ((mm == 2 && (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0))) ? 1 : 0)) { dd -= dim[mm - 1]; mm++; if (mm > 12) mm = 1; }
    return (m == mm && d == dd);
  };

#ifdef PD_BDAY_A_M
#  ifndef PD_BDAY_A_NAME
#    define PD_BDAY_A_NAME ""
#  endif
  if (m == PD_BDAY_A_M && d == PD_BDAY_A_D) return {{"HAPPY", "BIRTHDAY", PD_BDAY_A_NAME}, 3, FX_BDAY, OCC_BDAY_A};
#endif
#ifdef PD_BDAY_B_M
#  ifndef PD_BDAY_B_NAME
#    define PD_BDAY_B_NAME ""
#  endif
  if (m == PD_BDAY_B_M && d == PD_BDAY_B_D) return {{"HAPPY", "BIRTHDAY", PD_BDAY_B_NAME}, 3, FX_BDAY, OCC_BDAY_B};
#endif
#ifdef PD_ANNIV_M
  if (m == PD_ANNIV_M && d == PD_ANNIV_D) return {{"HAPPY", "ANNIVERSARY", ""}, 2, FX_ANNIV, OCC_ANNIV};
#endif
  if (m == 12 && d == 25) return {{"MERRY", "CHRISTMAS", ""}, 2, FX_XMAS, OCC_CHRISTMAS};
  if (m == 1 && d == 1) return {{"HAPPY", "NEW YEAR", ""}, 2, FX_NEWYEAR, OCC_NEWYEAR};
  if (is_easter(-2)) return {{"GOOD", "FRIDAY", ""}, 2, FX_EASTER, OCC_GOODFRIDAY};
  if (is_easter(-1)) return {{"EASTER", "SATURDAY", ""}, 2, FX_EASTER, OCC_EASTER_SAT};
  if (is_easter(0)) return {{"HAPPY", "EASTER", ""}, 2, FX_EASTER, OCC_EASTER_SUN};
  if (is_easter(1)) return {{"EASTER", "MONDAY", ""}, 2, FX_EASTER, OCC_EASTER_MON};
  if (m == 1 && d == 26) return {{"HAPPY", "AUSTRALIA", "DAY"}, 3, FX_HOLIDAY, OCC_AUSTRALIA};
  if (m == 4 && d == 25) return {{"ANZAC", "DAY", ""}, 2, FX_HOLIDAY, OCC_ANZAC};
  if (m == 12 && d == 26) return {{"HAPPY", "BOXING DAY", ""}, 2, FX_HOLIDAY, OCC_BOXING};
  // Victoria: Labour Day = 2nd Monday of March; King's Birthday = 2nd Monday of June;
  // Melbourne Cup = 1st Tuesday of November.
  if (m == 3 && d == nth_weekday(y, 3, 1, 2)) return {{"HAPPY", "LABOUR DAY", ""}, 2, FX_HOLIDAY, OCC_LABOUR};
  if (m == 6 && d == nth_weekday(y, 6, 1, 2)) return {{"HAPPY", "KING'S", "BIRTHDAY"}, 3, FX_HOLIDAY, OCC_KINGS};
  if (m == 11 && d == nth_weekday(y, 11, 2, 1)) return {{"HAPPY", "MELBOURNE", "CUP"}, 3, FX_HOLIDAY, OCC_CUP};
  return none;
}
