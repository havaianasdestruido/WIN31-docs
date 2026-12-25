/****************************Module*Header******************************\
* Module Name: loadcolr.c                                               *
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

#define NODRAWFRAME      
#define NOKEYSTATES      
#define NOATOM
#define NOGDICAPMASKS
#define NOSOUND       
#define NOCOMM    
#define NOKANJI       
#define NOPROFILER      
#define NOWH       /* SetWindowsHook and WH_* */
#define NOSCROLL
#define NOICONS

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

extern DWORD bwColor[];
extern DWORD *rgbColor;
extern HWND pbrushWnd[];
extern char colorPath[];

BOOL LoadColr(HWND hWnd, char *fileName)
{
   int         i;
   int         fh;
   COLORhdr    hdr;
   DWORD       tempColor[MAXcolors];
   long        bwvalue;
   OFSTRUCT    of_ReOpenBuff;
   WORD        errmsg, wSize;

   if ((fh = OpenFile(fileName, &of_ReOpenBuff, OF_READ | OF_SHARE_DENY_WRITE)) == -1) {
       errmsg = IDSCantOpen;
       goto error1;
   }

   wSize = sizeof(hdr);
   if (_lread(fh, (LPSTR) &hdr, wSize) != wSize) {
       errmsg = IDSUnableHdr;
       goto error2;
   }

   if ('C' != hdr.tag || MAXcolors != hdr.colors) {
       errmsg = IDSBadHeader;
       goto error2;
   }

   wSize = sizeof(tempColor);
   if (_lread(fh, (LPSTR) tempColor, wSize) != wSize) {
       errmsg = IDSBadData;
       goto error2;
   }

   _lclose(fh);

   for (i = 0; i < MAXcolors; ++i) {
       if (bwColor == rgbColor) {
           bwvalue = (30 * GetRValue(tempColor[i]) +
                      59 * GetGValue(tempColor[i]) +
                      11 * GetBValue(tempColor[i])) / 100;
           rgbColor[i] = RGB(bwvalue, bwvalue, bwvalue);
       } else
           rgbColor[i] = tempColor[i];
   }

   InvalidateRect(pbrushWnd[COLORid], NULL, FALSE);
   UpdateWindow(pbrushWnd[COLORid]);

   getcwd(colorPath, PATHlen);
   return TRUE;

error2:
   _lclose(fh);

error1:
   SimpleMessage(errmsg, fileName, MB_OK | MB_ICONEXCLAMATION);
   return FALSE;
}

