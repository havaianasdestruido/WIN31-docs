/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#define NOLSTRING    TRUE  /* jtf win3 mod */
#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"


/*---------------------------------------------------------------------------*/
/* testBox() - Display parametered messaged box from any using any type. [mg]*/
/*---------------------------------------------------------------------------*/

int testBox(window, choice, captionID, str,
            arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7,
            arg8, arg9, arga, argb, argc, argd, arge, argf)
HWND  window;
int   choice;
int   captionID;
BYTE  *str;
int   arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7,
      arg8, arg9, arga, argb, argc, argd, arge, argf;
{
   int   result;
   BYTE  caption[TMPNSTR+1];
   BYTE  workstr[STR255];

   if(window == NULL)
        window = GetActiveWindow(); /* jtf 3.14 */
/*      window = GetFocus(); jtf 3.14 */

   LoadString(hInst, captionID, (LPSTR) caption, TMPNSTR);

   sprintf(workstr, str, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7,
                         arg8, arg9, arga, argb, argc, argd, arge, argf);

   if(choice < 0)
   {
      choice = -choice;
      MessageBeep(choice);
   }

   result = MessageBox(window, (LPSTR) workstr, (LPSTR) caption, choice);

/* SetFocus(window);                         mbbx: set focus */
   return(result);
}


/*---------------------------------------------------------------------------*/
/* testMsg() - Display parametered messaged box from main window.      [mg]  */
/*---------------------------------------------------------------------------*/

int testMsg(str, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7,
                 arg8, arg9, arga, argb, argc, argd, arge, argf)
BYTE  *str;
int   arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7;
int   arg8, arg9, arga, argb, argc, argd, arge, argf;
{
   return(testBox(NULL, -MB_ICONHAND, STR_ERRCAPTION, str, 
                  arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, 
                  arg8, arg9, arga, argb, argc, argd, arge, argf));
}


/*---------------------------------------------------------------------------*/
/* testResMsg() -                                                      [mbb] */
/*---------------------------------------------------------------------------*/

/* mbbx 2.00: new routine... */

int testResMsg(wResID, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)
WORD  wResID;
int   arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7;
{
   BYTE  work[80];

   LoadString(hInst, wResID, (LPSTR) work, 80);
   return(testMsg(work, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7));
}

/*---------------------------------------------------------------------------*/
/* testMsgAux() -                                                      [mbb] */
/*---------------------------------------------------------------------------*/

VOID testMsgAux(str, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7,
                     arg8, arg9, arga, argb, argc, argd, arge, argf)
BYTE  *str;
int   arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7;
int   arg8, arg9, arga, argb, argc, argd, arge, argf;
{
   int   hFile, len, ndx;
   BYTE  work[STR255];

   if((hFile = open("aux", 2)) != -1)
   {
      len = sprintf(work, str, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7,
                               arg8, arg9, arga, argb, argc, argd, arge, argf);

      write(hFile, work, len);
      write(hFile, "\r\n", 2);

      close(hFile);
   }
}

