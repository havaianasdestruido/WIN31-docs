/****************************************************************************/
/*									    */
/*  WFUTIL.C -								    */
/*									    */
/*	Windows File System String Utility Functions			    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "lfn.h"
#include <shellapi.h>
#include <winnet.h>

int rgiDriveType[26];
PSTR CurDirCache[26];

// cache GetDriveType calls for speed

int NEAR PASCAL DriveType(int iDrive)
{
    if (rgiDriveType[iDrive] != -1)
        return rgiDriveType[iDrive];

    return rgiDriveType[iDrive] = GetDriveType(iDrive);
}

void NEAR PASCAL InvalidateDriveType()
{
    int i;

    for (i = 0; i < 26; i++)
        rgiDriveType[i] = -1;
}

// iDrive	zero based drive number (0 = A, 1 = B)
// returns:
//	TRUE	we have it saved pszPath gets path
//	FALSE	we don't have it saved

BOOL FAR PASCAL GetSavedDirectory(int iDrive, PSTR pszPath)
{

    if (CurDirCache[iDrive]) {
    	lstrcpy(pszPath, CurDirCache[iDrive]);
	return TRUE;
    } else
        return FALSE;
}

void FAR PASCAL SaveDirectory(PSTR pszPath)
{
    int i;

    i = DRIVEID(pszPath);

    if (CurDirCache[i])
        LocalFree((HANDLE)CurDirCache[i]);

    CurDirCache[i] = (PSTR)LocalAlloc(LPTR, lstrlen(pszPath)+1);

    if (CurDirCache[i])
        lstrcpy(CurDirCache[i], pszPath);
}

/*
 *  GetSelectedDrive() -
 *
 *  Get the selected drive from the currently active window
 *
 *  should be in wfutil.c
 */

int FAR PASCAL GetSelectedDrive()
{
    HWND hwnd;

    hwnd = (HWND)SendMessage(hwndMDIClient,WM_MDIGETACTIVE,0,0L);
    return (int)SendMessage(hwnd,FS_GETDRIVE,0,0L) - 'A';
}

/*
 *  GetSelectedDirectory() -
 *
 *  Gets the directory selected for the drive. uses the windows
 *  z-order to give precidence to windows higher in the order.
 *
 *  works like GetCurrentDirectory() except it looks through
 *  the window list for directories first (and returns ANSI)
 *
 *  returns:
 *	lpDir	ANSI string of current dir
 */

void FAR PASCAL GetSelectedDirectory(WORD iDrive, PSTR pszDir)
{
    HWND hwnd;
    WORD iDriveT;

    if (iDrive) {
	for (hwnd = GetWindow(hwndMDIClient,GW_CHILD);
	     hwnd;
	     hwnd = GetWindow(hwnd,GW_HWNDNEXT)) {
	    iDriveT = (WORD)SendMessage(hwnd,FS_GETDRIVE,0,0L);
	    if (iDrive == iDriveT - 'A' + 1)
		goto hwndfound;
	}
	if (!GetSavedDirectory(iDrive - 1, pszDir)) {
	    GetCurrentDirectory(iDrive,pszDir);
	    OemToAnsi(pszDir,pszDir);
	}
	return;
    } else
	hwnd = (HWND)SendMessage(hwndMDIClient,WM_MDIGETACTIVE,0,0L);

hwndfound:
    SendMessage(hwnd,FS_GETDIRECTORY,MAXPATHLEN,(LONG)(LPSTR)pszDir);

    StripBackslash(pszDir);
}


/* Returns the number of drives in AX */

int FAR PASCAL SetCurrentDrive(int Drive)
{
	_asm {
	    mov     dx,Drive
	    mov     ah,0Eh
	    int	    21h
	    sub     ah,ah		; Zero out AH
	}
	if (0) return 0;	// remove warning, optimized out
}

int FAR PASCAL SetCurrentDirectory(LPSTR lpDirName)
{
	if (lpDirName[1] == ':') {
	    SetCurrentDrive(DRIVEID(lpDirName));
	    lpDirName += 2;	// get rid of X:
	}
	
	_asm {
	    push    ds
	    lds     dx,lpDirName	; DS:DI = lpDirName
	    mov     ah,3Bh
	    int	    21h
	    pop     ds
	    jc	    SCDExit		; Skip on error
	    xor     ax,ax		; Return FALSE if successful
SCDExit:
	}

	if (0) return 0;	// remove warning, optimized out
}


int FAR PASCAL GetCurrentDrive()
{
	_asm {
	    mov     ah,19h
	    int	    21h
	    sub     ah,ah		; Zero out AH
	}
	if (0) return 0;	// remove warning, optimized out
}


/*
 *
 * in:
 *     iDrive	0 = dir for current drive
 *		1 = A:
 *		2 = B:
 * out:
 *
 *     lpDest	gets fully qualified path
 *
 */

int FAR PASCAL GetCurrentDirectory(int iDrive, LPSTR lpDest)
{
	if (!iDrive)
	    iDrive = GetCurrentDrive() + 1;

	*lpDest++ = (char)(iDrive + '@');
	*lpDest++ = ':';
	*lpDest++ = '\\';
	*lpDest = 0;

	_asm {
	    push    ds
	    lds	    si,lpDest
	    mov	    dx,iDrive
	    mov     ah,47h
	    int	    21h
	    pop     ds			; Restore DS
	    jc	    GCDExit		; Skip if error
	    xor     ax,ax		; Return FALSE if no error
GCDExit:
	}
	if (0) return 0;	// remove warning, optimized out
}



// avoid confusion in DOSs upper case mapping by converting to
// upper case before passing down to dos

void FAR PASCAL FixAnsiPathForDos(PSTR szPath)
{
#ifdef LFN
      if (GetNameType(szPath) == FILE_83_CI)
#endif
	      	AnsiUpper(szPath);

      AnsiToOem(szPath, szPath);
}

// refresh a MDI child window (works for any type of mdi child)

void FAR PASCAL RefreshWindow(HWND hwndActive)
{
	  HWND hwndTree, hwndDir;
	  DWORD lParam;
	  char szDir[MAXPATHLEN];
	  int iDrive;

          cDrives = UpdateDriveList();	// updates rgiDrive[]
	  InitDriveBitmaps();

	  // make sure the thing is still there (floppy drive, net drive)

	  iDrive = (int)GetWindowWord(hwndActive, GWW_TYPE);
	  if ((iDrive >= 0) && !CheckDrive(hwndActive, iDrive))
	  	return;

	  // update the dir part first so tree can steal later

	  if (hwndDir = HasDirWindow(hwndActive))
	      SendMessage(hwndDir, FS_CHANGEDISPLAY, CD_PATH, 0L);

	  if (hwndTree = HasTreeWindow(hwndActive)) {
	      // remember the current directory
	      SendMessage(hwndActive, FS_GETDIRECTORY, sizeof(szDir), (LONG)(LPSTR)szDir);

	      // update the drives windows
	      SendMessage(hwndActive, FS_CHANGEDRIVES, 0, 0L);

	      if (IsValidDisk(szDir[0] - 'A'))
	      	lParam = MAKELONG((PSTR)szDir, TRUE);
	      else
	        lParam = MAKELONG(0, TRUE);

	      // update the tree
	      SendMessage(hwndTree, TC_SETDRIVE, FALSE, lParam);
	  }

	  if (hwndActive == hwndSearch)
	      SendMessage(hwndActive, FS_CHANGEDISPLAY, CD_PATH, 0L);
}


void far pascal CheckEscapes(PSTR szFile)
{
    char szT[MAXPATHLEN];
    char *p, *pT;

#ifdef DBCS
    for (p = szFile; *p; p = (PSTR)LOWORD(AnsiNext(p)))
#else
    for (p = szFile; *p; p++)
#endif
      {
	switch (*p)
	  {
	    case ' ':
	    case ',':
	    case ';':
	    case '^':
	    case '"':
	      {
		// this path contains an annoying character
		lstrcpy(szT,szFile);
		p = szFile;
		*p++ = '"';
		for (pT = szT; *pT; )
		  {
		    if (*pT == '^' || *pT == '"')
			*p++ = '^';
#ifdef DBCS
		    if (IsDBCSLeadByte(*p++ = *pT++))
#endif
			*p++ = *pT++;
		  }
		*p++ = '"';
		*p = 0;
		return;
	      }
	  }
      }
}

HWND FAR PASCAL GetRealParent(HWND hwnd)
{
	// run up the parent chain until you find a hwnd 
	// that doesn't have WS_CHILD set

	while (GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD)
		hwnd = GetWindowWord(hwnd, GWW_HWNDPARENT);

	return hwnd;
}

void FAR PASCAL WFHelp(HWND hwnd)
{
	if (!WinHelp(hwnd, szWinfileHelp, HELP_CONTEXT, dwContext)) {
                MyMessageBox(hwnd, IDS_WINFILE, IDS_WINHELPERR, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
        }
                
}

// atoi with decimal comma seperators
//

PSTR FAR PASCAL AddCommas(PSTR szBuf, DWORD dw)
{
	char szTemp[40];
	PSTR pTemp;
	int count, len;
	PSTR p;

	len = wsprintf(szTemp, "%ld", dw);

	pTemp = szTemp + len - 1;

	p = szBuf + len + ((len - 1) / 3);

	*p-- = NULL;	// null terimnate the string we are building

	count = 1;
	while (pTemp >= szTemp) {
		*p-- = *pTemp--;
		if (count == 3) {
			count = 1;
			if (p > szBuf)
				*p-- = szComma[0];
		} else
			count++;
	}

	return szBuf;
}


BOOL FAR PASCAL IsLastWindow()
{
	HWND hwnd;
	int count;

	count = 0;

	// count all non title/search windows to see if close is allowed

	for (hwnd = GetWindow(hwndMDIClient, GW_CHILD); hwnd; hwnd = GetWindow(hwnd, GW_HWNDNEXT))
		if (!GetWindow(hwnd, GW_OWNER) && ((int)GetWindowWord(hwnd, GWW_TYPE) >= 0))
		     	count++;

	return count == 1;
}

// get connection information including disconnected drives
//
// in:
//     lpDev	device name "A:" "LPT1:", etc.
//     bConvertClosed	
//		if FALSE closed or error drives will be converted to
//		WN_SUCCESS return codes.  if TRUE return not connected
//		and error state values (ie, the caller knows about not 
//		connected and error state drives)
// out:
//     lpPath	filled with net name if return is WN_SUCCESS (or not connected/error)
// returns:
//     WN_*	error code 

WORD FAR PASCAL WFGetConnection(LPSTR lpDev, LPSTR lpPath, BOOL bConvertClosed)
{
    int cb;
    WORD err;

    cb = 64;

    err = WNetGetConnection(lpDev,lpPath,&cb);
    if (err == WN_NOT_CONNECTED &&
	!(WNetGetCaps(WNNC_CONNECTION) & WNNC_CON_RestoreConnection))
      {
        // make sure the drive does not exist in some other form
	// before saying it is a net drive that is not connected

	if (!DriveType(DRIVEID(lpDev)) && GetProfileString(szNetwork,lpDev,szNULL,lpPath,64))
	    err = WN_CONNECTION_CLOSED;
      }

    if (!bConvertClosed)
	if (err == WN_CONNECTION_CLOSED || err == WN_DEVICE_ERROR)
	    err = WN_SUCCESS;

    return err;
}



// returns the number of this MDI window as well as returning
// the text with the number stripped off
//
// returns:
//	0	this title doesn't have a number
//	> 0	the title number
//	szTitle	the title with the number stripped off

int FAR PASCAL GetMDIWindowText(HWND hWnd, LPSTR szTitle, int size)
{
	LPSTR lp, lpLast;

	GetWindowText(hWnd, szTitle, size);

	lpLast = NULL;

#ifdef DBCS
	for (lp = szTitle + 2; *lp; lp = AnsiNext(lp))
#else
	for (lp = szTitle + 2; *lp; lp++)
#endif
		if (*lp == ':')
			lpLast = lp;

	if (lpLast) {
		*lpLast++ = 0;
		return atoi(lpLast);	// return the window number
	} else
		return 0;		// no number on this
}

// set the MDI window text and add a ":#" on the end if
// there is another window with the same title.  this is to
// avoid confusion when there are multiple MDI children
// with the same title.  be sure to use GetMDIWindowText to
// strip off the number stuff.

void FAR PASCAL SetMDIWindowText(HWND hWnd, LPSTR szTitle)
{
	char szTemp[MAXPATHLEN];
	char szNumber[20];
	HWND hwnd;
	int num, max_num;

	max_num = 0;

	for (hwnd = GetWindow(hwndMDIClient, GW_CHILD); hwnd; hwnd = GetWindow(hwnd, GW_HWNDNEXT)) {

		num = GetMDIWindowText(hwnd, szTemp, sizeof(szTemp));

		if (!lstrcmp(szTemp, szTitle)) {

			if (hwnd == hWnd)
				continue;

			if (!num) {
				lstrcat(szTemp, ":1");
				// if (wTextAttribs & TA_LOWERCASE)
		  		//    AnsiLower(szTemp);

				SetWindowText(hwnd, szTemp);
				num = 1;
			}
			max_num = max(max_num, num);
		}
	}

	if (max_num) {
		wsprintf(szNumber, ":%d", max_num+1);
		lstrcat(szTitle, szNumber);
	}

	// if (wTextAttribs & TA_LOWERCASE)
	//    AnsiLower(szTitle);
	SetWindowText(hWnd, szTitle);
}


#define ISDIGIT(c)  ((c) >= '0' && (c) <= '9')

int FAR PASCAL atoi(LPSTR sz)
{
    int n = 0;
    BOOL bNeg = FALSE;

    if (*sz == '-') {
    	bNeg = TRUE;
	sz++;
    }

    while (ISDIGIT(*sz)) {
	n *= 10;
	n += *sz - '0';
	sz++;
    }
    return bNeg ? -n : n;
}

// fills in rgiDrive[] and returns the number of drives

int FAR PASCAL UpdateDriveList()
{
    int i, cRealDrives = 0;

    InvalidateDriveType();

    for (i = 0; i < 26; i++) {
    	if (IsNetDrive(i) || DriveType(i)) {
	    rgiDrive[cRealDrives++] = i;
	}
    }
    for (i = cRealDrives; i < 26; i++)	// zero remaining entries
        rgiDrive[i] = 0;

    return cRealDrives;
}

int FAR PASCAL GetBootDisk()
{
    char szTemp[MAXPATHLEN];

    if (wDOSversion >= 0x0400) {
        _asm {
        mov	ax, 3305h	; get startup drive
        int	21h
        xor	dh,dh		; clear high part
        dec	dl		; convert to zero based (A=0)
        mov	ax, dx
        }
    } else {

    	// well, close enough...
        GetWindowsDirectory(szTemp, sizeof(szTemp));
	return szTemp[0] - 'A';
    }
}


//
// IsCDROM()  - determine if a drive is a CDROM drive
//
//      iDrive      drive index (0=A, 1=B, ...)
//
// return TRUE/FALSE
//
WORD FAR PASCAL IsCDRomDrive(int iDrive)
{
	_asm {
	mov     ax,1500h            ; first test for presence of MSCDEX
	xor     bx,bx
	int     2fh
	mov     ax,bx               ; MSCDEX is not there if BX is still zero
	or      ax,ax               ; ...so return FALSE from this function
	jz      no_mscdex

	mov     ax, 150bh           ; MSCDEX driver check API
	mov     cx, iDrive          ; ...cx is drive index
	int     2fh                 ; will return AX=0 iff drive is not CDROM

	no_mscdex:
	}
	if (0) return 0;	// remove warning, gets otimized out
}


// this is called for every drive at init time so it must
// be sure to not trigget things like the phantom B: drive support
//
// iDrive is a zero based drive number (0 = A, 1 = B)

WORD FAR PASCAL IsNetDrive(int iDrive)
{
    int err;
    char szDrive[3];
    char szConn[64];	// this really should be WNBD_MAX_LENGTH
    			// but this change would have to be many everywhere

    szDrive[0] = (char)(iDrive+'A');
    szDrive[1] = ':';
    szDrive[2] = (char)0;

    if (IsCDRomDrive(iDrive))	// this is bogus...  move this out
        return 0;

    err = WFGetConnection(szDrive, szConn, TRUE);

    if (err == WN_SUCCESS)
	return 1;

    if (err == WN_CONNECTION_CLOSED || err == WN_DEVICE_ERROR)
	return 2;

    return 0;
}


BOOL FAR PASCAL IsRemovableDrive(register int iDrive)
{
  return DriveType(iDrive) == DRIVE_REMOVABLE;
}


BOOL FAR PASCAL IsRemoteDrive(register int iDrive)
{
  return DriveType(iDrive) == DRIVE_REMOTE;
}


// iDrive	zero based drive number (A = 0)

BOOL FAR PASCAL IsRamDrive(int iDrive)
{
#if 0
	// this would be better but RAMDRIVE does not support
	// this ioctl!

        DevPB dpbDiskParms;		/* Device Parameters */

        lmemset(&dpbDiskParms, 0, sizeof(dpbDiskParms));

        if (DeviceParameters(iDrive, &dpbDiskParms, IOCTL_GET_DPB))
	    return FALSE;
	else
	    return (dpbDiskParms.BPB.cFAT == 1);

#else

	char szSector[CBSECTORSIZE];
	PSTR pTemp;

	// dos 4.0 will die if we do the real test on a remote drive
	// so don't allow that case

	if (IsRemoteDrive(iDrive))
	    return FALSE;

	if(HIWORD(GetClusterInfo(iDrive)) > CBSECTORSIZE)
		return FALSE;

	pTemp = szSector;

	_asm {
	mov ax, iDrive    /* Drive number (0 based) */
	xor dx, dx        /* Read Sector 0 */
	mov cx, 1         /* Read 1 Sector */
	mov bx, pTemp     /* Establish buffer for read */
	push ds
	push bp
	int 25h           /* Absolute Disk Read */
	lahf
	popf              /* stack repair */
	pop bp
	pop ds
	and ax, 0x0100
	jnz done
	mov bx, pTemp     /* AX is 0 if we reach this point */
	cmp [bx+21], 0f8h /* Fixed disk? */
	jne done
	cmp [bx+16], 1    /* How many FAT tables? */
	jne done
	inc ax            /* Only 1 FAT table, assume it's a RAM drive */
done:
	and ax, 0x0001    /* Clear Carry Flag on error from INT 25 */
	}
#endif
}

// get interesting stuff about a drive
//
// zero based drive numbers (0 = A, 1 = B)
//

DWORD FAR PASCAL GetClusterInfo(WORD drive)
{
        DevPB dpbDiskParms;		/* Device Parameters */

	// try the fast way...

        lmemset(&dpbDiskParms, 0, sizeof(dpbDiskParms));

        if (!DeviceParameters(drive, &dpbDiskParms, IOCTL_GET_DPB))
	    return MAKELONG((WORD)dpbDiskParms.BPB.secPerClus, dpbDiskParms.BPB.cbSec);

	// very slow way...

	_asm {
	mov	ah,36h
	mov	dx,drive
	inc	dx	    ; make it 1 based.
	int	21h
	inc	ax	    ; if Error, ax = -1, else, ax = sectors/cluster
	jz	GCSdone     ; Yup, Error. Return zero.
	dec	ax	    ; Get back sectors/cluster.
	mov	dx, cx	    ; cx = bytes/sector
GCSdone:
	}
}



BOOL FAR PASCAL IsValidDisk(int iDrive)
{
	int i;

	for (i = 0; i < cDrives; i++) {
		if (iDrive == rgiDrive[i])
			return TRUE;
	}

	return FALSE;
}


void FAR PASCAL GetVolShare(WORD wDrive, PSTR szVolShare)
{
    char szDrive[5];

    szVolShare[0] = NULL;

    if (!IsCDRomDrive(wDrive))
      {

	szDrive[0] = (char)('A'+wDrive);
	szDrive[1] = ':';
	szDrive[2] = 0;
	if (WFGetConnection(szDrive,szVolShare,FALSE) != WN_SUCCESS) {
	    GetVolumeLabel(wDrive, szVolShare, TRUE);
	    OemToAnsi(szVolShare, szVolShare);
	}
      }
    else
	lstrcpy(szVolShare,"CD-ROM");
}


#ifdef LFN

/*--------------------------------------------------------------------------*/
/*									    */
/*  IsLFNSelected() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL IsLFNSelected()
{
  HWND	hwndActive;

  hwndActive = (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);

  return (BOOL)SendMessage(hwndActive, FS_GETSELECTION, 2, 0L);
}

#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetSelection() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

PSTR FAR PASCAL GetSelection(int iSelType)
{
  HWND	hwndActive;

  hwndActive = (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
    
  return (PSTR)SendMessage(hwndActive,FS_GETSELECTION, (WORD)iSelType, 0L);
}

PSTR FAR PASCAL strncpy(PSTR pDest, PSTR pSrc, int count)
{
	PSTR p;

	p = pDest;

	while ((--count > 0) && *pSrc) {
#ifdef DBCS
		if (IsDBCSLeadByte(*pSrc)) {
			if (--count <= 0)
				break;
			*p++ = *pSrc++;
		}
#endif
		*p++ = *pSrc++;
	}

	*p = NULL;	// terminate the string

	return pDest;
}

//
// in:
//	pFrom	pointer that is used as start of selection search.
//		on subsequent calls pass in the previous non NULL
//		return value
//		
// out:
//	pTo	buffer that receives the next file in the list
//		for non NULL return
//
// returns:
//	NULL	if no more files in this list (szFile) is undefined
//	pointer to be passed to subsequent calls to this function
//	to enumerate thorough the file list
//

PSTR FAR PASCAL GetNextFile(PSTR pFrom, PSTR pTo, int cbMax)
{
  int i;

  if (!pFrom)
      return NULL;

  /* Skip over leading spaces and commas. */
  while (*pFrom && (*pFrom == ' ' || *pFrom == ','))
#ifdef DBCS
      pFrom = (PSTR)AnsiNext(pFrom);
#else
      pFrom++;
#endif

  if (!*pFrom)
      return(NULL);

  if (*pFrom == '\"')
    {
#ifdef DBCS
      pFrom = (PSTR)AnsiNext(pFrom);
#else
      pFrom++;
#endif

      /* Find the next quote */
      for (i=0; *pFrom && *pFrom != '\"';)
	{
	  if (*pFrom == '^')
	    {
#ifdef DBCS
	      pFrom = (PSTR)AnsiNext(pFrom);
#else
	      ++pFrom;
#endif
	      if (!*pFrom)
		  break;
	    }

	  if (i < cbMax - 1)
	    {
#ifdef DBCS
	      i++;
	      if (IsDBCSLeadByte(*pTo++ = *pFrom++))
#endif
		{
		  i++;
		  *pTo++ = *pFrom++;
		}
	    }
	}
#ifdef DBCS
      pFrom = (PSTR)AnsiNext(pFrom);
#else
      pFrom++;
#endif
    }
  else
    {
      /* Find the next space or comma. */
      for (i=0; *pFrom && *pFrom != ' ' && *pFrom != ',';)
	{
	  if (*pFrom == '^')
	    {
#ifdef DBCS
	      pFrom = (PSTR)AnsiNext(pFrom);
#else
	      ++pFrom;
#endif
	      if (!*pFrom)
		  break;
	    }

	  if (i < cbMax - 1)
	    {
#ifdef DBCS
	      i++;
	      if (IsDBCSLeadByte(*pTo++ = *pFrom++))
#endif
		{
		  i++;
		  *pTo++ = *pFrom++;
		}
	    }
	}
    }

  *pTo = NULL;

  return(pFrom);
}


// sets the DOS current directory based on the currently active window

void FAR PASCAL SetWindowDirectory()
{
	char szTemp[MAXPATHLEN];

	GetSelectedDirectory(0, szTemp);
	FixAnsiPathForDos(szTemp);
	SetCurrentDirectory(szTemp);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetDlgDirectory() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Sets the IDD_DIR field of 'hDlg' to whatever the active window says is the
 * active directory.
 *
 * this does not really change the DOS current directory
 */

void FAR PASCAL SetDlgDirectory(HWND hDlg, PSTR pszPath)
{
  HDC	    hDC;
  WORD	    dx;
  RECT	    rc;
  HWND	    hDlgItem;
  HANDLE    hFont;
  char	    szPath[MAXPATHLEN+5];
  char	    szTemp[MAXPATHLEN+20];

  if (pszPath)
      lstrcpy(szPath, pszPath);
  else
      GetSelectedDirectory(0, szPath);

  /* Make sure that the current directory fits inside the static text field. */
  hDlgItem = GetDlgItem(hDlg, IDD_DIR);
  GetClientRect(hDlgItem, &rc);

  if (LoadString(hAppInstance, IDS_CURDIRIS, szMessage, sizeof(szMessage)))
    {
      hDC = GetDC(hDlg);
      hFont = (HANDLE)SendMessage(hDlgItem, WM_GETFONT, 0, 0L);
#ifdef JAPAN
      // This is required because Japanese Windows uses System font
      // for dialog box
      {
	HANDLE hFontBak;

	if (hFont)
	    hFontBak = SelectObject(hDC, hFont);
	dx = LOWORD(GetTextExtent(hDC, szMessage, lstrlen(szMessage)));
	CompactPath(hDC, szPath, rc.right-rc.left-dx);
	if (hFont)
	    SelectObject(hDC, hFontBak);
      }
#else
      if (hFont = SelectObject(hDC, hFont))
        {
          dx = LOWORD(GetTextExtent(hDC, szMessage, lstrlen(szMessage)));
          CompactPath(hDC, szPath, rc.right-rc.left-dx);
        }
      SelectObject(hDC, hFont);
#endif

      ReleaseDC(hDlg, hDC);
      wsprintf(szTemp, szMessage, (LPSTR)szPath);
      SetDlgItemText(hDlg, IDD_DIR, szTemp);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WritePrivateProfileBool() - 					    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL WritePrivateProfileBool(PSTR szKey, BOOL bParam)
{
  char	szBool[6];

  wsprintf(szBool, "%d", bParam);
  WritePrivateProfileString(szSettings, szKey, szBool, szTheINIFile);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WFQueryAbort() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL WFQueryAbort()

{
  MSG	msg;

  while (PeekMessage(&msg, NULL, 0, 0, TRUE))
    {
      if (!IsDialogMessage(hdlgProgress, &msg))
	  DispatchMessage(&msg);
    }
  return(bUserAbort);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IsWild() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns TRUE iff the path contains * or ? */

BOOL FAR PASCAL IsWild(LPSTR lpszPath)

{
  while (*lpszPath)
    {
      if (*lpszPath == '?' || *lpszPath == '*')
	  return(TRUE);
#ifdef	DBCS
      lpszPath = AnsiNext(lpszPath);
#else
      lpszPath++;
#endif
    }

  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckSlashies() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Replaces frontslashes (evil) with backslashes (good). */

void FAR PASCAL CheckSlashies(LPSTR lpT)
{
  while (*lpT)
    {
      if (*lpT == '/')
	  *lpT = '\\';
#ifdef	DBCS
      lpT = AnsiNext(lpT);
#else
      lpT++;
#endif
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  AddBackslash() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Ensures that a path ends with a backslash. */

void FAR PASCAL AddBackslash(LPSTR lpszPath)
{
#ifdef	DBCS
  if (*AnsiPrev(lpszPath,lpszPath+lstrlen(lpszPath)) == '\\')
      return;
#else
  if (lpszPath[lstrlen(lpszPath)-1] == '\\')
      return;
#endif

  lstrcat(lpszPath, "\\");
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StripBackslash() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Removes a trailing backslash from a proper directory name UNLESS it is
 * the root directory.	Assumes a fully qualified directory path.
 */

void FAR PASCAL StripBackslash(LPSTR lpszPath)
{
  register WORD len;

#ifdef	DBCS
  len = lstrlen(lpszPath) - (IsDBCSLeadByte(*AnsiPrev(lpszPath,lpszPath+lstrlen(lpszPath))) ? 2 : 1);
#else
  len = lstrlen(lpszPath) - 1;
#endif
  if ((len == 2) || (lpszPath[len] != '\\'))
      return;

  lpszPath[len] = NULL;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StripFilespec() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Remove the filespec portion from a path (including the backslash). */

void FAR PASCAL StripFilespec(LPSTR lpszPath)
{
  LPSTR     p;

#ifdef	DBCS
  p = lpszPath + lstrlen(lpszPath);
  while ((*p != '\\') && (*p != ':') && (p != lpszPath))
      p = AnsiPrev(lpszPath, p);
#else
  p = lpszPath + lstrlen(lpszPath);
  while ((*p != '\\') && (*p != ':') && (p != lpszPath))
      p--;
#endif

  if (*p == ':')
      p++;

  /* Don't strip backslash from root directory entry. */
  if (p != lpszPath)
    {
      if ((*p == '\\') && (*(p-1) == ':'))
	p++;
    }

  *p = NULL;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StripPath() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Extract only the filespec portion from a path. */

void FAR PASCAL StripPath(LPSTR lpszPath)
{
  LPSTR     p;

  p = lpszPath + lstrlen(lpszPath);
#ifdef	DBCS
  while ((*p != '\\') && (*p != ':') && (p != lpszPath))
      p = AnsiPrev(lpszPath, p);
#else
  while ((*p != '\\') && (*p != ':') && (p != lpszPath))
      p--;
#endif

  if (p != lpszPath)
      p++;

  if (p != lpszPath)
      lstrcpy(lpszPath, p);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetExtension() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns the extension part of a filename. */

PSTR FAR PASCAL GetExtension(PSTR pszFile)
{
  PSTR p, pSave = NULL;

  p = pszFile;
  while (*p)
    {
      if (*p == '.')
	  pSave = p;
#ifdef DBCS
      p = (PSTR)AnsiNext(p);
#else
      p++;
#endif
    }

  if (!pSave)
      return(p);

#ifdef DBCS
  return (PSTR)AnsiNext(pSave);
#else
  return pSave+1;
#endif
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindExtensionInList() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns TRUE if 'lpszExt' is somewhere in 'pszList'. */

BOOL FAR PASCAL FindExtensionInList(PSTR pszExt, PSTR pszList)
{
  PSTR p2;
  char ch;

  while (*pszList)
    {
      /* Move to the next item in the list. */
      while ((*pszList) && (*pszList == ' '))
#ifdef DBCS
	  pszList = (PSTR)AnsiNext(pszList);
#else
	  pszList++;
#endif

      if (!*pszList)
	  break;

      /* NULL-terminate this item. */
#ifdef DBCS
      p2 = (PSTR)AnsiNext(pszList);
#else
      p2 = pszList+1;
#endif
      while ((*p2) && (*p2 != ' '))
#ifdef DBCS
	  p2 = (PSTR)AnsiNext(p2);
#else
	  p2++;
#endif
      ch = *p2;
      *p2 = NULL;
      if (!lstrcmpi(pszExt, pszList))
	{
	  *p2 = ch;
	  return(TRUE);
	}
      *p2 = ch;
      pszList = p2;
    }
  return(FALSE);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  MyMessageBox() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL MyMessageBox(HWND hWnd, WORD idTitle, WORD idMessage, WORD wStyle)
{
  char	szTemp[MAXMESSAGELEN];
  HWND hwndT;

  LoadString(hAppInstance, idTitle, szTitle, sizeof(szTitle));

  if (idMessage < 32)
    {
      LoadString(hAppInstance, IDS_UNKNOWNMSG, szTemp, sizeof(szTemp));
      wsprintf(szMessage, szTemp, idMessage);
    }
  else
      LoadString(hAppInstance, idMessage, szMessage, sizeof(szMessage));

  if (hWnd)
  	hwndT = GetLastActivePopup(hWnd);
  else
  	hwndT = hWnd;

  return MessageBox(hwndT, szMessage, szTitle, wStyle | MB_TASKMODAL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ExecProgram() -							    */
/*									    */
/*  all strings are OEM							    */
/*--------------------------------------------------------------------------*/

/* Returns 0 for success.  Otherwise returns a IDS_ string code. */

WORD FAR PASCAL ExecProgram(LPSTR lpPath, LPSTR lpParms, LPSTR lpDir, BOOL bLoadIt)
{
  WORD		ret;
  int		iCurCount;
  int		i;
  HCURSOR	hCursor;

  ret = 0;

  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
  iCurCount = ShowCursor(TRUE) - 1;

  /* open the object
   */

  if (lpPath)
    OemToAnsi(lpPath, lpPath);
  if (lpParms)
    OemToAnsi(lpParms, lpParms);
  if (lpDir)
    OemToAnsi(lpDir, lpDir);
  
  // Shell Execute takes ansi string.
  ret = ShellExecute(hwndFrame, NULL, lpPath, lpParms, lpDir, bLoadIt ? SW_SHOWMINNOACTIVE : SW_SHOWNORMAL);

  DosResetDTAAddress();	// undo any bad things COMMDLG did

  if (lpPath)
    AnsiToOem(lpPath, lpPath);
  if (lpParms)
    AnsiToOem(lpParms, lpParms);
  if (lpDir)
    AnsiToOem(lpDir, lpDir);
  
  switch (ret) {
      case 0:
      case 8:
	  ret = IDS_NOMEMORYMSG;
	  break;

      case 2:
	  ret = IDS_FILENOTFOUNDMSG;
	  break;

      case 3:
      case 5:	// access denied
	  ret = IDS_BADPATHMSG;
	  break;

      case 4:
	  ret = IDS_MANYOPENFILESMSG;
	  break;

      case 10:
	  ret = IDS_NEWWINDOWSMSG;
	  break;

      case 12:
	  ret = IDS_OS2APPMSG;
	  break;

      case 15:
	  /* KERNEL has already put up a messagebox for this one. */
	  ret = 0;
	  break;

      case 16:
	  ret = IDS_MULTIPLEDSMSG;
	  break;

      case 18:
	  ret = IDS_PMODEONLYMSG;
	  break;

      case 19:
          ret = IDS_COMPRESSEDEXE;
          break;

      case 20:
          ret = IDS_INVALIDDLL;
          break;

      case SE_ERR_SHARE:
          ret = IDS_SHAREERROR;
	  break;

      case SE_ERR_ASSOCINCOMPLETE:
          ret = IDS_ASSOCINCOMPLETE;
	  break;

      case SE_ERR_DDETIMEOUT:
      case SE_ERR_DDEFAIL:
      case SE_ERR_DDEBUSY:
	  ret = IDS_DDEFAIL;
	  break;

      case SE_ERR_NOASSOC:
	  ret = IDS_NOASSOCMSG;
	  break;

      default:
	  if (ret < 32)
	      goto EPExit;

	  if (bMinOnRun && !bLoadIt)
	      ShowWindow(hwndFrame, SW_SHOWMINNOACTIVE);
	  ret = 0;
  }

EPExit:
  i = ShowCursor(FALSE);

#if 0

  /* Make sure that the cursor count is still balanced. */
  if (i != iCurCount)
      ShowCursor(TRUE);
#endif

  SetCursor(hCursor);

  return ret;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IsProgram() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns TRUE is the Path points to a file which has one of the extentions
 * listed in the "Programs=" portions of WIN.INI.
 */

BOOL FAR PASCAL IsProgram(LPSTR lpszPath)
{
  PSTR szExt;
  char szTemp[MAXPATHLEN];

  /* Move the string into our own DS. */
  lstrcpy(szTemp, lpszPath);

  /* Get the file's extension. */
  StripPath(szTemp);
  szExt = GetExtension(szTemp);

  if (!*szExt)
    {
      /* The specified path didn't have an extention.  It can't be a program. */
      return(FALSE);
    }

  return FindExtensionInList(szExt, szPrograms);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IsDocument() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns TRUE is the Path points to a file which has one of the extentions
 * listed in the "Documents=" portions of WIN.INI or one which has an Association.
 */

BOOL FAR PASCAL IsDocument(LPSTR lpszPath)
{
  PSTR szExt;
  char szTemp[MAXPATHLEN];

  /* Move the string into our own DS. */
  lstrcpy(szTemp, lpszPath);

  /* Get the file's extension. */
  StripPath(szTemp);
  szExt = GetExtension(szTemp);

  if (!*szExt)
    {
      /* The specified path didn't have an extention.  It can't be a program. */
      return(FALSE);
    }

  return FindExtensionInList(szExt, szDocuments);
}
