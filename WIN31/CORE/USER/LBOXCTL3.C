/****************************************************************************/
/*                                                                          */
/*  LBOXCTL3.C -                                                            */
/*                                                                          */
/*      Directory List Box Routines                                         */
/*                                                                          */
/****************************************************************************/

#define CTLMGR
#define LSTRING
#include "user.h"
#include "lb.h"

#define CCHDIR       129
#define ICHATTR      21
#define ICHFILENAME  30
#define ICHDATE      24
#define ICHTIME      22
#define ICHSIZE      26
#define BITATTREXC   0x8000
#define BITATTRDRIVE 0x4000
#define BITATTRPOST  0x2000
#define BITATTRDIR   0x0010

#define DATEMASK  0x1F
#define MONTHMASK 0x1E0
#define MINUTEMASK 0x7D0
#define SECONDSMASK 0x1F

#define DATESEPERATOR  '-'
#define TIMESEPERATOR  ':'
#define TABCHAR         '\t'

#define MAXDIGITSINSIZE  9
extern  char  szAttr[];  /* Defined in InitlStr.c */

void NEAR PASCAL LB_CreateLBLine(WORD, LPSTR, LPSTR);
int  NEAR  PASCAL  LB_PutSize(DWORD, LPSTR);
int  NEAR  PASCAL  LB_PutDate(WORD, LPSTR);
int  NEAR  PASCAL  LB_PutTime(WORD, LPSTR);
int  NEAR  PASCAL  LB_PutAttributes(WORD, LPSTR);
void  LB_FormDate(WORD, WORD, WORD, WORD FAR *);
int  NEAR PASCAL LB_CreateStr(WORD FAR *, BYTE, WORD, LPSTR) ;

/*
** --------------------------------------------------------------------------
**
**  ChopText()
**
**  Chops the given path 'lpch' to fit in the field of the static control
**  with id 'idStatic' in the dialog box 'hwndDlg'.  If the path is too long,
**  ellipsis are added to the beginning of the chopped text ("x:\...\")
**
**  If the supplied path does not fit and the last directory appended to
**  ellipsis (i.e. "c:\...\eee" in the case of "c:\aaa\bbb\ccc\ddd\eee")
**  does not fit, then "x:\..." is returned.
**
** --------------------------------------------------------------------------
*/

LPSTR NEAR PASCAL ChopText(HWND hwndDlg, int idStatic, LPSTR lpch)
{
#define PREFIX_SIZE    7 + 1
#define PREFIX_FORMAT "%c:\\...\\"
#define GetTextHSize(h, l) ((int)LOWORD(GetTextExtent(h, l, lstrlen(l))))

         char    szPrefix[PREFIX_SIZE];
         BOOL    fDone = FALSE;
         int     i;
         RECT    rc;
         int     cxField;
         HWND    hwndStatic;
         HDC     hdc;
         HFONT   hOldFont = NULL;
    
   /* Get length of static field. */
   hwndStatic = GetDlgItem(hwndDlg, idStatic);
   GetClientRect(hwndStatic, (LPRECT)&rc);
   cxField = rc.right - rc.left;

   /* Set up DC appropriately for the static control */
   hdc = GetDC(hwndStatic);
   if (((PSTAT)hwndStatic)->hFont)
       hOldFont = SelectObject(hdc, ((PSTAT)hwndStatic)->hFont);

   /* check horizontal extent of string */
   if (GetTextHSize(hdc, lpch) > cxField)
   {
      /* string is too long to fit in static control; chop it */
	  
      /* set up new prefix & determine remaining space in control */
      wsprintf((LPSTR) szPrefix, PREFIX_FORMAT, *lpch);
      cxField -= GetTextHSize(hdc, (LPSTR) szPrefix);
	
      /* 
      ** advance a directory at a time until the remainder of the
      ** string fits into the static control after the "x:\...\" prefix
      */
      while (!fDone)
      {
#ifdef DBCS
         while (*lpch && (*lpch != '\\'))
            lpch = AnsiNext(lpch);
         if (*lpch)
            lpch = AnsiNext(lpch);
#else
         while (*lpch && (*lpch++ != '\\'));
#endif

	      if (!*lpch || GetTextHSize(hdc, lpch) <= cxField)
         {
            if (!*lpch)
               /*
               ** Nothing could fit after the prefix; remove the
               ** final "\" from the prefix
               */
               szPrefix[lstrlen((LPSTR) szPrefix) - 1] = 0;

            /* rest or string fits -- stick prefix on front */
            for (i = lstrlen((LPSTR) szPrefix) - 1; i >= 0; --i)
               *--lpch = szPrefix[i];
            fDone = TRUE;
         }
      }
   }        

   if (hOldFont)
       SelectObject(hdc, hOldFont);

   ReleaseDC(hwndStatic, hdc);

   return(lpch);
  
#undef PREFIX_SIZE
#undef PREFIX_FORMAT
#undef GetTextHSize
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  DlgDirListHelper() -                                                    */
/*                                                                          */
/*  NOTE:  If idStaticPath is < 0, then that parameter contains the details */
/*         about what should be in each line of the list box.               */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL DlgDirListHelper(
	register HWND hwndDlg,
	LPSTR lpszPathSpec,
	int   idListBox,
	int   idStaticPath,
	WORD  attrib,
	BOOL  fListBox)             /* Listbox or ComboBox? */
{
  BOOL          fDir = TRUE;
  BOOL          fRoot;
  BOOL          fPostIt;
  register int  cch;
  int           idCurrentDrive;
  int           idDriveT = -1;
  int           defTabStops[4];
  register char ch;
  char          szCurrentDir[129];
  char          InStr[129];
  HWND          hwndLB;
  WORD          wDirMsg;
  LPCSTR	lpchFile;
  LPCSTR	lpchDirectory;
  PLBIV         plb;
  BOOL		fWasVisible = FALSE;
  char          szStarDotStar[5];

    lstrcpy(szStarDotStar, szSLASHSTARDOTSTAR + 1);

  /* Case:Works is an app that calls DlgDirList with a NULL has hwndDlg;
     This is allowed because he uses NULL for idStaticPath and idListBox.
     So, the validation layer has been modified to allow a NULL for hwndDlg.
     But, we catch the bad apps with the following check.
     Fix for Bug #11864 --SANKAR-- 08/22/91 --
   */
  if(!hwndDlg)		   		/* If hwnd Dlg is NULL,    */
     if(idStaticPath || idListBox)	/* but others are not null */
        return(FALSE);     		/* then we fail.	   */

  plb = NULL;

  /* Do we need to add date, time, size or attribute info? */

  if (hwndLB = GetDlgItem(hwndDlg, idListBox))
    {
      ATOM atom = hwndLB->pcls->atomClassName;

      if ((atom == atomSysClass[ICLS_LISTBOX] && fListBox) ||
          (atom == atomSysClass[ICLS_COMBOBOX] && !fListBox) ||
          (atom == atomSysClass[ICLS_COMBOLISTBOX] && fListBox))
        {
          if (fListBox)
              plb = (PLBIV)GetWindowWord(hwndLB, 0);
          else
            {
              PCBOX pcbox;
              pcbox = (PCBOX)GetWindowWord(hwndLB, 0);
              plb = (PLBIV)GetWindowWord(pcbox->listboxHwnd,0);
            }
        }
      else
        DebugErr(DBF_ERROR, "DlgDirList: id not a list box or combo box");

    }
  else if (idListBox)
    {
      /* Yell if the app passed an invalid list box id and keep from using a
       * bogus plb. PLB is NULLed above.
       */
      DebugErr(DBF_ERROR, "DlgDirList: list box or combo box id not found");
    }

  if (idStaticPath < 0 && plb)
    {
      /* Store the flags in the wFileDetails field of the LBIV. */
      plb->wFileDetails = ((WORD)idStaticPath) & 0x7FFF;

      /* Clear idStaticPath because its purpose is over. */
      idStaticPath = NULL;

      /* Set up default tab stop if none are set. */
      if (!plb->iTabPixelPositions && plb->fUseTabStops)
	{
	  defTabStops[0]=75;
	  defTabStops[1]=120;
	  defTabStops[2]=155;
	  defTabStops[3]=200;
	  LBSetTabStops(plb, 4, (LPINT)defTabStops);
	}
    }

  idCurrentDrive = GetCurrentDrive();

  /* Make sure we can read from current drive (???) 
   */
  if (GetCurrentDirectory((LPSTR)szCurrentDir, idCurrentDrive+1) != 0)
      return(FALSE);


  /* hack below is for bug #5265
   * apps expect Dlgdirlist() to fill their lpszPathSpec with *.* when
   * they send in an empty string. 3.0 compat -- vatsanp
   */
//   if (lpszPathSpec && lstrlen(lpszPathSpec))
  if (lpszPathSpec)
   if(!lstrlen(lpszPathSpec))
    lpszPathSpec = szStarDotStar;
   else
    {
      /* Make sure we won't overflow our buffers... */
      if (lstrlen((LPSTR)lpszPathSpec) > 128)
	  return FALSE;

      /* Convert lpszPathSpec into an upper case, OEM string. */
      AnsiUpper((LPSTR)lpszPathSpec);
      AnsiToOem((LPSTR)lpszPathSpec, (LPSTR)InStr);
      lpchDirectory = (LPSTR)InStr;

      /* Does the path spec start with a disk drive? */
#ifdef DBCS
      if (!IsDBCSLeadByte(*lpchDirectory) && *(lpchDirectory+1) == ':')
#else
      if (*(lpchDirectory+1) == ':')
#endif
	{
	  /* Change drives... */
	  idDriveT = *lpchDirectory - 'A';
	  if (!SetCurrentDrive(idDriveT))
	       return(FALSE);

	  /* Get the current directory from the new drive. */
	  if (GetCurrentDirectory((LPSTR)szCurrentDir, idDriveT+1))
	    {
	      /* We had an error.  Restore the current drive and abort. */
	      SetCurrentDrive(idCurrentDrive);
	      return(FALSE);
	    }

	  /* Skip over the drive designator. */
	  lpchDirectory += 2;
	}

      fDir = TRUE;
      lpchFile = (LPSTR)szSLASHSTARDOTSTAR + 1;

      if (*lpchDirectory)
	{
	  cch = lstrlen(lpchDirectory);

	  /* If the directory name has a * in it, don't bother trying
	     the (slow) SetCurrentDirectory. */
	  if (!(FindCharPosition(lpchDirectory, '*') == cch) ||
	      SetCurrentDirectory(lpchDirectory))
	    {
	      /* Set 'fDir' and 'fRoot' accordingly. */
	      lpchFile = lpchDirectory + cch;
#ifdef DBCS
	      fDir = *AnsiPrev(lpchDirectory,lpchFile) == '\\';
	      while (cch)
		{
		  cch -= (IsDBCSLeadByte(*AnsiPrev(lpchDirectory,lpchFile))) ? 2 : 1;	// DBCS
		  ch = *AnsiPrev(lpchDirectory,lpchFile);
		  if (ch == '*' || ch == '?')
		      fDir = TRUE;

		  if (ch == '\\' || ch == '/' || ch == ':')
		    {
		      fRoot = (cch == 0);
		      break;
		    }
		  lpchFile -= (IsDBCSLeadByte(ch) ? 2 : 1);
		}
		if (!fRoot && cch == 0)
		   cch--;
#else
	      fDir = *(lpchFile-1) == '\\';
	      while (cch--)
		{
		  ch = *(lpchFile - 1);
		  if (ch == '*' || ch == '?')
		      fDir = TRUE;

		  if (ch == '\\' || ch == '/' || ch == ':')
		    {
		      fRoot = (cch == 0);
		      break;
		    }
		  lpchFile--;
		}
#endif
	      /* To remove Bug #16, the following error return is to be removed.
	       * In order to prevent the existing apps from breaking up, it is
	       * decided that the bug will not be fixed and will be mentioned
	       * in the documentation.
	       * --SANKAR-- Sep 21
	       */

	      /* If no wildcard characters, return error. */
	      if (!fDir)
		{
		  SetCurrentDrive(idCurrentDrive);
		  return(FALSE);
		}

	      /* Special case for lpchDirectory == "\" */
	      if (fRoot)
		  lpchFile++;

	      /* Do we need to change directories? */
	      if (fRoot || cch >= 0)
		{
		  /* Replace the Filename's first char with a NULL. */
		  ch = *--lpchFile;
		  *((LPSTR)lpchFile) = NULL;

		  /* Change the current directory. */
		  if (*lpchDirectory)
		    {
		      if (SetCurrentDirectory(lpchDirectory))
			{
			  SetCurrentDrive(idCurrentDrive);
			  // Restore the filename before we return...
			  //
			  *((LPSTR)lpchFile) = ch;
			  return(FALSE);
			}
		    }

		  /* Restore the filename's first character. */
		  *((LPSTR)lpchFile)++ = ch;
		}

	      /* Undo damage caused by special case above. */
	      if (fRoot)
		  lpchFile--;
	    }
	}

      /* Convert back from OEM to ANSI.  BUG #148 - SANKAR. */
      OemToAnsi(lpchFile, lpszPathSpec);
    }

  if (idDriveT == -1)
      idDriveT = idCurrentDrive;
  szCurrentDir[0] = (char)('A'+idDriveT);
  szCurrentDir[1] = ':';
  GetCurrentDirectory((LPSTR)&szCurrentDir[2], idDriveT+1);

  /* Fill in the static path item. */
  if (idStaticPath)
    {
      /* To fix a bug OemToAnsi() call is inserted; SANKAR--Sep 16th */
      OemToAnsi((LPSTR)szCurrentDir, (LPSTR)szCurrentDir);
      AnsiLower((LPSTR)szCurrentDir);
      SetDlgItemText(hwndDlg, idStaticPath, ChopText(hwndDlg, idStaticPath, (LPSTR)szCurrentDir));
    }

  /* Fill in the directory List/ComboBox if it exists. */
  if (fDir && idListBox && IsWindow(hwndLB))
    {

      fPostIt = (hwndLB != NULL) && (attrib & BITATTRPOST);

      wDirMsg = fListBox ? LB_RESETCONTENT : CB_RESETCONTENT;

      if (fPostIt)
          PostMessage(hwndLB, wDirMsg, 0, 0L);
      else
       {
          if (plb && (fWasVisible = IsLBoxVisible(plb)))
              SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);
          SendMessage(hwndLB, wDirMsg, 0, 0L);
       }

      wDirMsg = fListBox ? LB_DIR : CB_DIR;

      if (attrib == BITATTRDRIVE)
          attrib |= BITATTREXC;

      if (attrib != (BITATTRDRIVE | BITATTREXC))
        {
	  /* Add everything except the subdirectories and disk drives. */
	  if (fPostIt)
	      PostMessage(hwndLB, wDirMsg, (WPARAM)(attrib & (~(BITATTRDIR | BITATTRDRIVE | BITATTRPOST))), (LPARAM)lpszPathSpec);
	  else
	      SendMessage(hwndLB, wDirMsg, (WPARAM)(attrib & (~(BITATTRDIR | BITATTRDRIVE))), (LPARAM)lpszPathSpec);

	  /* Strip out just the subdirectory and drive bits. */
	  attrib &= (BITATTRDIR | BITATTRDRIVE);
        }
      if (attrib)
	{
	  /* Add the subdirectories and disk drives. */
	  lpszPathSpec = (LPSTR)szSLASHSTARDOTSTAR + 1;

	  attrib |= BITATTREXC;

	  if (fPostIt)
	      PostMessage(hwndLB, wDirMsg, (WPARAM)attrib, (LPARAM)lpszPathSpec);
	  else
	      SendMessage(hwndLB, wDirMsg, (WPARAM)attrib, (LPARAM)lpszPathSpec);
	}
      if (!fPostIt)
        {
          if (fWasVisible)
            {
              SendMessage(hwndLB, WM_SETREDRAW, (WPARAM)TRUE, 0L);
              InvalidateRect(hwndLB, NULL, TRUE);
            }
        }
    }

  return(fDir);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  DlgDirList() -                                                          */
/*                                                                          */
/*--------------------------------------------------------------------------*/

int WINAPI IDlgDirList(HWND hwndDlg, LPSTR lpszPathSpec, 
                       int idListBox, int idStaticPath, WORD attrib)

{
  return(DlgDirListHelper(hwndDlg, lpszPathSpec, idListBox, idStaticPath, attrib, TRUE));
}


BOOL FAR DlgDirSelectHelper(HWND hwndDlg, LPSTR lpszPathSpec, HWND hwndListBox)
{
  register int cch;
  LPSTR        lpchFile;
  BOOL         fDir;
  int          item;
  register int cchFile;
  LPSTR        lpchT;
  char         rgch[129];
  PLBIV        plb;

  /* CheckHwnd not needed since SendDlgItemMessage does it. */
  item = (int)(DWORD)SendMessage(hwndListBox, LB_GETCURSEL, 0, 0L);
  if (item < 0)
      return(FALSE);

  SendMessage(hwndListBox, LB_GETTEXT, (WPARAM)item, (LPARAM)(LPSTR)rgch);
  lpchFile = (LPSTR)rgch;
  fDir = (*rgch == '[');

  /* Check if all details along with file name are to be returned. Make sure
   * we can find the listbox because with drop down combo boxes, the
   * GetDlgItem will fail. 
   */
  plb = (PLBIV)GetWindowWord(hwndListBox, 0);
  if (plb && (plb->wFileDetails & LBD_SENDDETAILS))
      goto Exit;

  /* Only the file name is to be returned. Find the end of the filename. */
  lpchT = lpchFile;
  while ((*lpchT) && (*lpchT != TABCHAR))
      lpchT++;
  *lpchT = '\0';

  cch = lstrlen(lpchFile);

  /* Selection is drive or directory. */
  if (fDir)
    {
      lpchFile++;
      cch--;
      *(lpchFile + cch - 1) = '\\';

      /* Selection is drive */
      if (rgch[1] == '-')
	{
	  lpchFile++;
	  cch--;
	  *(lpchFile+1) = ':';
	  *(lpchFile+2) = 0;
	}

    }
  else
    {
      /* Selection is file.  If filename has no extension, append '.' */
      for (cchFile=lstrlen(lpchT = lpchFile); (cchFile > 0) && 
	   (*lpchT != TABCHAR); cchFile--, lpchT = AnsiNext(lpchT))
	{
	  if (*lpchT == '.')
	      goto Exit;
	}
      if (*lpchT == TABCHAR)
	{
	  LCopyStruct(lpchT, (LPSTR)(lpchT+1), cchFile+1);
	  *lpchT = '.';
	}
      else
	{
	  *lpchT++ = '.';
	  *lpchT = 0;
	}
    }

Exit:
  lstrcpy(lpszPathSpec, lpchFile);
  return(fDir);
}

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  DlgDirSelect() -                                                        */
/*                                                                          */
/*--------------------------------------------------------------------------*/

BOOL WINAPI IDlgDirSelectEx(HWND hwndDlg, LPSTR lpszPath, int cch, int idListBox)
{
    char ach[128];
    BOOL fDir;

    fDir = DlgDirSelect(hwndDlg, ach, idListBox);

    lstrcpyn(lpszPath, ach, min(cch, sizeof(ach)));
    
    return(fDir);
}

BOOL WINAPI IDlgDirSelect(HWND hwndDlg, LPSTR lpszPathSpec, int idListBox)
{
    return DlgDirSelectHelper(hwndDlg, lpszPathSpec, GetDlgItem(hwndDlg, idListBox));
}

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  LbDir() -                                                               */
/*                                                                          */
/*--------------------------------------------------------------------------*/

int FAR PASCAL LbDir(plb, attrib, lhszFileSpec)

register PLBIV plb;
WORD           attrib;
LPSTR          lhszFileSpec;

{
  int          result;
  BYTE FAR     *lpch;
  WORD         attribFile;
  HANDLE       hCursorT;
  HANDLE       hCursorLast;
  int          iDriveSave, cDrives;
  register int iDrive;
  BYTE         rgchDir[CCHDIR];
  BYTE         Buffer[129];
  BOOL	       fWasVisible;

  result = -1;

  /* Copy file spec to a temp buffer so we can AnsiToOem it. 
   */
  lstrcpyn(Buffer, lhszFileSpec, sizeof(Buffer));

  AnsiToOem(Buffer, Buffer);

    if (fWasVisible = IsLBoxVisible(plb))
        SendMessage(plb->hwndCtl, WM_SETREDRAW, FALSE, 0L);

/* Performance hack for Ralph -- if all they want are the *drives, don't do
 * any FindFirst/FindNext file searching
 */
if (attrib != (BITATTREXC | BITATTRDRIVE))
{
  if (!FFirst(rgchDir, Buffer, attrib & ~(BITATTREXC | BITATTRPOST)))
    {
      if (hCursorT = LoadCursor(NULL, IDC_WAIT))
          hCursorLast = SetCursor(hCursorT);

      attrib ^= BITATTREXC;
      do
	{
	  attribFile = rgchDir[ICHATTR];
	  if (attrib & (attribFile | BITATTREXC))
	    {
	      lpch = &rgchDir[ICHFILENAME];
	      if (attribFile & BITATTRDIR)
		{
		  /* Don't include '.' (current directory) in list. */
		  if (*(WORD FAR *)&rgchDir[ICHFILENAME] == 0x002E)
		      continue;
		}
	      LB_CreateLBLine(plb -> wFileDetails, (LPSTR)rgchDir, (LPSTR)Buffer);
	      result = AddString(plb, (LPSTR)Buffer);
	    }
	}
      while (result >= -1 && !FNext(rgchDir, attrib));

      if (hCursorT)
          SetCursor(hCursorLast);
    }
}
  /* If drive bit set, include drives in the list. */
  if (result != LB_ERRSPACE && (attrib & BITATTRDRIVE))
    {
      rgchDir[0] = '[';
      rgchDir[1] = rgchDir[3] = '-';
      rgchDir[4] = ']';
      rgchDir[5] = 0;

      iDriveSave = GetCurrentDrive();
      cDrives = SetCurrentDrive(0);
      for (iDrive=0; iDrive < cDrives; iDrive++)
	{
	  SetCurrentDrive(iDrive);
	  if (GetCurrentDrive() == iDrive && (int)InquireSystem(1, iDrive))
	    {
	      rgchDir[2] = (char)('A' + iDrive);
	      if ((result = InsertString(plb, (LPSTR)AnsiLower((LPSTR)rgchDir), -1)) < 0)
		  break;
	    }
	}
      SetCurrentDrive(iDriveSave);
    }

  if (result == LB_ERRSPACE)
      NotifyOwner(plb, LB_ERRSPACE);

 
  if (fWasVisible)
      SendMessage(plb->hwndCtl, WM_SETREDRAW, (WPARAM)TRUE, 0L);

  LBShowHideScrollBars(plb);
   CheckRedraw(plb, FALSE, 0);

  if (result != LB_ERRSPACE)
      /* Return index of last item in the listbox. We can't just return
	 result because that is the index of the last item added which may
	 be in the middle somewhere if the LBS_SORT style is on. */
      return(plb->cMac-1);
  else
      return(result);
}

/*
 *  LBInsertFile() -
 *
 *  Yet another CraigC shell hack... This responds to LB_ADDFILE messages
 *  sent to directory windows in the file system as a response to the
 *  WM_FILESYSCHANGE message.  That way, we don't reread the whole
 *  directory when we copy files.
 */
int FAR PASCAL LbInsertFile(
    register PLBIV plb,
    LPSTR lpFile)
{
    char Buffer[129];
    char rgchDir[CCHDIR];
    register int result = -1;

    if (!FFirst(rgchDir,lpFile,0x000F))
      {
	LB_CreateLBLine(plb->wFileDetails,(LPSTR)rgchDir,(LPSTR)Buffer);
	result = AddString(plb, (LPSTR)Buffer);
      }

    if (result == LB_ERRSPACE)
	NotifyOwner(plb, result);

    CheckRedraw(plb, FALSE, 0);
    return result;
}

/************************************************************************/
/*                                                                      */
/*      LB_CreateLBLine()                                               */
/*        This creates a character string that contains all the required*/
/*        details of a file;( Name, Size, Date, Time, Attr)             */
/*                                                                      */
/************************************************************************/

void  NEAR PASCAL LB_CreateLBLine(wLineFormat, lpFileInfo, lpBuffer)

WORD  wLineFormat;
LPSTR  lpFileInfo;
LPSTR   lpBuffer;

{
    BYTE        bAttribute;
    LPSTR       lpch;


    lpch = lpBuffer;
    
    bAttribute = *(LPSTR)(lpFileInfo + ICHATTR);
    if(bAttribute & BITATTRDIR)  /* Is it a directory */
	*lpch++ = '[';
	
    /* Copy the file name */
    lstrcpy(lpch, (LPSTR)(lpFileInfo + ICHFILENAME));
    lpch += lstrlen(lpch);

    if(bAttribute & BITATTRDIR)  /* Is it a directory */
	*lpch++ = ']';

    *lpch = '\0';

    OemToAnsi((LPSTR)lpBuffer, (LPSTR)lpBuffer);

    /* Check if Lower case is reqired */
    if(!(wLineFormat & LBD_UPPERCASE))
	AnsiLower((LPSTR)lpBuffer);


    /* Check if Size is required */
    if(wLineFormat & LBD_SIZE)
    {
	*lpch++ = TABCHAR;
	if(!(bAttribute & BITATTRDIR))
	    lpch += LB_PutSize(*(DWORD FAR *)(lpFileInfo + ICHSIZE), lpch);
    }
    
    /* Check if Date stamp is required */
    if(wLineFormat & LBD_DATE)
    {
	*lpch++ = TABCHAR;
	lpch += LB_PutDate(*(WORD FAR *)(lpFileInfo + ICHDATE), lpch);
    }
    
    /* Check if Time stamp is required */
    if(wLineFormat & LBD_TIME)
    {
	*lpch++ = TABCHAR;
	lpch += LB_PutTime(*(WORD FAR *)(lpFileInfo + ICHTIME), lpch);
    }
    
    /* Check if Attribute is required */
    if(wLineFormat & LBD_ATTRIBUTE)
    {
	*lpch++ = TABCHAR;
	lpch += LB_PutAttributes((WORD)bAttribute, lpch);
    }
  
    *lpch = '\0'; /* Null terminate */
}


/************************************************************************/
/*                                                                      */
/*      LB_CreateStr()                                                  */
/*              This picks up the values in wValArray, converts them in */
/*      into a string seperated by the 'bSeperator; wCount is the       */
/*      number of items in the wValArray[];                             */
/*                                                                      */
/************************************************************************/

int  NEAR PASCAL LB_CreateStr(wValArray, bSeperator, wCount, lpOutStr) 

WORD    FAR * wValArray;
BYTE    bSeperator;
WORD    wCount;
LPSTR   lpOutStr;

{
	int i;
	char  TempStr[20];
	LPSTR  lpInStr;
	LPSTR  lpStr;
	WORD   wTempVal;

	lpInStr = lpOutStr;
	lpStr = (LPSTR)TempStr;
	for(i = 0; i < (int)wCount; i++)
	{
	   /* This assumes that the values are of two digits only */
	   *lpStr++ = (char)((wTempVal = *(wValArray + i))/10  + '0');
	   *lpStr++ = (char)((wTempVal % 10) + '0');
	   if(i < (int)(wCount - 1))
		*lpStr++ = bSeperator;
	}
	*lpStr = '\0';

	lpStr = (LPSTR)TempStr;
	if(*lpStr == '0')
	{
	    *lpInStr++ = ' ';
	    *lpInStr++ = ' ';  /* Suppress leading zero by two blanks */
	    lpStr++;
	}
	lstrcpy(lpInStr, lpStr);

	return(lstrlen(lpOutStr));
}

/************************************************************************/
/*                                                                      */
/*   LB_FormDate()                                                      */
/*      This routine should find out the format of the date display     */
/*      and fill the wValArray with values in the right                 */
/*      order of display;                                               */
/* NOTE: Currently it assumes mm-dd-yy format;                          */
/*                                                                      */
/************************************************************************/
void  LB_FormDate(wDay, wMonth, wYear, wValArray)

WORD   wDay;
WORD   wMonth;
WORD   wYear;
WORD   FAR * wValArray;

{
	/* This makes use of the current format required */
	/* Currently it assumes mm-dd-yy format */
	*wValArray++ = wMonth;
	*wValArray++ = wDay;
	*wValArray = (wYear + 80) % 100;
}

/************************************************************************/
/*                                                                      */
/*   LB_PutDate()                                                       */
/*              This adds the date stamp to the line.                   */
/*                                                                      */
/************************************************************************/

int  NEAR PASCAL  LB_PutDate(wDate, lpStr)

WORD    wDate;
LPSTR   lpStr;

{
	WORD   wValArray[3];

	LB_FormDate((wDate & DATEMASK),         /* Date */
			    (wDate & MONTHMASK) >> 5,   /* Month */
			    (wDate >> 9),    /* Year */
			    (WORD FAR *)wValArray);
	return(LB_CreateStr((WORD FAR *)wValArray, (BYTE)DATESEPERATOR, 3, lpStr));
}
			    
/************************************************************************/
/*                                                                      */
/*   LB_PutTime()                                                       */
/*      This adds a time stamp to the string                            */
/*                                                                      */
/************************************************************************/

int  NEAR PASCAL  LB_PutTime(wTime, lpStr)

WORD   wTime;
LPSTR  lpStr;

{
	WORD   wValArray[2];
	BOOL   fTwentyFourHrFormat = FALSE;  /* Assume 12 hr format */
	int    iLen = 0;
	WORD   wTag = 0;
	WORD   wHours;

	wHours = (wTime >> 0x0B);

	if(!fTwentyFourHrFormat)    
	{
	   wTag = 1;   /* Assume am */
	   if(wHours >= 12)
	   {
		wHours -= 12;
		wTag = 2;    /* It is pm */
	   }

	   if(!wHours)
		wHours = 12;  /* 0hr is made 12 hr */
	}

	wValArray[0] = wHours;
	wValArray[1] = ((wTime & MINUTEMASK) >> 5);
	wValArray[2] = (wTime & SECONDSMASK) << 1;

	iLen = LB_CreateStr((WORD FAR *)wValArray, (BYTE)TIMESEPERATOR, 
								3, lpStr);

	lpStr += iLen;

	if(wTag)
	{
	    *lpStr++ = ' ';
	    lstrcpy(lpStr, (LPSTR)pTimeTagArray[wTag - 1]);
	    iLen = iLen + 1 + lstrlen((LPSTR)pTimeTagArray[wTag - 1]);
	}

	return(iLen);
}

/************************************************************************/
/*                                                                      */
/*   LB_PutAttributes()                                                 */
/*              This added the attributes to the string                 */
/*                                                                      */
/************************************************************************/

int  NEAR  PASCAL LB_PutAttributes(wAttribute, lpStr)

WORD  wAttribute;
LPSTR lpStr;
{
     BYTE  bFileInfo;
     int   i;

     bFileInfo = (BYTE)(wAttribute << 2);

     for(i = 0; i <= 3; i++)
     {
	*lpStr++ = (BYTE)((bFileInfo & 0x80) ? szAttr[i] : '-');
	if(i ==0)
		bFileInfo <<= 3;  /* Skip next two bits */
	else
		bFileInfo <<= 1;  /* Goto next bit */
     }

     return(4);
}

/************************************************************************/
/*                                                                      */
/*                                                                      */
/*   LB_PutSize()                                                       */
/*                                                                      */
/*                                                                      */
/*                                                                      */
/************************************************************************/

int  NEAR  PASCAL LB_PutSize(dwSize, lpOutStr)

DWORD  dwSize;
LPSTR  lpOutStr;
{
	char  szNumber[20];
	int   iNoOfBlanks;
	LPSTR  lpStr;

	lpStr = lpOutStr;

	/* Convert it into string
	 * must use wVsprintf since PLM calling... */
	wvsprintf((LPSTR)szNumber, (LPSTR)"%lu", (LPSTR)&dwSize);

	/* Right justify the string; Two blanks for every digit! */
	iNoOfBlanks = (MAXDIGITSINSIZE - lstrlen((LPSTR)szNumber)) << 1;

	while(iNoOfBlanks--)
	    *lpStr++ = ' ';

	/* Copy the Size String */
	lstrcpy(lpStr, (LPSTR)szNumber);

	return(lstrlen(lpOutStr));
}

