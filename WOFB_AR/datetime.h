#ifndef DATETIME_H
#define DATETIME_H

#include "globals.h"

// Unix seconds <-> date and time, only for the web page.
// The log keeps UTC; the page shows local time (TIME_OFFSET_MIN and TIME_EU_DST in globals.h).

// days since 1970-01-01 for a date
unsigned long daysFromCivil(unsigned int y, byte m, byte d)
{
  if (m <= 2) y--;
  unsigned long era = y / 400;
  unsigned long yoe = y - era * 400;
  unsigned long doy = (153UL * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  unsigned long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097UL + doe - 719468UL;
}

// Unix seconds -> tYear, tMonth, tDay, tHour, tMinute, tSecond
void timeSplit(unsigned long t)
{
  tSecond = t % 60; t /= 60;
  tMinute = t % 60; t /= 60;
  tHour = t % 24;
  unsigned long z = t / 24 + 719468UL;
  unsigned long era = z / 146097UL;
  unsigned long doe = z - era * 146097UL;
  unsigned long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  unsigned long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned long mp = (5 * doy + 2) / 153;
  tDay = doy - (153 * mp + 2) / 5 + 1;
  tMonth = (mp < 10) ? mp + 3 : mp - 9;
  tYear = yoe + era * 400 + (tMonth <= 2);
}

// 01:00 UTC on the last Sunday of a month with 31 days (March, October)
unsigned long lastSunday(unsigned int y, byte m)
{
  unsigned long d = daysFromCivil(y, m, 31);
  d -= (d + 4) % 7;                  // 1970-01-01 was a Thursday
  return d * 86400UL + 3600UL;
}

// UTC -> local time
unsigned long timeLocal(unsigned long utc)
{
  unsigned long t = utc + (long)TIME_OFFSET_MIN * 60L;
#if TIME_EU_DST
  timeSplit(utc);
  if ((utc >= lastSunday(tYear, 3)) && (utc < lastSunday(tYear, 10))) t += 3600UL;
#endif
  return t;
}

#endif
