/* 
 * npfile.c  - Routines for file i/o for notepad 
 *   Copyright (C) 1984-1991 Microsoft Inc.	
 */

#include "notepad.h"

HANDLE hFirstMem;

/* IsNotepadEmpty
 * Check if the edit control is empty.  If it is, put up a messagebox
 * offering to delete the file if it already exists, or just warning
 * that it can't be saved if it doesn't already exist
 *
 * Return value:  TRUE, warned, no further action should take place
 *                FALSE, not warned, or further action is necessary
 * 30 July 1991            Clark Cyr
 */
short FAR IsNotepadEmpty(
HWND hwndParent,
char *szFileSave,
BOOL fNoDelete)
{
  unsigned cch;
  short nRetVal = FALSE;

  cch = (unsigned) SendMessage(hwndEdit, WM_GETTEXTLENGTH, 0, (LONG)0);

/* If notepad is empty, complain and delete file if necessary. */
  if (!cch) 
    {
      if (fNoDelete)
          nRetVal = AlertBox(hwndParent, szNN, szCSEF, 0,
                                     MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
      else if ((nRetVal = AlertBox(hwndNP, szNN, szEFD, szFileSave,
                    MB_APPLMODAL | MB_OKCANCEL | MB_ICONEXCLAMATION)) == IDOK) 
        {
          Remove((LPSTR)rgbOpen.szPathName);
          New(FALSE);
        }
    }
  return nRetVal;   
}

/* ** Save notepad file to disk.  szFileSave points to filename.  fSaveAs
      is TRUE iff we are being called from SaveAsDlgProc.  This implies we must
      open file on current directory, whether or not it already exists there
      or somewhere else in our search path. */
/*  Assumes that text exists within hwndEdit.    30 July 1991  Clark Cyr */
BOOL FAR SaveFile(
	HWND	hwndParent,
	char	*szFileSave,
	BOOL	 fSaveAs)
{
    LPSTR lpch;
    unsigned cch;
    BOOL    fFormatted;
    BOOL    fNew = FALSE;

    /* Display the hour glass cursor */
    SetCursor(hWaitCursor);

    /* If saving to an existing file, make sure correct disk is in drive */
    if (!fSaveAs) 
    {
	    fp = OpenFile(szFileSave, &rgbOpen, 
                OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE | OF_SHARE_DENY_WRITE);
        /* Otherwise open file on current directory. */
    } 
    else 
    {
	    /* Try lopen before lcreate so that if file exists and write fails,
    	   file is not trashed. */
    	if ((fp = _lopen(szFileSave, READ_WRITE)) < 0) 
	        fNew = ((fp = _lcreat(szFileSave, 0)) >=0);
    }

    if (fp == -1)
    {
        if (fSaveAs) 
            AlertBox(hwndParent, szNN, szCREATEERR, szFileSave,
                 MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
        return FALSE;
    } 
    else 
    {
        /* if wordwrap, remove soft carriage returns */
        fFormatted = (BOOL) SendMessage(hwndEdit, EM_FMTLINES, (WORD)FALSE, 0L);
	    lpch  = (LPSTR)LocalLock(hEdit);

    	/* Must get text length again after formatting */
	cch = (unsigned) SendMessage(hwndEdit, WM_GETTEXTLENGTH, 0, (LONG)0);

        if (_lwrite(fp, lpch, cch) != cch)
        {
    	    LocalUnlock(hEdit);
	        _lclose(fp);
            if (fNew)
            {
		        AnsiToOem(szFileSave, szFileSave);
	        	Remove((LPSTR)szFileSave);
    		    OemToAnsi(szFileSave, szFileSave);
            }
    	    AlertBox(hwndParent, szNN, szWE, szFileSave, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
	        return FALSE;
        }
        else
        {
    	    _lwrite(fp, lpch, 0);   /* This resets eof */
	        SendMessage(hwndEdit, EM_SETMODIFY, FALSE, 0L);
	        SetTitle(szFileSave);
    	    fUntitled = FALSE;
        }

    	_lclose(fp);
         /* if wordwrap, insert soft carriage returns */
	    if (fFormatted)
            SendMessage(hwndEdit, EM_FMTLINES, (WORD)TRUE, 0L);
    	/* Reset OpenFile's OFSTRUCT buffer */
	    if (fSaveAs)
	        _lclose(OpenFile(szFileSave, &rgbOpen, OF_READ));

    	LocalUnlock(hEdit);
    }

    return TRUE;
}

#include <stdio.h>

/* **Read contents of file from disk.  File is already open, referenced by
    handle fp */
BOOL FAR LoadFile(
	char *sz)
{
    unsigned  cch, i;
    long      lcch;
    LPSTR     lpch;
    BOOL      fLog;
    char      *p;
    char     szSave[CCHFILENAMEMAX]; /* Private copy of current filename */

    if (fp == -1)
    {
	    AlertBox(hwndNP, szNN, szDiskError, sz, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
    	return FALSE;
    }

    /* Display the hour glass */
    SetCursor(hWaitCursor);

    /* Get size of file, then reset file pointer */
    lcch = _llseek(fp, 0L, 2);
    cch = LOWORD(lcch);
    _llseek(fp, 0L, 0);

    /* If file too big, or not enough memory, inform user */
    if ((lcch > (LONG)CCHNPMAX) || !(LocalReAlloc(hEdit, cch+1, LHND)))
    {
/* Bug 7441: New() causes szFileName to be set to "Untitled".  Save a
 *           copy of the filename to pass to AlertBox.
 *  17 November 1991    Clark R. Cyr
 */
        lstrcpy(szSave, sz);
        if (lcch <= (LONG)CCHNPMAX)
        {
   	        SendMessage(hwndEdit, WM_SETTEXT, 0, (LONG)(LPSTR)"");
            New(FALSE);

            if (LocalReAlloc(hEdit, cch+1,LHND))
                 goto GotMemory;
            else
            {
                _lclose(fp);
   	            AlertBox(hwndNP, szNN, szFTL, szSave, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
                return FALSE;
            }
        }
        _lclose(fp);
        New(FALSE);
    	AlertBox(hwndNP, szNN, szFTL, szSave, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
	    return FALSE;
    }

GotMemory:
    /* Reset selection to 0 */
    SendMessage(hwndEdit, EM_SETSEL, 0, 0L);

    /* Read file into buffer */
    lpch = LocalLock(hEdit);

    _lread(fp, lpch, (unsigned)cch);
    _lclose(fp);

    /* Fix NUL chars if any, in the file */
    for (i = 0, p = (char *)lpch; i < cch; i++, p++)
    {
        if (*p == 0)
            *p = ' ';
    }
    *(lpch + cch) = 0;	    /* zero terminate the thing */

    /* if size of file not same as string length of file, it's not text. */
    /* Bug 12311: If the file is of 0 length, don't fail.
     *            21 August 1991   Clark R. Cyr
     */
    if (cch && (unsigned)lstrlen(lpch) < (unsigned)(cch-1))
    {
    	LocalUnlock(hEdit);
	    AlertBox(hwndNP, szNN, szINF, sz, MB_APPLMODAL|MB_OK|MB_ICONEXCLAMATION);

    	/*- Bug fix for 1.02 - Remove this call to LocalReAlloc because
	        a)	It caused edit control to trash heap since edit control does
    	    not know that size has changed.
	        b)	It is not necessary, since the New() that follows causes a
            settext which cause reallocation by edit control. */

        /*LocalReAlloc(hEdit, 0, LHND);*/

	    New(FALSE);
    	return (FALSE);
    }

    fLog = *lpch++ == '.' && *lpch++ == 'L' && *lpch++ == 'O' && *lpch == 'G';
    LocalUnlock(hEdit);

    lstrcpy(szFileName, sz);
    SetTitle(sz);
    fUntitled = FALSE;

    /* Don't display text until all done. */
    SendMessage(hwndEdit, WM_SETREDRAW, (WORD)FALSE, (LONG)0);

    /* Pass handle to edit control.  This is more efficient than WM_SETTEXT
       which would require twice the buffer space. */

/* Bug 7443: If EM_SETHANDLE doesn't have enough memory to complete things,
 * it will send the EN_ERRSPACE message.  If this happens, don't put up the
 * out of memory notification, put up the file to large message instead.
 *  17 November 1991     Clark R. Cyr
 */
    wEmSetHandle = SETHANDLEINPROGRESS;
    SendMessage(hwndEdit, EM_SETHANDLE, (WORD)hEdit, (LONG)0);
    if (wEmSetHandle == SETHANDLEFAILED)
      {
        wEmSetHandle = 0;
   	AlertBox(hwndNP, szNN, szFTL, sz, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
        SendMessage(hwndEdit, WM_SETREDRAW, (WORD)TRUE, (LONG)0);
        New(FALSE);
        return FALSE;
      }
    wEmSetHandle = 0;

    /* added 01-Jul-1987 by davidhab. */
    PostMessage(hwndEdit, EM_LIMITTEXT, (WORD)CCHNPMAX, 0L);

    /* If file starts with ".LOG" go to end and stamp date time */
    if (fLog)
    {
	    SendMessage(hwndEdit, EM_SETSEL, 0, MAKELONG(cch,cch));
    	InsertDateTime(TRUE);
    }

    /* Move vertical thumb to correct position */
    SetScrollPos(hwndNP, SB_VERT,
		 (int)SendMessage(hwndEdit, WM_VSCROLL, EM_GETTHUMB, 0L), TRUE);

    /* Now display text */
    SendMessage(hwndEdit, WM_SETREDRAW, (WORD)TRUE, (LONG)0);
    InvalidateRect(hwndEdit, (LPRECT)NULL, TRUE);
    UpdateWindow(hwndEdit);

    return TRUE;
}

/* ** New Command - reset everything */
void FAR New(
    BOOL    fCheck)
{

    if (!fCheck || CheckSave(FALSE))
    {
    	SendMessage(hwndEdit, WM_SETTEXT, 0, (LONG)(LPSTR)"");
	    fUntitled = TRUE;
    	lstrcpy(szFileName, szUntitled);
        SetTitle(szFileName);
        SendMessage(hwndEdit, EM_SETSEL, 0, 0L);
        LocalReAlloc(hEdit, 0, LHND);
        SendMessage(hwndEdit, EM_SETHANDLE, (WORD)hEdit, 0L);
	    szSearch[0] = 0;
    }
}

/* ** If sz does not have extension, append ".TXT" */
void FAR AddExt(
	char *sz)
{
    char *pch1;
    int ch;

    pch1 = sz + lstrlen(sz);

    while ((ch = *pch1) != '.' && ch != '\\' && ch != ':' && pch1 > sz)
    	pch1 = (char *)AnsiPrev(sz, pch1);

    if (*pch1 != '.')
        lstrcat(sz, ".TXT");
}
