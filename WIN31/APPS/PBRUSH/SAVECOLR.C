/****************************Module*Header******************************\
* Module Name: savecolr.c                                               *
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

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

extern DWORD *rgbColor;

BOOL SaveColr(HWND hWnd, char *fileName)
{
   int         i;
   int         fh;
   COLORhdr    hdr;
   OFSTRUCT    of_ReOpenBuff;

   if ((fh = OpenFile(fileName, &of_ReOpenBuff, OF_CREATE | OF_WRITE)) 
           == -1) {
       if(of_ReOpenBuff.nErrCode == 0x04)
           SimpleMessage(IDSCantCreate, fileName, MB_OK | MB_ICONEXCLAMATION);
       else
           SimpleMessage(IDSCantOpen, fileName, MB_OK | MB_ICONEXCLAMATION);
       return FALSE;
   }

   /* fill in color header */
   hdr.tag    = 'C';
   hdr.colors = MAXcolors;
   for (i = 0; i < sizeof(hdr.reserved); ++i)
       hdr.reserved[i] = 0;

   if (_lwrite(fh, (LPSTR) &hdr, sizeof(hdr)) != sizeof(hdr)) {
       SimpleMessage(IDSHdrSave, fileName, MB_OK | MB_ICONEXCLAMATION);
       _lclose(fh);
       return FALSE;
   }

   if (_lwrite(fh, (LPSTR) rgbColor, MAXcolors * sizeof(DWORD)) 
           != MAXcolors * sizeof(DWORD)) {
       SimpleMessage(IDSUnableSave, fileName, MB_OK | MB_ICONEXCLAMATION);
       _lclose(fh);
       return FALSE;
   }

   _lclose(fh);
   return TRUE;
}
