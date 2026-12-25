
/* lfn.c -
 *
 *  This file contains code that combines winnet long filename API's and
 *  the DOS INT 21h API's into a single interface.  Thus, other parts of
 *  Winfile call a single piece of code with no worries about the
 *  underlying interface.
 */
#include "winfile.h"
#include "lfn.h"			    // lfn includes
#include "dosfunc.h"
#include "winnet.h"
#include "wfcopy.h"

#ifdef LFN

#define CDRIVEMAX	26

#define BUFSIZE 	2048		    // ff/fn buffer size

#define MAXFILES	1024


/* this is the internal buffer maintained for ff/fn operations
 */
typedef struct _find
  {
    HANDLE hDir;		    // search handle
    WORD cbBuffer;		    // buffer size
    WORD nEntriesLeft;		    // remaining entries
    WORD ibEntry;		    // offset of next entry to return
    FILEFINDBUF2 rgFindBuf[1];	    // array of find entries
  } FIND, FAR * LPFIND;

/* this is the declaration for the copy callback function
 */
typedef BOOL (FAR PASCAL *PQUERYPROC)( void );

/* this structure contains an array of drives types (ie, unknown, FAT, LFN)
 * and a pointer to each of the driver functions.  It is declared this way
 * in order to get function prototypes.
 */
typedef struct _lfninfo
  {
    HANDLE hDriver;
    int rgVolType[CDRIVEMAX];
    FARPROC lpfnQueryAbort;
    WORD (FAR PASCAL *lpFindFirst)(LPSTR,WORD,LPINT,LPINT,WORD,PFILEFINDBUF2);
    WORD (FAR PASCAL *lpFindNext)(HANDLE,LPINT,WORD,PFILEFINDBUF2);
    WORD (FAR PASCAL *lpFindClose)(HANDLE);
    WORD (FAR PASCAL *lpGetAttribute)(LPSTR,LPINT);
    WORD (FAR PASCAL *lpSetAttribute)(LPSTR,WORD);
    WORD (FAR PASCAL *lpCopy)(LPSTR,LPSTR,PQUERYPROC);
    WORD (FAR PASCAL *lpMove)(LPSTR,LPSTR);
    WORD (FAR PASCAL *lpDelete)(LPSTR);
    WORD (FAR PASCAL *lpMKDir)(LPSTR);
    WORD (FAR PASCAL *lpRMDir)(LPSTR);
    WORD (FAR PASCAL *lpGetVolumeLabel)(WORD,LPSTR);
    WORD (FAR PASCAL *lpSetVolumeLabel)(WORD,LPSTR);
    WORD (FAR PASCAL *lpParse)(LPSTR,LPSTR,LPSTR);
    WORD (FAR PASCAL *lpVolumeType)(WORD,LPINT);
  } LFNINFO, NEAR * PLFNINFO;

/* pointer to lfn information, so we don't take up a lot of space on a
 * nonlfn system
 */
PLFNINFO pLFN = NULL;

/* IsFAT -
 *
 *  This function looks at a filename and determines whether it is on a
 *  FAT or LFN volume.	If it is on a FAT volume we will call normal DOS
 *  API's.
 */
BOOL NEAR PASCAL IsFAT(LPSTR lpName)
{
    WORD iDrive;
    char ch;

    /* if no LFN support is loaded, use DOS for everything
     */
    if (!pLFN)
	return TRUE;

    /* figure out the drive letter
     * Note this works for DBCS 'cause a drive letter is always a SBC
     */

    ch = lpName[0];

    if ( ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))
	&& (lpName[1] == ':') )
      {
	iDrive = (ch - 'A') & 31;
      }
    else
      {
	DEBUGF(("IsFAT(%s) -- assuming relative path\r\n",(LPSTR)lpName));
	return TRUE;
      }

    /* don't call volumetype more than we have to because it can result in
     * a network call.	so if we haven't called volumetype on this drive,
     * call it and keep the drive type, else just return the same drive
     * type we did last time.
     */
    if (pLFN->rgVolType[iDrive] == -1)
      {
      	 WORD ret;

	 ret = (*pLFN->lpVolumeType)(iDrive + 1, &(pLFN->rgVolType[iDrive]));

	 //DEBUGF(("GetVolumeType(%s) -> %4.4X (%d)\r\n",(LPSTR)lpName,
	 //				  ret, pLFN->rgVolType[iDrive]));
	 
	 if (ret != LFN_ERROR_SUCCESS)
	 	pLFN->rgVolType[iDrive] = 0;
      }

    return (!pLFN->rgVolType[iDrive]);
}

/* WFFindNext -
 *
 * returns:
 *	0 for success
 *	the DOS error code for failure
 *
 *  Performs a single file FindNext operation.
 */
WORD FAR PASCAL WFFindNext(LPLFNDTA lpFind)
{
    HANDLE h;
    LPFIND lpBuf;
    WORD err;
    PFILEFINDBUF2 lpFFB2;

    if (lpFind->fLong)
      {
	/* this is a LFN find structure
	 * get the find buffer
	 */
	h = lpFind->hMem;
	lpBuf = (LPFIND)GlobalLock(h);

	/* if we've returned all the entries in the buffer, perform the
	 * find next operation and get another sequence of find buffers
	 */
	if (!lpBuf->nEntriesLeft)
	  {
	    //DEBUGF(("Must call FindNext...  \r\n"));
	    lpBuf->nEntriesLeft = MAXFILES;
	    lpBuf->ibEntry = 0;
	    err = (*pLFN->lpFindNext)(lpBuf->hDir,
				      &lpBuf->nEntriesLeft,
				      lpBuf->cbBuffer,
				      lpBuf->rgFindBuf);
	    if (err != LFN_ERROR_SUCCESS)
	      {
		DEBUGF(("WFFindNext most heinous: returned %d\r\n",err));
ErrOut:
		GlobalUnlock(h);
		return err;
	      }
	  }

	/* Return FNF if there are any errors
	 */
	err = DE_FILENOTFOUND;

	if (lpBuf->nEntriesLeft == 0)
	  {
	    DEBUGF(("WFFindNext: nEntriesLeft is bogusly zero!\r\n"));
	    goto ErrOut;
	  }

	if (lpBuf->nEntriesLeft > MAXFILES)
	  {
	    DEBUGF(("WFFindNext: nEntriesLeft is bogusly %d!\r\n", lpBuf->nEntriesLeft));
	    goto ErrOut;
	  }

	/* get the next entry in the buffer
	 */
	lpBuf->nEntriesLeft--;
	lpFFB2 = (PFILEFINDBUF2)((LPSTR)lpBuf->rgFindBuf + lpBuf->ibEntry);
	lpBuf->ibEntry += sizeof(FILEFINDBUF2) + lpFFB2->cchName;

	/* copy the interesting fields
	 */
	lpFind->Time = lpFFB2->ftimeLastWrite;
	lpFind->Date = lpFFB2->fdateLastWrite;
	lpFind->Length = lpFFB2->cbFile;
	lpFind->Attrib = (BYTE)lpFFB2->attr;
	lstrcpy(lpFind->szName,lpFFB2->achName);

	//DEBUGF(("returning the most excellent file '%s' from buffer\r\n",lpFind->szName));

	GlobalUnlock(h);
	return 0;
      }
    else
      {
	/* fat: just call dos
	 */
	return DosFindNext((LPDOSDTA)&(lpFind->rgbReserved));
      }
}

/* WFFindFirst -
 *
 * returns:
 *	0 for success
 *	the DOS error code for failure
 *
 *  Performs the FindFirst operation.
 */

WORD FAR PASCAL WFFindFirst(LPLFNDTA lpFind, LPSTR lpName, WORD attr)
{
    LPFIND lpBuf;
    HANDLE h;
    WORD err;

    if (IsFAT(lpName))
      {
	/* if its fat, remember that fact and call DOS for ff
	 */
	lpFind->fLong = FALSE;
	return DosFindFirst((LPDOSDTA)&(lpFind->rgbReserved),lpName,attr);
      }
    else
      {

	//DEBUGF(("LFNFindFirst(%s)\r\n",lpName));

	/* long name
	 */
	lpFind->fLong = TRUE;
	lpFind->hMem = NULL;

	/* alloc a buffer
	 */
	/* FIX31:
	 * at some point, we should change this to step down to a
	 * smaller size if we don't get this much memory.
	 */
	h = GlobalAlloc(GHND,sizeof(FIND)+BUFSIZE);
	if (!h)
	  {
	    DEBUGF(("Most heinous failure to allocate a buffer!\r\n"));
	    return FALSE;
	  }

	lpBuf = (LPFIND)GlobalLock(h);

	/* perform the find first
	 */
	lpBuf->cbBuffer = BUFSIZE;
	lpBuf->ibEntry = 0;
	lpBuf->nEntriesLeft = MAXFILES;
	err = (*pLFN->lpFindFirst)(lpName,attr,
				   &lpBuf->nEntriesLeft,
				   &lpBuf->hDir,
				   lpBuf->cbBuffer,
				   lpBuf->rgFindBuf);

	GlobalUnlock(h);

	if (err)
	  {
	    DEBUGF(("WFFindFirst returned %d\r\n",err));
	    GlobalFree(h);
	    return err;
	  }

	// I thought the reserved stuff whas reserved?

	lpFind->hMem = h;

	/* calling find next will snarf the first entry out of this sucker
	 */
	return WFFindNext(lpFind);
      }
}

/* WFFindClose -
 *
 *  performs the find close operation
 */
WORD FAR PASCAL WFFindClose(LPLFNDTA lpFind)
{
    LPFIND lpBuf;
    HANDLE hDir;
    WORD err;

    if (lpFind->fLong && lpFind->hMem)
      {
	/* Get the handle of the find struct
	 */
        // Stop C6 from optimising out hDir and using lpBuf->hDir as the
        // param to FindClose. It doesn't know that lpBuf is invalidated 
        // by the GlobalFree. We stop the optimisation by moving lpBuf out
        // of the scope of the FindClose call.
          {
	    lpBuf = (LPFIND)GlobalLock(lpFind->hMem);
            // Don't GP if the lock fails.
	    if (!lpBuf)
                return FALSE;
            
            hDir = lpBuf->hDir;
	    GlobalUnlock(lpFind->hMem);
	    GlobalFree(lpFind->hMem);
	    lpFind->hMem = NULL;
          }
	/* perform the lfn find close operation
	*/
	err = (*pLFN->lpFindClose)(hDir);
	if (err)
	  {
	    DEBUGF(("Error return (%d) from FindClose\r\n",err));
	    return FALSE;
	  }
      }

    return TRUE;
}

/* WFMKDir
 *
 *  Creates directories
 */
WORD FAR PASCAL WFMKDir(PSTR pszDir)
{
    WORD wRet;

    if (IsFAT(pszDir))
	return MKDir(pszDir);
    else
      {
	wRet = (*pLFN->lpMKDir)(pszDir);
	if (!wRet)
	    ChangeFileSystem(FSC_MKDIR,pszDir,NULL);
	return wRet;
      }
}

/* WFRMDir
 *
 *  Deletes directories
 */
WORD FAR PASCAL WFRMDir(PSTR pszDir)
{
    WORD wRet;

    if (IsFAT(pszDir))
	return RMDir(pszDir);
    else
      {
	wRet = (*pLFN->lpRMDir)(pszDir);
	if (!wRet)
	    ChangeFileSystem(FSC_RMDIR,pszDir,NULL);
	return wRet;
      }
}

/* WFRemove
 *
 *  Deletes files
 */
WORD FAR PASCAL WFRemove(PSTR pszFile)
{
    WORD wRet;

    if (IsFAT(pszFile))
	return FileRemove(pszFile);
    else
      {
	DEBUGF(("WFRemove(%s)\r\n",(LPSTR)pszFile));
	wRet = (*pLFN->lpDelete)(pszFile);
	if (!wRet)
	    ChangeFileSystem(FSC_DELETE,pszFile,NULL);
	return wRet;
      }
}

/* WFMove
 *
 *  Moves files on a volume
 */
WORD FAR PASCAL WFMove(PSTR pszFrom, PSTR pszTo)
{
    WORD wRet;

    DEBUGF(("WFMove(%s,%s)\r\n",(LPSTR)pszFrom,(LPSTR)pszTo));

    /* they must be on the same volume
     */
    if (IsFAT(pszFrom))
      {
	return FileMove(pszFrom,pszTo);
      }
    else
      {
	wRet = (*pLFN->lpMove)(pszFrom,pszTo);
	if (!wRet)
	  {
	    ChangeFileSystem(FSC_RENAME,pszFrom,pszTo);
	  }
	return wRet;
      }
}

/* WFCopy
 *
 *  Copies files
 */
WORD FAR PASCAL WFCopy(PSTR pszFrom, PSTR pszTo)
{
    WORD wRet;

    // DEBUGF(("WFCopy(%s,%s)\r\n",(LPSTR)pszFrom,(LPSTR)pszTo));

    /* they could be on different volumes
     */
    if (IsFAT(pszFrom) && IsFAT(pszTo))
      {
	return FileCopy(pszFrom,pszTo);
      }
    else
      {
	Notify(hdlgProgress, IDS_COPYINGMSG, pszFrom, pszTo);

	wRet = (*pLFN->lpCopy)(pszFrom,pszTo,pLFN->lpfnQueryAbort);
	DEBUGF(("Copy returns %d\r\n",wRet));

	if (!wRet)
	    ChangeFileSystem(FSC_CREATE,pszTo,NULL);

	return wRet;
      }
}

/* WFSetAttr
 *
 *  Sets the attributes of a file
 */
WORD FAR PASCAL WFSetAttr(PSTR pszFile, WORD wAttr)
{
    WORD wRet;

    if (IsFAT(pszFile))
      {
	return SetFileAttributes(pszFile,wAttr);
      }
    else
      {
	DEBUGF(("LFNSetAttr(%s,0x%4.4X)\r\n",pszFile,wAttr));
	wRet = (*pLFN->lpSetAttribute)(pszFile,wAttr);
	if (!wRet)
	    ChangeFileSystem(FSC_ATTRIBUTES,pszFile,NULL);
	return wRet;
      }
}

/* WFGetAttr
 *
 *  Get the attributes of a file
 */
WORD FAR PASCAL WFGetAttr(PSTR pszFile)
{
    if (IsFAT(pszFile))
      {
	return GetFileAttributes(pszFile);
      }
    else
      {
	WORD wAttr;
	WORD wErr;

	wErr = (*pLFN->lpGetAttribute)(pszFile,&wAttr);
	if (wErr)
	    return wErr | 0x8000;
	else
	    return wAttr;
      }
}

/* WFIsDir
 *
 *  Determines if the specified path is a directory
 */
BOOL FAR PASCAL WFIsDir(PSTR pszDir)
{
    WORD attr = WFGetAttr(pszDir);

    if (attr & 0x8000)
	return FALSE;

    if (attr & 0x0010)
	return TRUE;

    return FALSE;
}

/* LFNQueryAbort -
 *
 *  wraps around WFQueryAbort and is exported/makeprocinstanced
 */

BOOL FAR PASCAL LFNQueryAbort( void )
{
    return WFQueryAbort();
}

/* LFNInit -
 *
 *  Initializes stuff for LFN access
 */

void FAR PASCAL LFNInit()
{
    int i;

    /* find out if long names are supported.
     */
    if (!(WNetGetCaps(WNNC_ADMIN) & WNNC_ADM_LongNames))
    	return;

    // winfile.ini [settings] LongFileNames=1 (0 is default) switch
    // to turn on long file names on LFN nets

    if (GetPrivateProfileInt(szSettings, "LongFileNames", 0, szTheINIFile) == 0)
        return;

    /* get the buffer
     */
    pLFN = (PLFNINFO)LocalAlloc(LPTR,sizeof(LFNINFO));
    if (!pLFN)
	return;

    /* get the handle to the driver
     */
    if (!(pLFN->hDriver = WNetGetCaps(0xFFFF)))
      {
	LocalFree((HANDLE)pLFN);
	pLFN = NULL;
	return;
      }

    /* set all the volume types to unknown
     */
    for (i = 0; i < CDRIVEMAX; i++)
      {
	pLFN->rgVolType[i] = -1;
      }

    /* get all the function pointers.  WNNC_ADM_LongNames implies that
     * all of these functions are supported by the net driver
     */
    pLFN->lpFindFirst = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(100));
    pLFN->lpFindNext = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(101));
    pLFN->lpFindClose = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(102));
    pLFN->lpGetAttribute = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(103));
    pLFN->lpSetAttribute = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(104));
    pLFN->lpCopy = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(105));
    pLFN->lpMove = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(106));
    pLFN->lpDelete = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(107));
    pLFN->lpMKDir = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(108));
    pLFN->lpRMDir = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(109));
    pLFN->lpGetVolumeLabel = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(110));
    pLFN->lpSetVolumeLabel = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(111));
    pLFN->lpParse = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(112));
    pLFN->lpVolumeType = GetProcAddress(pLFN->hDriver, MAKEINTRESOURCE(113));

    pLFN->lpfnQueryAbort = MakeProcInstance(LFNQueryAbort,hAppInstance);
}

/* GetNameType -
 *
 *  Shell around LFNParse.  Classifies name.
 *
 *  NOTE: this should work on unqualified names.  currently this isn't
 *        very useful.
 */
WORD FAR PASCAL GetNameType(LPSTR lpName)
{
    if (IsFAT(lpName))
	/* if its on a fat volume, its gotta be 8.3
	 */
	return FILE_83_CI;
    else
	/* let the net zoids figure it out
	 */
	return (*pLFN->lpParse)(lpName,NULL,NULL);
}

BOOL FAR PASCAL IsLFNDrive(WORD wDrive)
{
    char sz[3];

    sz[0] = (char)(wDrive + 'A');
    sz[1] = ':';
    sz[2] = 0;
    return !IsFAT(sz);
}

BOOL FAR PASCAL IsLFN(PSTR pName)
{
    if (!pLFN)
	return FALSE;

    return (*pLFN->lpParse)((LPSTR)pName,NULL,NULL) == FILE_LONG;
}

BOOL FAR PASCAL LFNMergePath(PSTR pszTo, PSTR pszFrom)
{
    char szT[MAXPATHLEN];

    if (IsFAT(pszTo))
	return FALSE;

    (*pLFN->lpParse)(pszTo,pszFrom,szT);
    lstrcpy(pszTo,szT);
    return TRUE;
}

/* InvalidateVolTypes -
 *
 *  This function sets all drive types to unknown.  It should be called
 *  whenever the drive list is refreshed.
 */

void FAR PASCAL InvalidateVolTypes( void )
{
    int i;

    if (!pLFN)
	return;

    for (i = 0; i < CDRIVEMAX; i++)
	pLFN->rgVolType[i] = -1;
}

#else

BOOL FAR PASCAL LFNQueryAbort(void)
{
    return FALSE;
}

#endif
