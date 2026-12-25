/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   NEWDLG.c                                    *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  New common dialog interface                 *
*   date:   12/23/90 @ 15:12                            *
*                                                       *
********************************************************/

#define NOWINSTYLES      
#define NODRAWFRAME      
#define NOKEYSTATES      
#define NOSOUND      
#define NOCOMM      
#define NOKANJI      
#define NOHELP           
#define NOPROFILER        
#define	PRINTERDLG
 
#include <windows.h>
#include "dlgs.h"
#include "pbrush.h"
#include "pbserver.h"

/* variables for the new File Open,File SaveAs and Find Text dialogs */
OPENFILENAME OFN;

char szTemplate [CAPTIONMAX];
char szTitle    [CAPTIONMAX];
char szFileName [_MAX_PATH];
char szLastDir	[_MAX_PATH];
char szSaveFilter[FILTERMAX * 6];    /* default filter spec. for above    */
char szOpenFilter[FILTERMAX * 4];
char szColorFilter[FILTERMAX * 2];
char szCustFilterSpec[FILTERMAX];     /* buffer for custom filters created */

/* captions for dialog boxes with DS_MODALFRAME ATTRIBUTES */
static int DialogCaption[] = { IDSSaveAs, IDSFileOpen, IDSPasteFrom,
                               IDSCopyTo, IDSGetColors, IDSSaveColors };
static int Dialog[]        = { FileSave, FileOpen, FileOpen,
                               FileSave, FileOpen, FileSave };
static char *Filter[]      = { szSaveFilter, szOpenFilter, szOpenFilter,
                               szSaveFilter, szColorFilter, szColorFilter };

static char *OpenExt[] = { "*.BMP;*.DIB", "*.MSP", "*.PCX", "*.*" };
static char OpenExtDef[4] = { '\0' };
static char *SaveExt[] = { "*.PCX", "*.BMP", "*.BMP", "*.BMP", "*.BMP" };
static char *ColorExt[] = { "*.PAL" };

extern WORD wFileType;
extern int fileMode;
extern char *namePtr, *pathPtr;
extern int DlgCaptionNo;
extern BITMAPFILEHEADER_VER1 BitmapHeader;
extern RECT pickRect;
extern int imagePlanes, imagePixels;
extern int imageWid, imageHgt;

void LoadFilters(char *pszFilter, int Id[], char *Extension[]);
void ParseFileName(LPSTR szTemp);

BOOL PRIVATE MyStrChr(char *s, char *t)
{
   char *pt;

   for( ; *s; ++s)
      for(pt = t; *pt; ++pt)
         if(*s == *pt)
            return TRUE;

   return FALSE;
}

BOOL PUBLIC InitNewDialogs(HANDLE hInst) {
    /* construct default filter string in the required format for
     * the new FileOpen and FileSaveAs dialogs.  Pretty brutish...
     */
    static int OpenIds[] = { IDS_BMPFILTER, IDS_MSPFILTER, IDS_PCXFILTER,
	  IDS_ALLFILTER, 0 };
    static int ColorIds[] = { IDS_COLORFILTER, 0 };
    static int SaveIds[] = { IDS_PCXFILTER, IDS_MONOBMPFILTER,
	  IDS_16COLORFILTER, IDS_256COLORFILTER, IDS_24BITFILTER, 0 };

    LoadFilters(szOpenFilter, OpenIds, OpenExt);
    LoadFilters(szColorFilter, ColorIds, ColorExt);
    LoadFilters(szSaveFilter, SaveIds, SaveExt);

    *szCustFilterSpec = '\0';

    /* init. some fields of the OPENFILENAME struct used by fileopen and
     * filesaveas
     */
    OFN.lStructSize       = sizeof(OPENFILENAME);
    OFN.hInstance         = hInst;
    OFN.nMaxCustFilter    = FILTERMAX;
    OFN.nFilterIndex	  = 1;
    OFN.nMaxFile	  = _MAX_PATH;
    OFN.lpfnHook          = MakeProcInstance(FileDialog, hInst);
    OFN.lCustData         = 0L;
    OFN.lpstrDefExt       = OpenExtDef;

    return TRUE;
}


void ParseFileName(LPSTR pszFullName) {
    LPSTR pszFileName;
    LPSTR pszBackslash;

    /* Locate the last backslash.  "C:<filename>" isn't possible. */
    pszBackslash = NULL;
    pszFileName = pszFullName;
    while (*pszFileName) {
        if (*pszFileName == '\\')
            pszBackslash = pszFileName;
	pszFileName = AnsiNext(pszFileName);
    }

    /* Save away the file name and path */
    if (pszBackslash) {
        *pszBackslash = 0;
        lstrcpy(pathPtr, pszFullName);
        lstrcpy(namePtr, pszBackslash + 1);
        *pszBackslash = '\\';
    } else {
        *pathPtr = 0;
        lstrcpy(namePtr, pszFullName);
    }
}


BOOL NEAR PASCAL GetExtFromInd(int i)
{
  LPSTR lpstrFilter;

  /* Skip to the appropriate filter */
  lpstrFilter = OFN.lpstrFilter;
  goto CheckFilter;

  do
    {
      lpstrFilter += lstrlen(lpstrFilter)+1;
      lpstrFilter += lstrlen(lpstrFilter)+1;

CheckFilter:
      if (!*lpstrFilter)
	  return(FALSE);
    } while (i--) ;

  /* If we got to the filter, retrieve the extension */
  /* Skip past the "*." */
  lpstrFilter += lstrlen(lpstrFilter)+3;

  /* Copy the extension, if not wildcard. */
  if (*lpstrFilter == '*')
      return(FALSE);

  for (i=0; i<3; ++i, ++lpstrFilter)
    {
      if (!*lpstrFilter || *lpstrFilter==';')
	  break;
      OpenExtDef[i] = *lpstrFilter;
    }
  OpenExtDef[i] = '\0';

  return(TRUE);
}


static void NEAR PASCAL DisplayFileInfo(HWND hDlg)
{
  char s[_MAX_PATH];
  int i;

  if (!GetDlgItemText(hDlg, edt1, s, FILENAMElen - 1))
      return;
  AnsiUpper(s);

  switch (DlgCaptionNo)
    {
      case COPYTO:
	BitmapHeader.wid = abs(pickRect.right - pickRect.left + 1);
	BitmapHeader.hgt = abs(pickRect.bottom - pickRect.top + 1);
	BitmapHeader.planes = (BYTE) imagePlanes;
	BitmapHeader.bitcount = (BYTE) imagePixels;
	i = 1;
	break;

      case FILESAVE:
	BitmapHeader.wid = imageWid;
	BitmapHeader.hgt = imageHgt;
	BitmapHeader.planes = (BYTE)imagePlanes;
	BitmapHeader.bitcount = (BYTE)imagePixels;
	i = 1;
	break;

      default:
	if (MyStrChr(s, "*?"))       /* Wild card... */
	    return;

	switch (GetFileType(s))
	  {
	    case BITMAPFILE:
	    case BITMAPFILE4:
	    case BITMAPFILE8:
	    case BITMAPFILE24:
		i = GetBitmapInfo(hDlg);
		break;

	    case MSPFILE:
		i = GetMSPInfo(hDlg);
		break;

	    default:
		i = GetInfo(hDlg);
		break;
	  }
	break;
    }

  if (i)
    {
      i = wFileType;
      wFileType = ((DlgCaptionNo == COPYTO) || (DlgCaptionNo == FILESAVE))
					   ? BITMAPFILE
					   : GetFileType(s);
      DoDialog(INFOBOX, hDlg, InfoDlg);
      wFileType = i;
    }
}


/* Change the extension on a file name in the save dialog box
 */
void NEAR PASCAL NewExtension(HWND hDlg, int i)
{
  char szName[_MAX_PATH];

  GetDlgItemText(hDlg, edt1, szName, sizeof(szName));
  ReplaceExtension(szName, i);
  SetDlgItemText(hDlg, edt1, szName);
}


/* This is now a subclass of the standard file dialog routine */
BOOL FAR PASCAL FileDialog(HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{
  int i;

  switch (message)
    {
      case WM_COMMAND:
	switch (wParam)
	  {
	    case cmb1:
	      if (HIWORD(lParam) == CBN_SELCHANGE)
		{
		  GetExtFromInd(i=(int)SendDlgItemMessage(hDlg, cmb1,
			CB_GETCURSEL, 0, 0L));

		  if (DlgCaptionNo==COPYTO || DlgCaptionNo==FILESAVE)
		      NewExtension(hDlg, i);
		}
	      break;

	    case IDINFO:
	      DisplayFileInfo(hDlg);
	      break;
	  }
	break;

      case WM_INITDIALOG:
	switch (DlgCaptionNo)
	  {
	    case COLORLOAD:
	    case COLORSAVE:
	      EnableWindow(GetDlgItem(hDlg, IDINFO), FALSE);
	      break;

	    default:
	      break;
	  }
	return TRUE;
	break;

      default:
	return FALSE;
    }

  return FALSE;
}

BOOL PUBLIC DoFileDialog(int id, HWND hwnd) {
    REGISTER BOOL result;
    char szTemp[_MAX_PATH];

#ifdef BLOCKONMSG
    EnterMsgMode();
#endif
    /* Set up dialog specific items (title, default filter, ...) */
    LoadString(hInst, DialogCaption[DlgCaptionNo], szTitle, CAPTIONMAX - 1);
    OFN.hwndOwner      = hwnd;
    OFN.lpTemplateName = (LPSTR)MAKEINTRESOURCE(Dialog[DlgCaptionNo]);
    OFN.lpstrFilter    = (LPSTR)Filter[DlgCaptionNo];
    OFN.lpstrTitle        = (LPSTR)szTitle;
    OFN.lpstrFileTitle    = NULL;
    OFN.lpstrCustomFilter = (LPSTR)szCustFilterSpec;
    OFN.lpstrInitialDir   = (LPSTR)szLastDir;
    OFN.Flags             = OFN_ENABLETEMPLATE | OFN_ENABLEHOOK | 
                            OFN_HIDEREADONLY;

    OFN.nFilterIndex = 1;

    switch (DlgCaptionNo) {
	case FILELOAD:
        case PASTEFROM:
            switch (wFileType) {
                case MSPFILE:
		  OFN.nFilterIndex = 2;
		  break;

                case PCXFILE:
		  OFN.nFilterIndex = 3;
		  break;
            }

	    /* Fall through */
        case COLORLOAD:
            OFN.Flags   |= OFN_FILEMUSTEXIST;
            break;

	case COPYTO:
        case FILESAVE:
	    {
	      HDC hDC;
	      WORD twFileType;

	      if (hDC = GetWindowDC(pbrushWnd[PAINTid])) {
		  twFileType = GetImageFileType(GetDeviceCaps(hDC, BITSPIXEL)
			* GetDeviceCaps(hDC, PLANES));
		  ReleaseDC(pbrushWnd[PAINTid], hDC);
	      } else
		  twFileType = 1;

	      if (wFileType > twFileType
		    && BITMAPFILE <= wFileType && wFileType <= BITMAPFILE24)
		  wFileType = twFileType;
	    }

            /* Set the correct filter index */
            OFN.nFilterIndex = wFileType + 1;

	    /* Fall through */
        case COLORSAVE:
            OFN.Flags   |= OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
            break;
    }

    GetExtFromInd(LOWORD(OFN.nFilterIndex)-1);

    /* Retrieve the starting file name */
    if (vfIsLink)
        lstrcpy(szTemp, namePtr);
    else
        *szTemp = '\0';

    OFN.lpstrFile      = (LPSTR)szTemp;

DoFileDialogAgain:
    result = ((Dialog[DlgCaptionNo] == FileOpen)
		? GetOpenFileName((LPOPENFILENAME)&OFN)
                : GetSaveFileName((LPOPENFILENAME)&OFN));

    if (CommDlgExtendedError())
	SimpleMessage(IDSNotEnufMem, NULL, MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);

    if (result) {
        ParseFileName((LPSTR)szTemp);

	switch (id) {
            case LOADBOX:
                switch (OFN.nFilterIndex) {
                    case 2: wFileType = MSPFILE; break;
                    case 3: wFileType = PCXFILE; break;
                    default: wFileType = GetFileType(szTemp); break;
                }
                break;

            case SAVEBOX:
		/* Don't allow saving of MSP files */
                if (LOWORD(OFN.nFilterIndex) >= 1
		      && LOWORD(OFN.nFilterIndex) <= 5)
                    wFileType = (WORD)OFN.nFilterIndex - 1;
                else
                    wFileType = GetFileType(szTemp);

		/* Fall through */
	    case CLRSVBOX:
		if (!SaveFileNameOK(pathPtr, namePtr)) 
		  {
		    lstrcpy(szTemp, namePtr);
		    goto DoFileDialogAgain;
		  }
                break;

            default:
                break;
        }
    }

    return result;
}

void LoadFilters(char *pszFilter, int Id[], char *Extension[]) {
    while (*Id) {
        LoadString(hInst, *Id, pszFilter, FILTERMAX);
        pszFilter += lstrlen ((LPSTR)pszFilter);
        *pszFilter++ = ' ';
        *pszFilter++ = '(';
        lstrcpy((LPSTR)pszFilter, (LPSTR)*Extension);
        pszFilter += lstrlen ((LPSTR)pszFilter);
        *pszFilter++ = ')';
        *pszFilter++ = 0;
        lstrcpy((LPSTR)pszFilter, (LPSTR)*Extension);
        pszFilter += lstrlen((LPSTR)pszFilter) + 1;

        Id++; Extension++;
    }
    *pszFilter = '\0';
}
