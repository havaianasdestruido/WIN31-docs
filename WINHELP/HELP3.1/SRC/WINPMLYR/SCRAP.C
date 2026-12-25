/*****************************************************************************
*                                                                            *
*  SCRAP.C                                                                   *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Description: Cursor layer functions                                *
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision History:   Created 4/4/88 by Robert Bunney                       *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Known Bugs: None                                                          *
*                                                                            *
*                                                                            *
*                                                                            *
*****************************************************************************/

#define H_WINSPECIFIC
#define NOCOMM
#define H_DE
#define H_SCRAP
#define H_ASSERT
#include <help.h>

/*******************
**
** Name:      FPutScrap
**
** Purpose:   Inserts data in the clipboard
**
** Arguments: qde    - Far pointer to display environment
**            lcb    - Count of the number of bytes to copy
**            wType  - Data type to copy to the clipboard
**            qvData - pointer to the data to copy
**
** Returns:   fTRUE if successful or fFALSE if an error occurred
**
** Note:      Currently only supports SF_TEXT.  Also note that
**            inserting a format that already exists will replace
**            that format in the scrap.
**
*******************/

BOOL FPutScrap(qde, lcb, wType, qvData)
QDE  qde;
LONG lcb;
WORD wType;
QB   qvData;
  {
  GH h;
  QCH qch;
                                        /* Only text supported              */
  AssertF(wType == SF_TEXT);
                                        /* Get pointer to "raw" handle      */
  if ((h = GlobalAlloc(GHND, lcb)) == NULL)
    return fFalse;
  if ((qch = GlobalLock(h)) == NULL)
    {
    GlobalUnlock(h);
    return fFalse;
    }

  QvCopy(qch, qvData, lcb);             /* Copy data to handle              */
  GlobalUnlock(h);
  OpenClipboard(qde->hwnd); 
                                        /* Place handle in clipboard        */
  EmptyClipboard();
  SetClipboardData(wType, h);
  CloseClipboard();
  return fTrue;
  }


/*******************
**
** Name:      HGetScrap
**
** Purpose:   Gets data from the clipboard
**
** Arguments: qde    - far pointer to a display environment
**            wType  - Data type to copy to the clipboard
**
** Returns:   A handle to the a copy of the clipboard.  NULL is
**            returned if an error occurred or if the specified
**            format is not available.
**
** Note:      Currently only supports SF_TEXT.
**
*******************/

GH HGetScrap(qde, wType)
QDE qde;
WORD wType;
  {
  GH     hRet,   hClip;
  QCH    qchRet, qchClip;

  AssertF(wType == SF_TEXT);            /* Only text is supporte currently  */

  OpenClipboard(qde->hwnd);
                                        /* Get handles for clipboard and... */
  if ((hClip = GetClipboardData(wType)) == NULL)
    {
    CloseClipboard();
    return NULL;
    }
                                        /* ...to return data in             */
  if ((hRet = GlobalAlloc(GHND, GlobalSize(hClip))) == NULL)
    {
    CloseClipboard();
    return NULL;
    }

  qchClip = GlobalLock(hClip);          /* Get pointers to handle and copy  */
  qchRet  = GlobalLock(hRet);
  QvCopy(qchRet, qchClip, GlobalSize(hClip));

  GlobalUnlock(hClip);
  GlobalUnlock(hRet);
  CloseClipboard();
  return hRet;
  }
