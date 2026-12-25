/****************************Module*Header******************************\
* Module Name: filedlg.c                                                *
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

#define NOWINSTYLES      
#define NODRAWFRAME      
#define NOKEYSTATES      
#define NOATOM      
#define NOSOUND      
#define NOCOMM      
#define NOKANJI      
#define NOHELP           
#define NOPROFILER        
 
#include <windows.h>
#include "pbrush.h"

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#endif

/* These should remain in uppercase because ReplaceExtension depends on that
 */
static char szStarDotPCX[] = "*.PCX";
static char szStarDotBMP[] = "*.BMP";
static char szStarDotMSP[] = "*.MSP";
static char *szWildExt[] =
  {
    szStarDotPCX, szStarDotBMP, szStarDotBMP, szStarDotBMP, szStarDotBMP,
    szStarDotMSP
  } ;

#if 0
static RECT origRect;
/* captions for dialog boxes with DS_MODALFRAME ATTRIBUTES */
static int DialogCaption[] = { IDSSaveAs, IDSFileOpen, IDSPasteFrom,
                               IDSCopyTo, IDSGetColors, IDSSaveColors };
#endif

extern WORD wFileType;
extern int fileMode;
extern char *namePtr, *pathPtr, *wildCard;
extern int DlgCaptionNo;
extern BITMAPFILEHEADER_VER1 BitmapHeader;
extern RECT pickRect;
extern int imagePlanes, imagePixels;
extern HANDLE hInst;



WORD GetFileType(LPSTR lpFilename)
{
   DWORD dwExtVal;
   LPSTR lpStr;

   lpStr = lpFilename + lstrlen(lpFilename);
#ifdef DBCS
   while (lpStr > lpFilename && *lpStr != '.')
      lpStr = AnsiPrev(lpFilename,lpStr);
#else
   while (lpStr > lpFilename && *lpStr != '.')
      --lpStr;
#endif

   if (!*lpStr++)
      return -1;

   dwExtVal = *((DWORD FAR *) lpStr);
   if (*((DWORD *) (szWildExt[2] + 2)) == dwExtVal || 
       *((DWORD *) "DIB")              == dwExtVal) return BITMAPFILE;
   if (*((DWORD *) (szWildExt[0] + 2)) == dwExtVal) return PCXFILE;
   if (*((DWORD *) (szWildExt[5] + 2)) == dwExtVal) return MSPFILE;

   return -1;
}
 
#define CASE_LOWER -1
#define CASE_NONE 0
#define CASE_UPPER 1

int NEAR PASCAL FindCase(BYTE cTemp)
{
  int nCase = CASE_NONE;

  /* Attempt to match the case of the given string;
   * notice that nCase will not be changed on any punctuation
   * marks
   */
  if (LOBYTE((DWORD)AnsiUpper((LPSTR)MAKEINTRESOURCE(cTemp))) != cTemp)
      nCase = CASE_LOWER;
  if (LOBYTE((DWORD)AnsiLower((LPSTR)MAKEINTRESOURCE(cTemp))) != cTemp)
      nCase = CASE_UPPER;

  return(nCase);
}


void ReplaceExtension(LPSTR lpFilename, WORD wFileType)
{
  LPSTR lpLastBS, lpLastDot;
  int nCase = CASE_NONE;

  for (lpLastBS=lpLastDot=lpFilename; ; lpFilename=AnsiNext(lpFilename))
    {
      switch (*lpFilename)
	{
	  case '\0':
	    goto FoundEnd;

	  case '*':
	  case '?':
	    /* Don't replace the extension on a search spec
	     */
	    return;

	  case '\\':
	  case '/':
	  case ':':
	    lpLastBS = lpFilename;
	    break;

	  case '.':
	    lpLastDot = lpFilename;
	    break;

	  default:
	    if (nCase == CASE_NONE)
		nCase = FindCase((BYTE)*lpFilename);
	    break;
	}
    }
FoundEnd:

  if (lpLastBS < lpLastDot)
    {
      /* Don't add an extension if we have "foo."
       */
      if (!lpLastDot[1])
	  return;

      /* Match the case of the extension if there is one, otherwise
       * match the case of the first letter found (in the default case above)
       */
      nCase = FindCase((BYTE)lpLastDot[1]);
      lpFilename = lpLastDot;
    }

  lstrcpy(lpFilename, szWildExt[wFileType] + 1);
  if (nCase == CASE_LOWER)
      AnsiLower(lpFilename);
}

#if 0
void SetControls(HWND hDlg, WORD wEnable)
{
   EnableWindow(GetDlgItem(hDlg, IDPCX), wEnable);
   EnableWindow(GetDlgItem(hDlg, IDBITMAP), wEnable);
   EnableWindow(GetDlgItem(hDlg, IDBITMAP4), wEnable);
   EnableWindow(GetDlgItem(hDlg, IDBITMAP8), wEnable);
   EnableWindow(GetDlgItem(hDlg, IDBITMAP24), wEnable);
}

void Collapse(HWND hDlg)
{
   RECT buttonRect;

   /* hide the file format options */
   SetControls(hDlg, FALSE);

   GetWindowRect(hDlg, &origRect);
   GetWindowRect(GetDlgItem(hDlg, IDSAVEASTEXT), &buttonRect);
   MoveWindow(hDlg, origRect.left, origRect.top, 
              (buttonRect.left - 5) - origRect.left, 
              origRect.bottom - origRect.top,
              FALSE);
}

void Foldout(HWND hDlg)
{
   /* expose file format options */
   SetControls(hDlg, TRUE);
   MoveWindow(hDlg, origRect.left, origRect.top, 
              origRect.right - origRect.left, 
              origRect.bottom - origRect.top,
              TRUE);

   /* Gray "Options >>" button */
   EnableWindow(GetDlgItem(hDlg, IDOPTIONS), FALSE);   
   SetFocus(GetDlgItem(hDlg, IDPCX + wFileType));
}
#endif


