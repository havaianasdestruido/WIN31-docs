/*  FILECOPY.C
**
**  Copyright (C) Microsoft, 1990, All Rights Reserved.
**
**  Control Panel Applet for installing installable driver.
**
**  This file contains hooks to SULIB, COMPRESS libraries, and the dialogs
**  from the display applet to prompt for insert disk, error action...
**
**  Note SULIB.LIB, COMPRESS.LIB, SULIB.H come from the display applet
**  and are updated here if/when updated there.
**
**  History:
**
**      Sat Oct 27 1990 -by- MichaelE
**          Munged from display applet's DLG.C.
**
*/

#include <windows.h>
#include <mmsysver.h>
#include <string.h>
#include <mmsystem.h>
#include "drivers.h"
#include "sulib.h"
#include <cphelp.h>

#define FC_ERROR_LOADED_DRIVER  0x80
#define CURRENT                 -1
#define NEW                      1

static char     szBlowAway[]    = "blowaway";
static char     bufTmp[MAXSTR];
static char	szErrMsg[MAXSTR];
static char     cDisk;
static LPSTR    szEdit;
static BOOL     bDriverCopy = NEW;
static char     szOemDisks[] = "oemdisks";
static char     szDisks[] = "disks";

void  NEAR PASCAL MakeValidDir              (LPSTR);
BOOL  FAR  PASCAL wsInfParseInit            (void);
int   NEAR PASCAL fDialog                   (int, HWND, DLGPROC);
WORD  NEAR PASCAL wsCopyError               (int, LPSTR);
WORD  NEAR PASCAL wsInsertDisk              (int, LPSTR);
BOOL  FAR  PASCAL _loadds wsDiskDlg         (HWND, UINT, WPARAM, LPARAM);
BOOL  FAR  PASCAL _loadds wsExistDlg        (HWND, UINT, WPARAM, LPARAM);

/* 
*  Load the description from the exe header.  Pass NULL for pIDriver
*  to allocate and return space for Description text for the file
*  idicated by the global szFile
*/
int NEAR PASCAL LoadDesc(PIDRIVER pIDriver, PSTR pstrKey, PSTR pstrDesc)
{
    PSTR        pstr;
    OFSTRUCT    of;
    PINF        pinf;
    static char	szProfileString[MAX_INF_LINE_LEN];
    PSTR        pstrFile = pIDriver->szFile;

    //
    //-jyg- Let's look in the setup.inf first!
    //

    for (pinf = infFindSection(NULL, szMDrivers); pinf; pinf = infNextLine(pinf)) 
    {
            infParseField(pinf, 1, szProfileString); // compare filename

            if (lstrcmpi(FileName(pstrFile), FileName(szProfileString)) == 0) 
            {
                infParseField(pinf, 3, pstrDesc); // get Description Field
		if (OpenFile(pstrFile, &of, OF_EXIST) >= 0)	
			return(DESC_INF);
		else
			return(DESC_NOFILE);			
            }
    }
        
    //
    // As a last resort, look at the description in the exehdr
    //

    if (OpenFile(pstrFile, &of, OF_EXIST) == -1)

	    return(DESC_NOFILE);
    else 
            if (!GetExeInfo(of.szPathName, szProfileString, MAXSTR, GEI_DESCRIPTION))
	    {
		*pstrDesc = NULL;
		return(DESC_EXE);	
            }
	    else    
	    {	
                // There is EXEHDR information Parse according to driver spec
                pstr = szProfileString;
                while (*pstr && *pstr++ != ':'); // skip type information
                lstrcpy ( pstrDesc, pstr );
		return(DESC_EXE);
            }
}


void NEAR PASCAL MakeValidDir(LPSTR szDir)
{
    if (lstrlen(szDir) <= 2)
        lstrcat(szDir, "\\");
}


//
// Initialize the SULIB library stuff which loads the setup.inf file
// into RAM and parses it all over the place.
//
BOOL FAR PASCAL wsInfParseInit(void)
{
    OFSTRUCT    os;
    PINF        pinf, pEnd;
    HANDLE      hInf;
    LONG        lSize;
    char        szNoInf[MAXSTR];
    int         iDrive;
    static BOOL bChkCDROM = FALSE;
    // put up an hour glass here
    wsStartWait();

    if (OpenFile(szSetupInf, &os, OF_EXIST) == -1) {

        wsEndWait();
	LoadString(myInstance, IDS_NOINF, szNoInf, sizeof(szNoInf));
        MessageBox(hMesgBoxParent, szNoInf, szDrivers, MB_OK | MB_ICONEXCLAMATION);
        return FALSE;
    }

    if (pinf = infOpen(os.szPathName)) {

        // now, lets try to shrink this.

        pEnd = infFindSection(NULL, szBlowAway);

        if (pEnd) {

            *pEnd++ = 0;            // terminate the inf buffer
            *pEnd++ = 0;
            *pEnd++ = 26;           // ctrl-z ( EOF )

            lSize = (LONG)(pEnd - pinf);

            hInf = (HANDLE)HIWORD(pinf);

            if (hInf = GlobalReAlloc(hInf, lSize, 0)) {

                // set global default pinf pointer

                infSetDefault((PINF)MAKELONG(0, hInf));
            }
        }
    }

    wsEndWait();

    GetWindowsDirectory(szSetupPath, sizeof(szSetupPath));

    if (bChkCDROM == FALSE)
	 {
		 // use the cdrom drive as the default drive (if there is one)
		 for ( iDrive=0; iDrive<26; iDrive++ )
			 if ( IsCDROMDrive(iDrive) )
			 {
				 szDirOfSrc[0] += iDrive;
				 break;
			 }
		 bChkCDROM = TRUE;
	 }	
    lstrcpy(szDiskPath, szDirOfSrc);

    return TRUE;
}


/*----------------------------------------------------------------------------*\
|   wsStartWait()                                                              |
|                                                                              |
|   Turn the WinSetup cursor to a hour glass                                   |
|                                                                              |
\*----------------------------------------------------------------------------*/
void NEAR PASCAL wsStartWait()
{
    SetCursor(LoadCursor(NULL,IDC_WAIT));
}

/*----------------------------------------------------------------------------*\
|   wsEndWait()                                                                |
|                                                                              |
|   Turn the WinSetup cursor back to what it was                               |
|                                                                              |
\*----------------------------------------------------------------------------*/
void NEAR PASCAL wsEndWait()
{
    SetCursor(LoadCursor(NULL,IDC_ARROW));
}



/*----------------------------------------------------------------------------*\
|   fDialog(id,hwnd,fpfn)                                                      |
|                                                                              |
|   Description:                                                               |
|       This function displays a dialog box and returns the exit code.         |
|       the function passed will have a proc instance made for it.             |
|                                                                              |
|       this also handles special keyboard input by calling CheckSpecialKeys() |
|                                                                              |
|                                                                              |
|   Arguments:                                                                 |
|       id              resource id of dialog to display                       |
|       hwnd            parent window of dialog                                |
|       fpfn            dialog message function                                |
|                                                                              |
|   Returns:                                                                   |
|       exit code of dialog (what was passed to EndDialog)                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
int NEAR PASCAL fDialog(int id, HWND hwnd, DLGPROC fpfn)
{
    return ( (int)DialogBox(myInstance, MAKEINTRESOURCE(id), hwnd, fpfn) );
}


/*----------------------------------------------------------------------------*\
|                                                                              |
| wsCopyError()                                                                |
|                                                                              |
|   Handles errors, as the result of copying files.                            |
|                                                                              |
|   this may include net contention errors, in witch case the user must        |
|   retry the operation.                                                       |
|                                                                              |
\*----------------------------------------------------------------------------*/
WORD NEAR PASCAL wsCopyError(int n, LPSTR sz)
{
    PSTR pstrBuf;
    static char szFile[MAXSTR];
    char *pstrFileName;    
    int i = 0;
    
    // We do not want to report any errors that occur while installing 
    // related drivers
		    
    if (bCopyingRelated)
	 return(FC_ABORT);	  
	  
	    
    lstrcpy(szFile, sz);          // in case our DS moves in loadstring()
    while (szFile[i])
    {
	if (szFile[i] == ':' || szFile[i] == '\\')
	   pstrFileName = &szFile[++i];
        i++;
    }

    pstrBuf = (PSTR)LocalAlloc(LPTR, MAXSTR);

    // check for out of disk space

    if (n == ERROR_DISKFULL) 

       LoadString(myInstance, IDS_OUTOFDISK, pstrBuf, MAXSTR);

    else
       if (n == FC_ERROR_LOADED_DRIVER)    // When a copy is done on a file 
                                           // that is currently loaded by the
				           // system. n returned by 
					   // VerInstallFile
       {
          int iIndex;
	  BOOL bFound = FALSE;
          PIDRIVER pIDriver;
	  
          iIndex = (int)SendMessage(hlistbox, LB_GETCOUNT, 0, 0L);
          while ( iIndex-- > 0  && !bFound)
          if ( (int)(pIDriver = (PIDRIVER)SendMessage(hlistbox, LB_GETITEMDATA, iIndex, 0L)) != LB_ERR)
	  {
	     if (!lstrcmpi(pIDriver->szFile, pstrFileName))
	     {
		  char sztemp[MAXSTR];
		  
		  LoadString(myInstance, IDS_FILEINUSEREM, sztemp, sizeof(sztemp));
		  wsprintf(pstrBuf, sztemp, (LPSTR)pIDriver->szDesc);
		  bFound = TRUE;
             }
          }
          if (!bFound)
	  {
	      iRestartMessage = IDS_FILEINUSEADD;
              DialogBox(myInstance, 
  		      MAKEINTRESOURCE(DLG_RESTART), hMesgBoxParent, RestartDlg);
	      LocalFree((HANDLE)pstrBuf);	      
              return(FC_ABORT);
          }
	      
       }
       else
         LoadString(myInstance, IDS_UNABLE_TOINSTALL, pstrBuf, MAXSTR);
    DOUTX(pstrBuf); 
    MessageBox(hMesgBoxParent, pstrBuf, szFileError, MB_OK | MB_ICONEXCLAMATION  | MB_TASKMODAL);
    LocalFree((HANDLE)pstrBuf);
    return (FC_ABORT);
	    
}


/*----------------------------------------------------------------------------*\
|                                                                              |
| wsInsertDisk()                                                               |
|                                                                              |
|   Handles errors, as the result of copying files.                            |
|                                                                              |
\*----------------------------------------------------------------------------*/
WORD NEAR PASCAL wsInsertDisk(int n, LPSTR szSrcPath)
{
    WORD temp;
    cDisk  = (char)n;
    szEdit = szSrcPath;

    bFindOEM = TRUE;
    temp =  (WORD)fDialog(DLG_INSERTDISK, GetActiveWindow(), wsDiskDlg);
    bFindOEM = FALSE;    
    return(temp);
}


/*----------------------------------------------------------------------------*
|   wsDiskDlg( hDlg, uiMessage, wParam, lParam )                               |
|                                                                              |
|   Arguments:                                                                 |
|       hDlg            window handle of about dialog window                   |
|       uiMessage       message number                                         |
|       wParam          message-dependent                                      |
|       lParam          message-dependent                                      |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if message has been processed, else FALSE                         |
|                                                                              |
\*----------------------------------------------------------------------------*/

BOOL FAR PASCAL _loadds wsDiskDlg(HWND hDlg, UINT uiMessage, WPARAM wParam, LPARAM lParam)
{

    switch (uiMessage)
    {
        case WM_COMMAND:
            switch ((WORD)wParam)
            {
		case IDH_DLG_INSERT_DISK:
		   goto DoHelp;
		    
		case IDS_BROWSE:
		   BrowseDlg(hDlg, 3);
                   break;

                case IDOK:
                    // szEdit points to the path that will be retried
                    GetDlgItemText(hDlg, ID_EDIT, szEdit, MAXPATHLEN);
		    RemoveSpaces(szDiskPath, szEdit);
		    lstrcpy(szEdit, szDiskPath);
                    EndDialog(hDlg, FC_RETRY);
		    UpdateWindow(hMesgBoxParent);			    
                    break;

                case IDCANCEL:
                    EndDialog(hDlg, FC_ABORT);
                    break;
            }
            return TRUE;

        case WM_INITDIALOG:
            {
            /*
             *  now look in the [disks] section for the disk name
             *  the disk name is the second field.
             */
            char ach[2];
            char buf[MAXSTR];
            char buf2[MAXSTR];
	    char bufout[MAXSTR];

            ach[0] = cDisk;
            ach[1] = 0;
	
	    infGetProfileString(NULL, szDisks, ach, (LPSTR)buf);
            if (!*buf)	    
              infGetProfileString(NULL, szOemDisks, ach, (LPSTR)buf); 
       
            infParseField(buf, 2, buf2);
	    wsprintf(bufout, szKnown, (LPSTR)buf2, (LPSTR)szDrv);
            SetDlgItemText(hDlg,ID_TEXT,bufout);
            SetDlgItemText(hDlg,ID_EDIT,szEdit);

            return TRUE;
            }
        default:
            if (uiMessage == wHelpMessage) {
DoHelp:
               WinHelp(hDlg, szDriversHlp, HELP_CONTEXT, IDH_DLG_INSERT_DISK);
               return TRUE;
            }
	    else
		return FALSE;
	 break;			   
    }
    return FALSE;
}

/*--------------------------------------------------------------------------
 *
 * this call back only copies it's file if it does not exist in the
 * path.
 *
 *--------------------------------------------------------------------------*/

WORD FAR PASCAL wsCopySingleStatus(int msg, int n, LPSTR szFile)
{
   OFSTRUCT ofs;
   char szFullPath[MAXPATH];
   char szDriverExists[MAXSTR];   
   LPSTR szInFile;
		    
   switch (msg)
    {
        case COPY_INSERTDISK:
            return wsInsertDisk(n, szFile);

        case COPY_ERROR:
            return wsCopyError(n, szFile);

        case COPY_QUERYCOPY:
	    GetSystemDirectory(szFullPath, MAXPATH);
	    if (szFile[1] == ':')
	    {
    		lstrcat(szFullPath, "\\");		    		    
    		lstrcat(szFullPath, &szFile[2]);
		szInFile =  &szFile[2];		
    	    }
	    else		 
	    {
    		lstrcat(szFullPath, "\\");		    
    		lstrcat(szFullPath, szFile);	
		szInFile = szFile;				
            }

	    if (OpenFile(szFullPath, &ofs, OF_EXIST|OF_SHARE_DENY_NONE) >= 0)
	    {
		if (bQueryExist && !bVxd)
		{
			bQueryExist = FALSE;	
			LoadString(myInstance, IDS_DRIVER_EXISTS, szDriverExists, sizeof(szDriverExists));						
			wsprintf(szErrMsg, szDriverExists, (LPSTR)szInFile);						
	                return DialogBox(myInstance, MAKEINTRESOURCE(DLG_EXISTS), hMesgBoxParent, wsExistDlg);
		}
	        else
			return(bDriverCopy);
            }
            break;
                
        case COPY_START:
        case COPY_END:
            SetErrorMode(msg == COPY_START);    // don't crit error on us
            break;

        case COPY_STATUS:
            break;
    }
    return FC_IGNORE;
}


BOOL FAR PASCAL _loadds wsExistDlg(HWND hDlg, UINT uiMessage, WPARAM wParam, LPARAM lParam)
{
    switch (uiMessage)
    {
        case WM_COMMAND:
            switch ((WORD)wParam)
            {
		case ID_CURRENT:             
		    bDriverCopy	= CURRENT;
                    EndDialog(hDlg, CURRENT);
                    break;

                case ID_NEW:
		    bDriverCopy	= NEW;			
                    EndDialog(hDlg, NEW);  
                    break;			
			
                case IDCANCEL:			
                    EndDialog(hDlg, 0);  // Cancel
                    break;			
            }
            return TRUE;

        case WM_INITDIALOG:
            SetDlgItemText(hDlg, ID_STATUS2, szErrMsg);		
            return TRUE;

	default:
	 break;
    }
    return FALSE;
}

VOID NEAR PASCAL RemoveSpaces(LPSTR szPath, LPSTR szEdit)
{

	int i = 0, j = 0;

        while (szEdit[i] == ' ')
		i++;

	while (szEdit[i] != ' ' && szEdit[i])
	   szPath[j++] = szEdit[i++];   
   
	szPath[j] = '\0';
}