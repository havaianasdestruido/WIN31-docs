/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#include "winrev.h"   /* jtf gold 027 */
#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"

static int dayTable[2][13] = 
{
   {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
   {0, 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}
};


/*-------------- >>> Routines Specific to Windows Start Here <<< ------------*/

/*---------------------------------------------------------------------------*/
/* getDateTime() - Set a long int to number of elapsed seconds since  [scf]  */
/*                 January 1, 1904.  (Mimic the MAC funtion)                 */
/*---------------------------------------------------------------------------*/

VOID getDateTime (elapsedSecs)
long *elapsedSecs;
{
   DOSTIME present;

   readDateTime (&present);
   date2secs (&present, elapsedSecs);
}


/*---------------------------------------------------------------------------*/
/* date2secs() - Convert a date found in DOSTIME struct to elapsed seconds   */
/*               since January 1, 1904.  (Mimic the MAC)             [scf]   */
/*---------------------------------------------------------------------------*/

VOID date2secs (date, elapsedSecs)
DOSTIME *date;
long *elapsedSecs;
{
   int  year;
   int  month;
   int  leapYear;

   *elapsedSecs = 0l;
   for (year = 1904; year < date->yy; year++)
   {
      leapYear = year % 4 == 0 && year % 100 != 0 || year % 400 == 0;
      for (month = 1; month <= 12; month++)
         *elapsedSecs += (long) dayTable[leapYear][month] * SECS_IN_A_DAY;
   }
   leapYear = date->yy % 4 == 0 && date->yy % 100 != 0 || date->yy % 400 == 0;
   for (month = 1; month < date->mm; month++)
      *elapsedSecs += (long) dayTable[leapYear][month] * SECS_IN_A_DAY;
   *elapsedSecs += (long) (date->dd-1) *SECS_IN_A_DAY;
   *elapsedSecs += (long) date->hour *60*60;
   *elapsedSecs += (long) date->minute * 60;
   *elapsedSecs += (long) date->second;
}



/*---------------------------------------------------------------------------*/
/* secs2date() - Sets DOSTIME struct (except dayOfWeek) according to the     */
/*               number of elapsed  seconds since January 1, 1904.     [scf] */
/*---------------------------------------------------------------------------*/

VOID secs2date (secs, date)
long secs;
DOSTIME *date;
{
   register  int  year;
             int  month;
             int  day;
             int  hour;
             int  minute;
             int  leapYear;
             int  daysPerYear[2];

           DWORD  usecs;

   daysPerYear[0] = DAYS_IN_A_YEAR;
   daysPerYear[1] = DAYS_IN_A_YEAR + (leapYear = 1);

   usecs = (DWORD) secs;
   year = 1904;
   while (usecs >= (DWORD) daysPerYear[leapYear] * SECS_IN_A_DAY)
   {
      usecs -= (DWORD) daysPerYear[leapYear] * SECS_IN_A_DAY;
      year++;
      leapYear = (year % 4 == 0 && year % 100 != 0 || year % 400 == 0) ? 1 : 0;
   }
   secs = (long) usecs;
   for (month = 1; secs >= (long) dayTable[leapYear][month] *SECS_IN_A_DAY; 
         month++)
      secs -= (long) dayTable[leapYear][month] *SECS_IN_A_DAY;
   for (day = 1; secs >= SECS_IN_A_DAY; day++)
      secs -= SECS_IN_A_DAY;
   for (hour = 0; secs >= 60*60; hour++)
      secs -= 60 * 60;
   for (minute = 0; secs >= 60; minute++)
      secs -= 60;

   date->yy        = year;
   date->mm        = month;
   date->dd        = day;
   date->dayOfWeek = DONTCARE;
   date->hour      = hour;
   date->minute    = minute;
   date->second    = (int) secs;
}


