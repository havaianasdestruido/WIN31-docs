/*
 * CLIPFILE.C - Windows Clipboard File I/O Routines
 */

/* NOTE:
 *   When saving the contents of the clipboard we SetClipboardData(fmt, NULL)
 *   to free up the memory associated with each clipboard format.  Then
 *   after we are done saving we take over as the clipboard owner.  This
 *   causes OWNERDRAW formats to be lost in the save process.
 */

#include "clipbrd.h"

#define ATTRDIRLIST 0xC010

/* EXTERN data */
extern BOOL fAnythingToRender;
extern char szDefExt[]; 	     /* default filter spec. for above	  */

/* FORWARD procs */
int  FAR PASCAL SetCurrentDirectory(LPSTR);
BOOL FAR PASCAL SaveAsDlgProc(HWND, WORD, WORD, LONG);


char        szFileSpecifier[] = "*.CLP";
OFSTRUCT    ofStruct;                /* for reopening clipboard file */
#ifdef JAPAN
extern char szCaptionName[];
#endif

/* ofSaveStruct is required; Otherwise, the following bug will occur
 *   When the contents of the clipboard are loaded from a file, the
 *   ofStruct is used to open the file and the data handles assigned to
 *   the clipboard are NULL because of DELAYED RENDERING; Delayed
 *   rendering will be done by reading from the file (ofStruct). But,
 *   now, if the contents are to be saved into another file, it should
 *   use the same ofStruct, because data has to be obtained from this
 *   file using delayed rendering; So, a temporary ofSaveStruct is used
 *   to hold the saved file's info; Once the save is successful, the
 *   contents of ofSaveStruct are copied onto ofStruct
 */
OFSTRUCT    ofSaveStruct;


/*
 *  IsWriteable() 
 *
 * Test if a clipboard format is writeable(i.e. if it makes sense to write it)
 * OWNERDRAW and others can't be written because we (CLIPBRD) will become the  
 * owner when the files are reopened.
 */

BOOL NEAR PASCAL IsWriteable(WORD Format)

{
  /* Are the PRIVATEFIRST and PRIVATELAST things right? */
  if ((Format >= CF_PRIVATEFIRST && Format <= CF_PRIVATELAST) || Format == CF_OWNERDISPLAY)
      return(FALSE);
  return(TRUE);
}


/*
 *  ReadClipboardFromFile()
 *
 * Read in a clipboard file and register all the formats in delayed mode.
 * to render things for real reopen the file specified by ofStruct.
 *
 * NOTE:
 *    This makes us the clipboard owner.
 *
 * Bug 14564:  Changed return value to a short integer noting why the
 * reading failed.
 * Return Value:  0  Success
 *                1  Improper format
 *                2  OpenClipboard failed
 */
#define READFILE_SUCCESS         0
#define READFILE_IMPROPERFORMAT  1
#define READFILE_OPENCLIPBRDFAIL 2

short NEAR PASCAL ReadClipboardFromFile(HWND hwnd,int fh)

{
register WORD    i;
FILEHEADER    FileHeader;
FORMATHEADER    FormatHeader;

    /* Read the File Header */
    _lread(fh, (LPSTR)&FileHeader, sizeof(FILEHEADER));
    
    /* Sanity check, make sure this is one of ours. */
#ifndef JAPAN
    if (FileHeader.magic != CLP_ID || FileHeader.FormatCount > 100)
        return(READFILE_IMPROPERFORMAT);
#else
    if (FileHeader.magic != CLP_ID || FileHeader.FormatCount > 100)
	{
	char szOutMessage[BUFFERLEN];
	char szCapBuffer[SMALLBUFFERLEN];

	LoadString(hInst, IDS_NAME, szCapBuffer, SMALLBUFFERLEN);
	LoadString(hInst, IDS_ENOTVALIDFILE, szOutMessage, BUFFERLEN);
	MessageBox(hwnd, szOutMessage,szCapBuffer, MB_OK | MB_ICONEXCLAMATION);
        return(READFILE_IMPROPERFORMAT);
	}
#endif

    /* We become the clipboard owner here! */
    if (!OpenClipboard(hwnd))
        return(READFILE_OPENCLIPBRDFAIL);

    EmptyClipboard();

    for (i=0; i < FileHeader.FormatCount; i++)
        {
        _lread(fh, (LPSTR)&FormatHeader, sizeof(FormatHeader));

        if (PRIVATE_FORMAT(FormatHeader.FormatID))
            FormatHeader.FormatID = RegisterClipboardFormat(FormatHeader.Name);

        /* Delayed Render. */
        SetClipboardData(FormatHeader.FormatID, NULL);
        }

    /* Now, clipbrd viewer has something to render */
    if (FileHeader.FormatCount > 0)
        fAnythingToRender = TRUE;

    CloseClipboard();
    return(READFILE_SUCCESS);
}


/*
 *  OpenClipboardFile() 
 */

void NEAR PASCAL OpenClipboardFile(HWND hwnd)

{
int     fh;
char	szFileName[128] = "";

    OFN.lpstrTitle = szOpenCaption;
    OFN.lpstrFile  = szFileName;
     /* Added OFN_FILEMUSTEXIST.  4 March 1991   clarkc   */
    OFN.Flags	   = OFN_FILEMUSTEXIST;

     /* All long pointers should be defined immediately before the call.
      * L.Raman - 2/12/91
      */
    OFN.lpstrDefExt	  = (LPSTR)szDefExt;
    OFN.lpstrFilter	  = (LPSTR)szFilterSpec;
    OFN.lpstrCustomFilter = (LPSTR)szCustFilterSpec;

    LockData(0);
    fh = GetOpenFileName ((LPOPENFILENAME) &OFN);
    UnlockData(0);
    if (fh)
      {
	fh = OpenFile ((LPSTR)szFileName,
		       (LPOFSTRUCT)&ofStruct,
		       OF_PROMPT+OF_CANCEL);
	if (fh > 0)
          {
            short nReadError;

            if (ClearClipboard(hwnd))
              {
                if (nReadError = ReadClipboardFromFile(hwnd, fh))
                  {
                    char szErr[256];

                    LoadString (hInst, IDS_READERR + nReadError, szErr, 256);
                    MessageBox(hwnd,szErr,szAppName,MB_OK | MB_ICONEXCLAMATION);
                  }
              }
	    _lclose(fh);
          }
      }

    /* On GetOpenFileName failure CommDlgExtendedError will return a value.*/
    if(CommDlgExtendedError())
    	MemErrorMessage();	
}


/*
 *  AddExt(szStr) - Append ".CLP" to szStr if needed. 
 */

int NEAR PASCAL AddExt(register PSTR szStr)

{
int        ch;
register PSTR pStr;

    pStr = szStr + lstrlen(szStr);

    while ((ch = *pStr) != '.' && ch != '\\' && ch != ':' && pStr > szStr)
	pStr = (PSTR)(WORD)(DWORD)AnsiPrev(szStr, pStr);

    if (*pStr != '.')
        lstrcat(szStr, szFileSpecifier + 1);

    return(TRUE);
}


/*
 *  WriteFormatBlock() -
 */

DWORD NEAR PASCAL WriteFormatBlock(int fh,DWORD offset,DWORD DataOffset,
                                    DWORD DataLen,WORD Format,LPSTR szName)
{
FORMATHEADER    FormatHeader;

    FormatHeader.FormatID = Format;
    FormatHeader.DataLen = DataLen;
    FormatHeader.DataOffset = DataOffset;
    lstrcpy(FormatHeader.Name, szName);
    _llseek(fh, offset, 0);
    return(_lwrite(fh, (LPSTR)&FormatHeader, sizeof(FORMATHEADER)));
}


/*
 *  lread() - Good ol' _lread that will handle >64k
 */

#define MAXREAD   ((LONG)  (60L * 1024L))

DWORD FAR PASCAL lread(int hFile,void FAR *pBuffer,DWORD dwBytes)

{
BYTE    huge *hpBuffer = pBuffer;
DWORD   dwByteCount = dwBytes;

    while (dwByteCount > MAXREAD)
        {
	if (_lread(hFile, hpBuffer, (WORD)MAXREAD) != MAXREAD)
            return(0);

        dwByteCount -= MAXREAD;
        hpBuffer += MAXREAD;
        }
    if (((DWORD) _lread(hFile, hpBuffer, (WORD)dwByteCount)) != dwByteCount)
        return(0);

    return(dwBytes);
}


/*
 *  lwrite() -  Good ol' _lwrite that will handle >64k
 */

DWORD FAR PASCAL lwrite(int hFile,void FAR *pBuffer,DWORD dwBytes)

{
DWORD   dwByteCount=dwBytes;
BYTE    huge *hpBuffer = pBuffer;

    while (dwByteCount > MAXREAD)
        {
	if (_lwrite(hFile, (LPSTR)hpBuffer, (WORD)MAXREAD) != MAXREAD)
            return(0);
        dwByteCount -= MAXREAD;
        hpBuffer += MAXREAD;
        }

    if (_lwrite(hFile, (LPSTR)hpBuffer, (WORD)dwByteCount) != (WORD)dwByteCount)
        return(0);

    return(dwBytes);
}


/*
 *  WriteDataBlock() -  
 *
 * Returns:
 *    # of bytes written to the output file
 *
 * NOTE: Write saves the name of a temp file in the clipboard for it's
 * own internal clipboard format.  This file goes aways when Write
 * (or windows?) shuts down.  Thus saving Write clipboards won't work
 * (should we special case hack this?)
 *
 */

DWORD NEAR PASCAL WriteDataBlock(register int hFile,DWORD offset,WORD Format)

{
WORD    wPalEntries;
LPSTR   lpData;
DWORD   dwSize;
BITMAP  bitmap;
HANDLE  hMF;
HANDLE  hBitmap;
HANDLE  hLogPalette;
register HANDLE hData;
LPLOGPALETTE    lpLogPalette;
LPMETAFILEPICT  lpMFP;

    if (!(hData = GetClipboardData(Format)))
        return(0);

    if(((DWORD) _llseek(hFile, offset, 0)) != offset)
        return(0);

    /* We have to special case a few common formats but most things
     * get handled in the default case.
     */
    switch (Format)
        {
        case CF_METAFILEPICT:
            if (!(lpMFP = (LPMETAFILEPICT)GlobalLock(hData))) /* get header */
                return(0);

            _lwrite(hFile, (LPSTR)lpMFP, sizeof(METAFILEPICT)); /* write header */

            hMF = lpMFP->hMF;

            GlobalUnlock(hData);            /* unlock the header */

            hData = GetMetaFileBits(hMF);   /* get the bits */

            dwSize = GlobalSize(hData);     /* and their size */

            if (!(lpData = GlobalLock(hData))) 
                return(0);

            dwSize = lwrite(hFile, lpData, dwSize); /* spit them out */

            GlobalUnlock(hData);                    

            if(dwSize)
                dwSize += sizeof(METAFILEPICT);     /* we wrote this much data */
            break;

        case CF_BITMAP:
            hBitmap = hData;

            GetObject(hBitmap, sizeof(BITMAP), (LPSTR) &bitmap);
            dwSize = (DWORD)bitmap.bmWidthBytes * bitmap.bmHeight * bitmap.bmPlanes;

            if (!(hData = GlobalAlloc(GHND, dwSize)))
                return(0);

            if (!(lpData = GlobalLock(hData)))
                {
                GlobalFree(hData);
                return(0);
                }

            GetBitmapBits(hBitmap, dwSize, lpData);

            _lwrite(hFile, (LPSTR) & bitmap, sizeof(BITMAP));
            dwSize = lwrite(hFile, lpData, dwSize);

            GlobalUnlock(hData);
            GlobalFree(hData);
            if(dwSize)
                dwSize += sizeof(BITMAP);
            break;

        case CF_PALETTE:
            /* Get the number of palette entries */
            GetObject(hData, sizeof(WORD), (LPSTR)&wPalEntries);

            /* Allocate enough place to build the LOGPALETTE struct */
            dwSize = (DWORD)(sizeof(LOGPALETTE) + (LONG)wPalEntries * sizeof(PALETTEENTRY));
            if (!(hLogPalette = GlobalAlloc(GMEM_ZEROINIT | GMEM_MOVEABLE, dwSize)))
                {
                dwSize = 0L;
                goto Palette_Error;
                }

            if (!(lpLogPalette = (LPLOGPALETTE)GlobalLock(hLogPalette)))
                {
                dwSize = 0L;
                goto Palette_Error;
                }

            lpLogPalette->palVersion = 0x300;      /* Windows 3.00 */
            lpLogPalette->palNumEntries = wPalEntries;

	    if (GetPaletteEntries(hData, 0, wPalEntries,
			  (LPPALETTEENTRY)(lpLogPalette->palPalEntry)) == 0)
                {
                dwSize = 0L;
                goto Palette_Error;
                }

            /* Write the LOGPALETTE structure onto disk */
            dwSize = lwrite(hFile, (LPSTR)lpLogPalette, dwSize);

Palette_Error:
            if (lpLogPalette)
                GlobalUnlock(hLogPalette);
            if (hLogPalette)
                GlobalFree(hLogPalette);
            break;

        default:
            dwSize = GlobalSize(hData);

            if (!(lpData = GlobalLock(hData)))
                return(0);

            dwSize = lwrite(hFile, lpData, dwSize);
            GlobalUnlock(hData);
            break;      
        }

    /* Return the number of bytes written. */
    return(dwSize);
}


/*
 *  SaveClipboardData() - Writes a clipboard file.
 *
 * In:
 *    hwnd        handle of wnd that becomes the clipboard owner
 *    szFileName  file handle to read from
 *
 * NOTE:
 *    When done we call ReadClipboardFromFile(). this makes us the
 *    clipboard owner.
 */

BOOL NEAR PASCAL SaveClipboardData(HWND    hwnd,LPSTR szFileName)

{
register int    fh;
register WORD Format;
DWORD     HeaderPos;
DWORD     DataPos;
DWORD     datasize;
BOOL      fComplain;
HCURSOR   hCursor;
FILEHEADER FileHeader;
char      szComplaint[BUFFERLEN];
char      szName[CCHFMTNAMEMAX];
WORD      wHeaderSize;

    /* First open the clipboard */
    if (!OpenClipboard(hwndMain))
        return(FALSE);

    /* Open the file */
    if ((fh = OpenFile(szFileName, &ofSaveStruct, OF_CREATE | OF_READ | OF_WRITE)) <= 0)
        {
        CloseClipboard();
        return(FALSE);
        }

    /* Fill out the file header structure */
    FileHeader.magic = CLP_ID;          /* magic number to tag our files */
    FileHeader.FormatCount = 0;          /* dummy for now */

    /* Update HeaderPos and DataPos */
    HeaderPos = sizeof(FILEHEADER);

    /* This is the maximum number of formats that will be written.  Potentially
     * some may fail and some space will be wasted.
     */
    DataPos = HeaderPos + (sizeof(FORMATHEADER) * CountClipboardFormats());

    /* Now loop throught the data, one format at a time, and write out the data. */
    fComplain = FALSE;

    LoadString(hInst, IDS_FMTNOTSAV, szComplaint, BUFFERLEN);

    hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
    ShowCursor(TRUE);

    /* Enumerate all formats */
    Format = NULL;
    while (Format = EnumClipboardFormats(Format))
        {
        if (IsWriteable(Format))
            {
            GetClipboardName(Format, szName, sizeof(szName));

            if (datasize = WriteDataBlock(fh, DataPos, Format))
                {
                /* Create a Format header and write it to the file */
                if((wHeaderSize = (WORD)WriteFormatBlock(fh, HeaderPos, DataPos, datasize, Format, (LPSTR)szName)) < sizeof(FORMATHEADER))
                    {
                    fComplain = TRUE;
                    break;
                    }
                HeaderPos += wHeaderSize;

                /* Update the data pos for the next block */
                DataPos += datasize;

                FileHeader.FormatCount++;       /* this format has been written */
                }
            else
                {
                fComplain = TRUE;
                break;
                }
            }
        }

    ShowCursor(FALSE);
    SetCursor(hCursor);

    if (fComplain)
        {
#ifdef JAPAN
	/* Use Japanese message for caption instead of app name */
	MessageBox(hwnd, szComplaint, szCaptionName, MB_OK | MB_ICONEXCLAMATION);
#else
        MessageBox(hwnd, szComplaint, szAppName, MB_OK | MB_ICONEXCLAMATION);
#endif
        CloseClipboard();
        _lclose(fh);
        return(FALSE);
        }

    CloseClipboard();      /* we are done looking at this */

    _llseek(fh, 0L, 0);     /* move back to the start of file */

    /* Write the File Header with the correct number of formats written */
    _lwrite(fh, (LPSTR) & FileHeader, sizeof(FILEHEADER));

    /* Now we open the clipboard and become the owner.  this places
     * all the things we just saved in the clipboard (and throws out
     * those things we didn't save)
     */
    _llseek(fh, 0L, 0);

    /* ofStruct will be used for reopening the file */
    ofStruct = ofSaveStruct;

    ReadClipboardFromFile(hwndMain, fh);

    _lclose(fh);

    return(TRUE);
}

/*
 *  SaveClipboardToFile() -
 */

void NEAR PASCAL SaveClipboardToFile(HWND hwnd)

{
    char   szNewName[PATHMAX] = "";
    int    hFile;
    OFSTRUCT os;

    OFN.lpstrTitle = szSaveCaption;
    OFN.lpstrFile  = szNewName;
    OFN.Flags	  = OFN_HIDEREADONLY | OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOREADONLYRETURN;

     /* All long pointers should be defined immediately before the call.
      */
    OFN.lpstrDefExt	  = (LPSTR)szDefExt;
    OFN.lpstrFilter	  = (LPSTR)szFilterSpec;
    OFN.lpstrCustomFilter = (LPSTR)szCustFilterSpec;

    LockData(0);
    hFile = GetSaveFileName ((LPOPENFILENAME) &OFN);
    UnlockData(0);
    if (hFile){
	if ((hFile = _lopen(szNewName, READ)) >= 0){
	    _lclose(hFile);

	    /* The file already exists and the user wants to
	     * overwrite! Now, we have to check whether this
	     * file is the most recently saved clip file;
	     * If so, it will be used for delayed rendering; So,
	     * before we overwrite this file we must read all data
	     * from it thro RENDERALLFORMATS;
	     * Fix for Bug #5602 --SANKAR-- 10-16-89
	     */

	    if (lstrcmp(szNewName, ofStruct.szPathName) == 0)
	       SendMessage(hwndMain, WM_RENDERALLFORMATS, 0, 0L);
	}

	if (!SaveClipboardData(hwnd, (LPSTR)szNewName)){
	    /* If Failure, Delete the incomplete file */
	    OpenFile(szNewName, &os, OF_DELETE);
	}
    }
}
