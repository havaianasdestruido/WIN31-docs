#include "cardfile.h"

/************************************************************************/
/*                                                                      */
/*  Windows Cardfile - Written by Mark Cliggett                         */
/*  (c) Copyright Microsoft Corp. 1985, 1991 - All Rights Reserved      */
/*                                                                      */
/************************************************************************/

int fNoTempFile = FALSE;
char TempFile[PATHMAX];
OFSTRUCT ofTempFile;

char SavedIndexLine[LINELENGTH+1];


/* Read text data for a card. */
int TextRead(
    int fh,
    char *szBuf)
{
    int tSize;

    *szBuf = 0;
    /* get text size */
    if (myread(fh, &tSize, sizeof(int)) < sizeof(int))
        return -1;
    /* truncate it if too long */
    if (tSize >= CARDTEXTSIZE)
        tSize = CARDTEXTSIZE-1;
    /* read the text */
    if (mylread(fh, szBuf, tSize) < tSize)
        return -1;
    szBuf[tSize] = 0;

    return tSize;
}

/* append cardfile extension to the given filename */
void AppendExtension(
    char *pName,
    char *pBuf)
{
    char *p;
    char ch;

    lstrcpy(pBuf, pName);
    p = pBuf + lstrlen(pBuf);
    while ((ch = *p) != '.' && ch != '\\' && ch != ':' && p > pBuf)
        p = (PSTR)(DWORD)AnsiPrev(pBuf, p);
    if (*p != '.') 
        wsprintf(pBuf, "%s.%s", (LPSTR)pName, (LPSTR)szFileExtension);
    AnsiUpper(pBuf);
}

/*
 * write CardHead, Card object and Text
 */
int WriteCurCard(
    PCARDHEADER pCardHead,
    PCARD pCard,
    char *pText)
{
    int fh;
    DWORD lEnd;
    WORD tSize;
    int Result;

    if ((fh = OpenFile(TempFile, &ofTempFile, 
            OF_SHARE_EXCLUSIVE | OF_CANCEL | OF_REOPEN | OF_READWRITE)) == -1)
        return IndexOkError(EOPENTEMPSAVE);

    lEnd = _llseek(fh, 0L, 2);  /* seek to the end of the file */

    Hourglass(TRUE);
    tSize = lstrlen(pText);
    if (tSize >= CARDTEXTSIZE)
        tSize = CARDTEXTSIZE-1;

    /* If an embedded object is open for editing, try to update */
    Result = UpdateEmbObject(&CurCard, MB_YESNO);
    if (Result != IDYES && !fInsertComplete)
    {
        PicDelete(pCard);
        fInsertComplete = TRUE;
    }

    if (!PicWrite(pCard, fh, FALSE) ||                      /* write object, */
        mywrite(fh, &tSize, sizeof(int)) < sizeof(int) ||   /* text size,    */
        mylwrite(fh, pText, tSize) < tSize)                 /* text.         */
    {
        _lclose(fh);
        Hourglass(FALSE);
        return IndexOkError(EDISKFULLSAVE);
    }
    _lclose(fh);
    pCardHead->flags |= FTMPFILE;
    pCardHead->lfData = lEnd;

    /* Make a copy of the current index line for restore purposes */
    lstrcpy(SavedIndexLine, pCardHead->line);

    Hourglass(FALSE);
    return(TRUE);
}

int ReadCurCardData(
    PCARDHEADER pCardHead,
    PCARD pCard,
    char *pText)
{
    int fh;
    BOOL fOld;

    /* !!!bozo check for deleteable objects here? */

    if (pCardHead->flags & FNEW)
        return TRUE;

    if (pCardHead->flags & FTMPFILE)
    {
        fh = OpenFile(TempFile, &ofTempFile, 
                OF_SHARE_EXCLUSIVE | OF_REOPEN | OF_READWRITE | OF_CANCEL);
        fOld = FALSE;
    }
    else 
    {
        fh = fhMain;
        fOld = fOldCardfile;
    }

    if (fh == -1)
        return BuildAndDisplayMsg(E_CANT_REOPEN_FILE, 
            (pCardHead->flags & FTMPFILE)? TempFile: CurIFile);
        
    Hourglass(TRUE);
    if (_llseek(fh, pCardHead->lfData, 0) == -1 ||
        !PicRead(pCard, fh, !fOLE || fOld) ||   /* read object  */
        TextRead(fh, pText) < 0)                /* and the text */
    {
        if (pCardHead->flags & FTMPFILE)
            _lclose(fh);
        IndexOkError(E_FAILED_TO_READ_CARD);
    } 
    Hourglass(FALSE);
    if (pCardHead->flags & FTMPFILE)
        _lclose(fh);

    /* Make a copy of the Index line for restoring latter */
    lstrcpy(SavedIndexLine, pCardHead->line);

    return TRUE;
}


/* return ptr to the first occurrence of the given char in the string */
/* return ptr to filename in the given path */
LPSTR FileFromPath(
    LPSTR lpStr)
{
    LPSTR lp;

    lp = StrRChr(lpStr, NULL, '\\');
    if (lp == NULL)
        return lpStr;
    else
        return (lp+1);
}


/* create space in the array of hdrs for n more cards */
BOOL ExpandHdrs(
    int n)
{
    DWORD cBytes;

    cBytes = mylmul((cCards+n),sizeof(CARDHEADER));
    /* if data > 64K or reallocation fails, return failure */
    if (cBytes >= 0x0000FFFF ||
        !GlobalReAlloc(hCards, cBytes, GMEM_MOVEABLE))
    {
        return IndexOkError(EINSMEMORY);
    }

    return TRUE;
}

