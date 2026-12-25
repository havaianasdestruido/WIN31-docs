/*
 * CLKINIT.C - Windows clock, clock.ini file routines
 *
 */

/* get rid of stuff from windows.h */
#define NOGDICAPMASKS
#define NOVIRTUALKEYCODES
#define NOWINMESSAGES
#define NOWINSTYLES
#define NOMENUS
#define NOICONS
#define NOKEYSTATES
#define NOSYSCOMMANDS
#define NORASTEROPS
#define NOATOM
#define NOCLIPBOARD
#define NOCOLOR
#define NOCTLMGR
#define NODRAWTEXT
/**** #define NOGDI     ***/
/**** #define NOKERNEL  ***/
#define NOMB
#define NOMEMMGR
#define NOMETAFILE
#define NOMINMAX
#define NOMSG
#define NOOPENFILE
#define NOSCROLL
#define NOSOUND
#define NOTEXTMETRIC
#define NOWH
#define NOWINOFFSETS
#define NOHELP
#define NOPROFILER
#define NODEFERWINDOWPOS
#define NODRIVERS
#define NODBCS
#define NOSYSPARAMSINFO
#define NOSCALABLEFONT

#include "windows.h"
#include "clock.h"

#define ISDIGIT(c)  ((c) >= '0' && (c) <= '9')

int NEAR PASCAL atoi(LPSTR sz)
{
  int n = 0;
  BOOL bNeg = FALSE;

  if (*sz == '-')
    {
      bNeg = TRUE;
      sz++;
    }

  while (ISDIGIT(*sz))
    {
      n *= 10;
      n += *sz - '0';
      sz++;
    }
  return bNeg ? -n : n;
}


//
// void NEAR PASCAL PrepareSavedWindow( PSTR szBuf, PRECT pRect )
//
// in:
//     pRect    Window coordinates to save
// out:
//     szBuf    buffer containing formatted info
//
// note: format in clock.ini is : POSITION left,top,right,bottom


void NEAR PASCAL PrepareSavedWindow( PSTR szBuf, PRECT pRect )
{
  wsprintf( szBuf, "%i,%i,%i,%i", pRect->left, pRect->top, pRect->right,
        pRect->bottom );
}


//
// void NEAR PASCAL ParseSavedWindow(PSTR szBuf, PRECT pRect)
//
// in:
//    szBuf    buffer to parse out all the saved window stuff
//             if NULL pwin is filled with all defaults
// out:
//    pRect    filled with the window rectangle coords.
//             If any fields do not exist this is
//             initialized with the standard defaults
//
// expected format is left,top,right,bottom

void NEAR PASCAL ParseSavedWindow(PSTR szBuf, PRECT pRect )
{
  PINT pint;
  int count;
  short cxFrame  = GetSystemMetrics(SM_CXFRAME);
  short cxSize   = GetSystemMetrics(SM_CXSIZE);
  short cyFrame  = GetSystemMetrics(SM_CYFRAME);
  short cySize   = GetSystemMetrics(SM_CYSIZE);

  count = 0;
  pint = (PINT)pRect;

  while (*szBuf && count < 4)
    {
      *pint = atoi(szBuf);
      pint++;         // advance to next field

      while (*szBuf && *szBuf != ',')
          szBuf++;

      while (*szBuf && *szBuf == ',')
          szBuf++;

      count++;
    }
  if ((count < 4) ||
      (pRect->left >= pRect->right) || (pRect->top >= pRect->bottom))
    {
      HDC hDC = GetDC(NULL);
      int nPixMMX = GetDeviceCaps(hDC, HORZRES)/GetDeviceCaps(hDC, HORZSIZE);
      int nPixMMY = GetDeviceCaps(hDC, VERTRES)/GetDeviceCaps(hDC, VERTSIZE);
      ReleaseDC(NULL, hDC);

/* Bug #14014:  These sizes chosen for showing date in title bar as well as
 * instruction speed.    24 September 1991    Clark Cyr
 */
      pRect->left   = CW_USEDEFAULT;
      pRect->top    = SW_SHOWNORMAL;
      pRect->right  = 64 * nPixMMX + 4 * cxFrame;
      pRect->bottom = 64 * nPixMMY + 4 * cyFrame + cySize;
    }
  else
    {
      short cxScreen = GetSystemMetrics(SM_CXSCREEN);
      short cyScreen = GetSystemMetrics(SM_CYSCREEN);

      pRect->right -= pRect->left;  /* right is now width   */
      pRect->bottom -= pRect->top;  /* bottom is now height */

      if (pRect->left > cxScreen - cxFrame - cxSize)
          pRect->left = cxScreen - cxFrame - cxSize;
      else if (pRect->left < cxFrame + cxSize - pRect->right)
          pRect->left = cxFrame + cxSize - pRect->right;

      if (pRect->top > cyScreen - cyFrame - cySize)
          pRect->top = cyScreen - cyFrame - cySize;
      else if (pRect->top < cxFrame + cxSize - pRect->bottom)
          pRect->top = cxFrame + cxSize - pRect->bottom;
    }

}



void NEAR PASCAL PrepareSavedFlags( PSTR szBuf, PCLOCKDISPSTRUCT pClck )
{
    wsprintf( szBuf, "%i,%i,%i,%i,%i,%i",
    (pClck->wFormat == IDM_ANALOG ? 1 : 0),
    (pClck->bIconic ? 1 : 0), (pClck->bNoSeconds ? 1 : 0),
    (pClck->bNoTitle ? 1 : 0), (pClck->bTopMost ? 1 : 0),
    (pClck->bNoDate ? 1 : 0) );
}

#define ADVANCE( sz )  while( *sz && *sz != ',' ) sz++; \
               while( *sz && *sz == ',' ) sz++; \
               if( !*sz ) return;

void NEAR PASCAL ParseSavedFlags( PSTR szBuf, PCLOCKDISPSTRUCT pClck )
{
    pClck->wFormat = IDM_DIGITAL;
    pClck->bIconic = FALSE;
    pClck->bNoSeconds = FALSE;
    pClck->bNoTitle = FALSE;
    pClck->bTopMost = FALSE;
    pClck->bNoDate = FALSE;

    if( !szBuf )
    return;

    pClck->wFormat = (atoi(szBuf) ? IDM_ANALOG : IDM_DIGITAL );
    ADVANCE( szBuf );
    pClck->bIconic = (atoi(szBuf) ? TRUE : FALSE );
    ADVANCE( szBuf );
    pClck->bNoSeconds = (atoi(szBuf) ? TRUE : FALSE );
    ADVANCE( szBuf );
    pClck->bNoTitle = (atoi(szBuf) ? TRUE : FALSE );
    ADVANCE( szBuf );
    pClck->bTopMost = (atoi(szBuf) ? TRUE : FALSE );
    ADVANCE( szBuf );
    pClck->bNoDate = (atoi(szBuf) ? TRUE : FALSE );
}
