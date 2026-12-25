/****************************Module*Header******************************\
* Module Name: setcurs.c                                                *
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
#include "pbrush.h"

#ifdef PENWIN
#include <penwin.h>

extern VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);
#endif // PENWIN

extern struct csstat CursorStat;
extern char *cuArray[];
extern HANDLE hInst;
extern HDC imageDC;
extern int cursTool;
extern int theBrush;
extern HWND pbrushWnd[];
extern LPSTR DrawCursor;

static int TurnedOff = FALSE;

int SetCursorOn()
{
   if (!TurnedOff)
       return FALSE;
   TurnedOff = FALSE;
   SetCursor(LoadCursor(NULL, IDC_ARROW));

   return TRUE;
}

SetCursorOff()
{
   register HCURSOR oldc;

   if (CursorStat.allowed)
       return FALSE;

   TurnedOff = TRUE;
   oldc = SetCursor(NULL);

   return oldc;
}

LPSTR szPbCursor(curnum)
int curnum;
{        
   switch (curnum) {
      case HANDtool:
         return IDC_ARROW;
#ifdef PENWIN
		case TEXTtool:
         if(lpfnRegisterPenApp)
				return IDC_PEN;
			else
				return IDC_IBEAM;
#endif

      default:
         return (cuArray[curnum]) ? ((LPSTR) cuArray[curnum]) : NULL;
   }
}

/************  this actually creates a cursor  *******/

HCURSOR PbCreateCursor(int wtool, int wbrush)
{
   static HANDLE   hCurs = 0;
   static int      cntr = 0;

   int     bsize;
   LPSTR   bbtest;
   int     curhoriz, curvertic;
   HDC     cursDC;
   HBITMAP hBitmap;
   POINT   curloc;

   if (hCurs && GlobalLock(hCurs)) {
       GlobalUnlock(hCurs);
       GlobalUnlock(hCurs);
       hCurs = 0;  /* don't do this again */
   }

   if (wtool < 0)
       return NULL;

   /* to avoid setting same cursor twice */
   if (1 & ++cntr)
       hCurs = LoadCursor(hInst, "dummy");
   else
       hCurs = LoadCursor(hInst, "xdummy");

   if (!hCurs) {
       SetCursor(NULL);
       return NULL;
   }

   bbtest = GlobalLock(hCurs);
   if (!bbtest) {
       SetCursor(hCurs);
       SetCursor(NULL);
       bbtest = GlobalLock(hCurs);
   }

   if (bbtest) {
       curhoriz = *(2 + (LPINT) bbtest);
       curvertic = *(3 + (LPINT) bbtest);
       cursDC = CreateCompatibleDC(imageDC);
       if (cursDC) {
           hBitmap = CreateBitmap(curhoriz, curvertic, 1, 1, 0L);
           if (hBitmap) {
               bsize = 2 * (int) (((long) curhoriz * (long) curvertic) / 16L);
               SelectObject(cursDC, hBitmap);
               PatBlt(cursDC, 0, 0, curhoriz, curvertic, WHITENESS);
               GetBitmapBits(hBitmap, (DWORD) bsize, bbtest + 12);
               PatBlt(cursDC, 0, 0, curhoriz, curvertic, BLACKNESS);
               if (wtool != BRUSHtool && wtool != ZOOMINtool) {
                   curloc.x = *(LPINT) bbtest = curhoriz / 2;
                   curloc.y = *(1 + (LPINT) bbtest) = curvertic / 2;
               } else {
                   curloc.x = *(LPINT) bbtest = 0;
                   curloc.y = *(1 + (LPINT) bbtest) = 0;
               }
               DrawpbCsr(cursDC, curloc, wtool, wbrush);
               GetBitmapBits(hBitmap, (DWORD) bsize, bbtest + bsize + 12);
               DeleteDC(cursDC);   /* these lines must be in right order */
               DeleteObject(hBitmap);
           } else
               DeleteDC(cursDC);
       }
       return hCurs;
   }

   return NULL;
}


void PbSetCursor(LPSTR curwho)
{
   register unsigned int i;
   DWORD   ccomp;
   LPSTR   tl;
   HCURSOR hCurs;
   HWND theWnd;

   ccomp = (DWORD) curwho; /* type for comparison */
   CursorStat.allowed = TRUE;
   CursorStat.inrsrc = TRUE;

   PbCreateCursor(-1, 0);  /* unlock any prior created cursor */

   theWnd = bZoomedOut ? zoomOutWnd : pbrushWnd[PAINTid];

   if (!ccomp) {
       CursorStat.inrsrc = FALSE;
       if (SizeCsr(cursTool, theBrush)) {
           SetClassWord(theWnd, GCW_HCURSOR, 
                        hCurs = PbCreateCursor(cursTool, theBrush));
       } else {
           SetClassWord(theWnd, GCW_HCURSOR, NULL);
           SetCursor(hCurs = NULL);  /* set to null */
           CursorStat.allowed = FALSE;
       }
   } else if (ccomp < (DWORD) IDC_ARROW || ccomp > (DWORD) IDC_ICON) {
       i = (unsigned int) ccomp;
       tl = ((LPSTR) &DrawCursor) + i - (unsigned int) &DrawCursor;
       SetClassWord(theWnd, GCW_HCURSOR, 
                    hCurs = LoadCursor(hInst, tl));
#ifdef PENWIN
   } else if (LOWORD(ccomp) >= IDC_ARROW && LOWORD(ccomp) <= IDC_ICON) {
       SetClassWord(theWnd, GCW_HCURSOR, 
                    hCurs = LoadCursor(NULL, curwho));	
#endif
   } 
   else
       SetClassWord(theWnd, GCW_HCURSOR, 
                    hCurs = LoadCursor(hInst, curwho));	
   if (hCurs)
       SetCursor(hCurs);
}
