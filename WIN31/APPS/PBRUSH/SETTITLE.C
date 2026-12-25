/****************************Module*Header******************************\
* Module Name: settitle.c                                               *
*                                                                       *
*                                                                       *
*                                                                       *
* Created: 1989                                                         *
*                                                                       *
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
* A general description of how the module is used goes here.            *
*                                                                       *
* Additional information such as restrictions, limitations, or special  *
* algorithms used if they are externally visible or effect proper use   *
* of the module.                                                        *
\***********************************************************************/

#include "onlypbr.h"
#undef NOKERNEL
#undef NOLSTRING

#include <windows.h>
#include <string.h>
#include "pbrush.h"

extern HWND pbrushWnd[];
extern char pgmTitle[];

void SetTitle(char *pstr)
{
   char title[2*WNDTITLElen];

   if (lstrlen(pstr) > WNDTITLElen)
        pstr[WNDTITLElen] = 0;
   lstrcpy(title, pgmTitle);
   lstrcat(title, " - ");
   lstrcat(title, pstr);
   SetWindowText(pbrushWnd[PARENTid], title);
}
