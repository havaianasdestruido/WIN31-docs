/*  DRIVERS.C
**
**  Copyright (C) Microsoft, 1990, All Rights Reserved.
**
**  Multimedia Control Panel Applet for installing/configuring installable
**  device drivers.  See the ispec doc DRIVERS.DOC for more information.
**
**  History:
**
**      Tue Jul 31 1990 -by- MichaelE
**          Created.
**
**      Thu Oct 25 1990 -by- MichaelE
**          Added restart, horz. scroll, added SKIPDESC reading desc. strings.
**
**      Sat Oct 27 1990 -by- MichaelE
**          Added FileCopy.  Uses SULIB.LIB and LZCOPY.LIB. Finished stuff
**          for case of installing a driver with more than one type.
**
**      May 1991 -by- JohnYG
**          Added and replaced too many things to list.  Better management
**          of removed drivers, correct usage of DRV_INSTALL/DRV_REMOVE,
**          installing VxD's, replaced "Unknown" dialog with an OEMSETUP.INF
**          method, proper "Cancel" method, fixed many potential UAE's.
*/


#include <windows.h>
#include <mmsysver.h>
#include <mmsystem.h>
#include <memory.h>
#include <direct.h>
#include <string.h>
#include <cpl.h>
#include <cphelp.h>

#include "drivers.h"
#include "sulib.h"

typedef struct 
{
	int idIcon;
	int idName;
	int idInfo;
	BOOL bEnabled;
	DWORD dwContext;
	PSTR pszHelp;
} APPLET_INFO;

#define NUM_APPLETS	1
#define OBJECT_SIZE	1024

APPLET_INFO near applets[NUM_APPLETS];
BOOL     bBadOemSetup;
BOOL     bRestart = FALSE;
int      iRestartMessage = 0;
BOOL     bInstallBootLine = FALSE;
BOOL     bCopyVxD;
BOOL	 bFindOEM = FALSE;
BOOL     bRelated = FALSE;
BOOL     bDriversAppInUse;
BOOL     bCopyingRelated;
BOOL     bDescFileValid;
HANDLE   myInstance;
HWND     hlistbox;	
WORD     wHelpMessage;
DWORD    dwContext;
PINF     pinfOldDefault;
char     szPath[128] = {0};  // current path and filename
char     szFile[20]  = {0};  // current filename
char     szType[128] = {0};  // current exehdr description
char     szDriversHlp[24];
char     szLastQuery[20];
char     szSetupInf[18];
char	 szKnown[250];
char     szBoot[6];
char     szRestartDrv[80];
char	 szInstallError[50];
char	 szNoMemory[MAXSTR];    
char     szUnlisted[150];
char     szRelatedDesc[30];
char	 szAppName[26];
char     szDrivers[12];
char     szRemove[12];
char     szControlIni[20];
char     szSysIni[20];
char	 szMIDI[10];
char     szWAVE[10];
char     szMCI[6];
char     szOutOfRemoveSpace[54];
char     szDriversDesc[38];
char     szUserDrivers[38];
char	 szDirOfSrc[MAXPATH];
char     szAddDriver[36];
char     szNoDesc[36];
char     szError[12];
char	 szRemoveOrNot[250];
char     szRemoveOrNotStrict[250];
char     szStringBuf[128];   
char     szMDrivers[38];
char     szFullPath[MAXFILESPECLEN];
char     szSystem[MAXPATH];
char     szOemInf[MAXPATH];
char     aszClose[16];

static   HANDLE   hIList;
static   HANDLE   hWndMain;
static   char     cSpace              = ' ';
static   char     cComma              = ',';
static   char     cNull               = '\0';

DWORD    NEAR PASCAL GetFileDateTime             (LPSTR);
PSTR     NEAR PASCAL GetProfile                  (PSTR,PSTR, PSTR, PSTR, int);
int      NEAR PASCAL AddIDriver                  (HWND, PIDRIVER);
void     NEAR PASCAL AddIDrivers                 (HWND, PSTR, PSTR);
BOOL     NEAR PASCAL InitInstalled               (HWND, PSTR);
BOOL     NEAR PASCAL InitAvailable	         (HWND, int);
void     NEAR PASCAL CloseDrivers		 (HWND);
void	 NEAR PASCAL RemoveAvailable		 (HWND);
BOOL     NEAR PASCAL UserInstalled 		 (PSTR);
BOOL	 FAR  PASCAL _loadds RestartDlg		 (HWND, unsigned, WORD, LONG);
BOOL	 FAR  PASCAL _loadds AddUnlistedDlg      (HWND, unsigned, WORD, LONG);
int      FAR  PASCAL _loadds AvailableDriversDlg (HWND, unsigned, WORD, LONG);
BOOL     FAR  PASCAL _loadds ListInstalledDlg    (HWND, unsigned, WORD, LONG);
LONG     FAR  PASCAL _loadds CPlApplet           (HWND, unsigned, LONG, LONG);
BOOL	 FAR  PASCAL LibMain                (HANDLE hInstance, WORD wHeapSize,
							LPSTR lpszCmdLine);
extern int      NEAR PASCAL FileNameCmp	(char far *, char far *);


#pragma alloc_text(_INIT, LibMain, CPlApplet)

/*  
**  QueryRemoveDrivers()
**
*/
BOOL NEAR PASCAL QueryRemoveDrivers(HWND hDlg, PSTR szKey, PSTR szDesc)
{
    char bufout[MAXSTR];

    if (UserInstalled(szKey))
	 wsprintf(bufout, szRemoveOrNot, (LPSTR)szDesc);
    else
	 wsprintf(bufout, szRemoveOrNotStrict, (LPSTR)szDesc);	 

    return (MessageBox(hDlg, bufout, szRemove, 
	           MB_ICONEXCLAMATION | MB_TASKMODAL | MB_YESNO) == IDYES );
}


/*  
**  GetProfile()
**
**  Get private profile strings, allocating the buffers needed, and increasing
**  the requested buffer size if needed.
*/
PSTR NEAR PASCAL GetProfile(pstrAppName, pstrKeyName, pstrIniFile, pstrRet, iSize)
PSTR pstrAppName, pstrKeyName, pstrIniFile, pstrRet;
int  iSize;
{
    char szNULL[2];
    
    szNULL[0] = NULL;
    GetPrivateProfileString(pstrAppName, (pstrKeyName==NULL) ? NULL : 
        (LPSTR)pstrKeyName, szNULL, pstrRet, iSize, pstrIniFile);
    return(pstrRet);
}


/*
**  AddIDriver()
**
**  Add the passed driver to the Installed drivers list box, return the list
**  box index.
*/
int NEAR PASCAL AddIDriver(hWnd, pIDriver)
HWND        hWnd;
PIDRIVER    pIDriver;
{
    int     iIndex;
    PIDRIVER pIDriverlocal;
    
    iIndex = (int)SendMessage(hWnd, LB_GETCOUNT, 0, 0L);
    while ( iIndex-- > 0)
    if ( (int)(pIDriverlocal = (PIDRIVER)SendMessage(hWnd, LB_GETITEMDATA, iIndex, 0L)) != LB_ERR)
	if (!FileNameCmp(pIDriverlocal->szFile, pIDriver->szFile))
	   return(0);
    
    pIDriver->hDriver        = 0;
    pIDriver->fQueryable     = -1;

    //
    // create the list box item
    //
    if ((iIndex = (int)SendMessage(hWnd, LB_ADDSTRING, 0, 
        (LONG)(LPSTR)pIDriver->szDesc)) != LB_ERR)
        SendMessage(hWnd, LB_SETITEMDATA, iIndex, MAKELONG(pIDriver, 0));

    return(iIndex);
}

/*
**  AddIDrivers()
**
**  Add drivers in the passed key strings list to the Installed Drivers box.
*/
void NEAR PASCAL AddIDrivers(hWnd, pstrKeys, pstrSection)
HWND    hWnd;
PSTR    pstrKeys, pstrSection;
{
    PIDRIVER    pIDriver;
    HWND        hWndInstalled;
    PSTR        pstrKey;
    PSTR        pstrDesc;

    hWndInstalled = GetDlgItem(hWnd, LB_INSTALLED);
    pstrKey = pstrKeys;
    pstrDesc = (PSTR)LocalAlloc(LPTR, 100);
    /* parse key strings for profile, and make IDRIVER structs */
    while ( *pstrKey )
    {
        if ( pIDriver = (PIDRIVER)LocalAlloc(LPTR, sizeof(IDRIVER))  )
        {
            PSTR	pstr;

            if (*GetProfile(pstrSection, pstrKey, szSysIni, pIDriver->szFile, 
                sizeof(pIDriver->szFile)) == NULL)
            {
                LocalFree((HANDLE)pIDriver);
                goto nextkey;
            }
            
            for ( pstr=pIDriver->szFile; *pstr && (*pstr!=cComma) && 
                (*pstr!=cSpace); pstr++ )
                    ;
            *pstr = '\0';

#ifdef TRASHDRIVERDESC    	    
	    if (bDescFileValid)
#endif		    
               // try to load the cached description
               GetProfile(szDriversDesc, pIDriver->szFile, szControlIni, 
		       pIDriver->szDesc, sizeof(pIDriver->szDesc));

            // if we failed, then try to get the information from
            // setup.inf or the exehdr

            if (pIDriver->szDesc[0] == NULL)
            {
               if (LoadDesc(pIDriver, pstrKey, pstrDesc) != DESC_NOFILE)
	       {
		   if (!*pstrDesc)
		   {
			   // failed to load a description.  
			   // The file isn't in setup.inf
			   // and doesn't have exehdr information

		        lstrcpy(pIDriver->szDesc, pIDriver->szFile);          
		        lstrcat(pIDriver->szDesc, szNoDesc); 
		   }
		   else
			lstrcpy(pIDriver->szDesc, pstrDesc); 
		
		   WritePrivateProfileString(szDriversDesc, pIDriver->szFile, 
			       pIDriver->szDesc, szControlIni);    	
	       }
	       else
	       {
		    LocalFree((HANDLE)pIDriver);		    
		    goto nextkey;
	       }
            }
            _fstrncpy(pIDriver->szAlias, pstrKey, sizeof(pIDriver->szAlias));
            _fstrncpy(pIDriver->szSection, pstrSection, 
                sizeof(pIDriver->szSection));
	    
             if (AddIDriver(hWndInstalled, pIDriver) < LB_OKAY)
                 LocalFree((HANDLE)pIDriver);
        }
        else
           break;  //ERROR Low Memory

nextkey: while (*pstrKey++);
    }
    LocalFree((HANDLE)pstrDesc);
}

/*
**  InitInstalled()
**  
**  Add the drivers installed in [DRIVERS] and [MCI] to the Installed
**  Drivers list box.
*/
BOOL NEAR PASCAL InitInstalled(hWnd, pstrSection)
HWND hWnd;
PSTR pstrSection;
{
    BOOL    bSuccess=FALSE;
    PSTR    pstr;
    
#ifdef TRASHDRIVERDESC    
    WORD    wTime;
    BOOL    fForce;    
    char    szOut[10];

    wTime = LOWORD(GetFileDateTime(szControlIni)) >> 1;
    if (fForce = (GetPrivateProfileInt((LPSTR)szUserDrivers, 
                   (LPSTR)szLastQuery,  0, (LPSTR)szControlIni) != wTime)) 
    {
        wsprintf(szOut, "%d", wTime);
        WritePrivateProfileString((LPSTR)szUserDrivers, (LPSTR)szLastQuery, 
		                        szOut, (LPSTR)szControlIni);
	WritePrivateProfileString((LPSTR)szDriversDesc, NULL, NULL, 
						(LPSTR)szControlIni);
        bDescFileValid = FALSE;				
    }
    else
        bDescFileValid = TRUE;					    
#endif    
	    
    
    if ( pstr = (PSTR)LocalAlloc(LPTR, SECTION) )
    {
        if (*GetProfile(pstrSection, NULL, szSysIni, pstr, SECTION ))
        {
            AddIDrivers(hWnd,pstr,pstrSection);
            bSuccess = TRUE;
        }

        LocalFree((HANDLE)pstr);
    }
    return(bSuccess);
}

static VOID PASCAL NEAR CancelToClose(HWND hwnd)
{
    char    aszText[sizeof(aszClose)];

    GetDlgItemText(hwnd, IDCANCEL, aszText, sizeof(aszText));
    if (lstrcmp(aszText, aszClose))
        SetDlgItemText(hwnd, IDCANCEL, aszClose);
}

/*
**  ListInstalledDlg()
**  
**  Display list of installed installable drivers.  Return TRUE/FALSE
**  indicating if should restart windows.
*/
BOOL FAR PASCAL _loadds ListInstalledDlg(hDlg, uMsg, wParam, lParam)
HWND        hDlg;
unsigned    uMsg;
WORD        wParam;
LONG        lParam;
{
    static int  iTab[1] = {45};

    DRVCONFIGINFO   DrvConfigInfo;
    HANDLE          hWndI, hWnd;
    PIDRIVER        pIDriver;
    int             iIndex;
    
    switch ( uMsg )
    {
        case WM_INITDIALOG:
            
            wsStartWait();
	    bRetry = FALSE;	    
	    
//   Window is redrawn twice at startup but showwindow does not fix it
//	    ShowWindow(hDlg, TRUE);

            if (GetWinFlags() & ( WF_CPU286 | WF_CPU186 | WF_CPU086 ))
                bCopyVxD = FALSE;
            else
                bCopyVxD = TRUE;
                
	    hWndI = GetDlgItem(hDlg, LB_INSTALLED);
            SendMessage(hWndI,WM_SETREDRAW, FALSE, 0L);	    
            if (!(InitInstalled(hDlg, szDrivers) | InitInstalled(hDlg, szMCI)))
            {
                EnableWindow(GetDlgItem(hDlg, ID_CONFIGURE),FALSE);
                EnableWindow(GetDlgItem(hDlg, ID_REMOVE),FALSE);
            }
            SendMessage(hWndI, LB_SETCURSEL, 0, 0L );
            
            PostMessage(hDlg, WM_COMMAND, LB_INSTALLED, 
                MAKELONG(hWndI, LBN_SELCHANGE));
            SendMessage(hWndI,WM_SETREDRAW, TRUE, 0L);    
            wsEndWait();
            
            break;
        
        case WM_COMMAND:

            hlistbox = hWndI = GetDlgItem(hDlg, LB_INSTALLED);
	    hWndMain = hDlg;
            iIndex = (int)SendMessage(hWndI, LB_GETCURSEL, 0, 0L);
            pIDriver =  (PIDRIVER)LOWORD(SendMessage(hWndI, LB_GETITEMDATA, iIndex, 0L));
            switch ( wParam )
            {
	        case  IDH_CHILD_DRIVERS:
		  goto DoHelp;
		    
                case LB_INSTALLED:
                    switch ( HIWORD(lParam) )
                    {
                        case LBN_SELCHANGE:
                        case LBN_SETFOCUS:
			{
			    BOOL fConfigurable;

			    fConfigurable = ((iIndex >= LB_OKAY) && IsConfigurable(pIDriver, hDlg));
			    EnableWindow(GetDlgItem(hDlg, ID_CONFIGURE), fConfigurable);
			    EnableWindow(GetDlgItem(hDlg, ID_REMOVE), iIndex != LB_ERR);
			    break;
                        }
                        case LBN_DBLCLK:
                            if ( IsWindowEnabled(hWnd = GetDlgItem(hDlg, ID_CONFIGURE)) )
                                PostMessage(hDlg, WM_COMMAND, ID_CONFIGURE, MAKELONG(hWnd, BN_CLICKED));
                            break;
                    }
                    break;

                case ID_ADD:
                    DialogBox(myInstance, MAKEINTRESOURCE(DLG_KNOWN), hDlg, 
                        AvailableDriversDlg);
                    CancelToClose(hDlg);
                    break;

                case ID_CONFIGURE:
                    if (pIDriver->hDriver == NULL)
                        pIDriver->hDriver = OpenDriver(pIDriver->szAlias,
                            pIDriver->szSection, 0L);

                    if (pIDriver->hDriver)
                    {
			InitDrvConfigInfo(&DrvConfigInfo, pIDriver); 
			if ((SendDriverMessage(pIDriver->hDriver, DRV_CONFIGURE, (LONG)hDlg, (LONG)(LPDRVCONFIGINFO)&DrvConfigInfo) == DRVCNF_RESTART))
			{
   		           iRestartMessage= 0;		
                           DialogBox(myInstance, 
       			      MAKEINTRESOURCE(DLG_RESTART), hDlg, RestartDlg);
           		}
			CloseDriver(pIDriver->hDriver, 0L, 0L);	
			pIDriver->hDriver = NULL;
                        CancelToClose(hDlg);
		    }
		    else
			OpenDriverError(hDlg, pIDriver->szDesc, pIDriver->szFile);	    
                    break;

                case ID_REMOVE:
		    if (QueryRemoveDrivers(hDlg, pIDriver->szAlias, pIDriver->szDesc))
		    {
		       if (PostRemove(hWndI, pIDriver, TRUE, iIndex))
		       {
                          PostMessage(hWndI, LB_SETCURSEL, 0, 0L );
                          if (SendMessage(hWndI, LB_GETCOUNT, 0, 0L) == 0)
                          {
                              EnableWindow(GetDlgItem(hDlg, ID_CONFIGURE),FALSE);
                              EnableWindow(GetDlgItem(hDlg, ID_REMOVE),FALSE);
                          }
			  else
			      PostMessage(hWndMain, WM_COMMAND, LB_INSTALLED, 
				    MAKELONG(hWndI, LBN_SELCHANGE));
			    
   		          iRestartMessage= IDS_RESTART_REM;
                          DialogBox(myInstance, 
       			      MAKEINTRESOURCE(DLG_RESTART), hDlg, RestartDlg);
           		}
                        else
                          MessageBox(hDlg, szOutOfRemoveSpace, szDrivers, 
				  MB_OK| MB_ICONEXCLAMATION | MB_TASKMODAL);
                      }
                      CancelToClose(hDlg);
                      break;                    

                case IDCANCEL:
                    wsStartWait();			
                    CloseDrivers(hWndI);
                    wsEndWait();		    
		    EndDialog(hDlg, FALSE);		
                    break;
                
                default:
                    return(FALSE);
            }
            break;
        
        case WM_DESTROY:
           //
            // free the driver structs added as DATAITEM 
            return(FALSE);

	default:
            if (uMsg == wHelpMessage) 
	    {
DoHelp:
	        WinHelp(hDlg, szDriversHlp, HELP_CONTEXT, IDH_CHILD_DRIVERS);
                return TRUE;
            }
	    else
		return FALSE;
	 break;
    }
    return(TRUE);
}




/*  -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   */
//
//
/*  LB_AVAILABLE Dialog Routines                                            */
//
//
/*  -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   */

/*
**  DLG: LB_AVAILABLE
**
**  InitAvailable()
**
**  Add the available drivers from setup.inf to the passed list box.
**  The format of [Installable.drivers] in setup.inf is:
**  profile=disk#:driverfile,"type1,type2","Installable driver Description","vxd1.386,vxd2.386","opt1,2,3"
**
**  for example:
**
**  driver1=6:sndblst.drv,"midi,wave","SoundBlaster MIDI and Waveform drivers","vdmad.386,vadmad.386","3,260"
*/
BOOL NEAR PASCAL InitAvailable(hWnd, iLine)
HWND hWnd;
int iLine;
{
    PINF    pinf;
    BOOL    bInitd=FALSE;
    PSTR    pstrKey;
    int     iIndex;
    char    szDesc[MAX_INF_LINE_LEN];
    
    SendMessage(hWnd,WM_SETREDRAW, FALSE, 0L);
    // Parse the list of keywords and load their strings
    //    

    for (pinf = infFindSection(NULL, szMDrivers); pinf; pinf = infNextLine(pinf))
    {
        //
        // found at least one keyname!
        //
        bInitd = TRUE;
        if ( pstrKey = (PSTR)LocalAlloc(LPTR, MAX_SYS_INF_LEN) )
                infParseField(pinf, 0, pstrKey);
        else
            break;
        //
        // add the installable driver's description to listbox, and filename as data
        //

        infParseField(pinf, 3, szDesc);
    
        if ( (iIndex = (int)SendMessage(hWnd, LB_ADDSTRING, 0, (LONG)(LPSTR)szDesc)) != LB_ERR )

            SendMessage(hWnd, LB_SETITEMDATA, iIndex, MAKELONG(pstrKey, 0));

    }
    
    if (iLine == UNLIST_LINE)
    {
	//
        // Add the "Install unlisted..." choice to the top of the list
        // box.
        LoadString(myInstance, IDS_UPDATED, szDesc, sizeof(szDesc));
        if ((iIndex = (int)(LONG)SendMessage(hWnd, LB_INSERTSTRING, 0, (LPARAM)(LPSTR)szDesc)) != LB_ERR)
            SendMessage(hWnd, LB_SETITEMDATA, (WPARAM)iIndex, (LPARAM)0);
     }
     if (bInitd)

	 SendMessage(hWnd, LB_SETCURSEL, 0, 0L );


     SendMessage(hWnd,WM_SETREDRAW, TRUE, 0L);    
     return(bInitd);
}


/*
**  DLG: LB_AVAILABLE
**
**  RemoveAvailable()
**
**  Remove all drivers from the listbox and free all storage associated with 
**  the keyname
*/       
void NEAR PASCAL RemoveAvailable(hWnd)
HWND hWnd;
{
    int iIndex;
    HWND hWndA;
    PSTR pstrKey;
    
    hWndA = GetDlgItem(hWnd, LB_AVAILABLE);
    iIndex = (int)SendMessage(hWndA, LB_GETCOUNT, 0, 0L);
    while ( iIndex-- > 0)
    {
        if (( (int)(pstrKey = (PSTR)SendMessage(hWndA, LB_GETITEMDATA, iIndex, 
            0L)) != LB_ERR ) && pstrKey)
            LocalFree((HLOCAL)pstrKey);
    }
}


/* 
**  DLG: LB_AVAILABLE
**
**  AvailableDriversDlg()
**  
**  List the available installable drivers or return FALSE if there are none.
*/
int FAR PASCAL _loadds AvailableDriversDlg(hWnd, uMsg, wParam, lParam)
HWND        hWnd;
unsigned    uMsg;
WORD        wParam;
LONG        lParam;
{
    PSTR    pstrKey;    //-jyg- added
    
    HWND    hWndA, hWndI;
    int     iIndex;

    switch ( uMsg )
    {
        case WM_INITDIALOG:
	    ShowWindow(hWnd, TRUE);
            wsStartWait();
            if (pinfOldDefault)
	    {
                infSetDefault(pinfOldDefault);
		pinfOldDefault = NULL;
            }
            
            if ( !InitAvailable(hWndA = GetDlgItem(hWnd, LB_AVAILABLE), UNLIST_LINE))
            {
                //
                // We weren't able to find the MMDRIVERS section of the
                // setup.inf OR it was corrupt.  Go ahead and query the
                // user to find an oemsetup.inf to make our default.  This
                // is a bad state.
                //
                EndDialog(hWnd, FALSE);                    
                bFindOEM = TRUE;
		strcpy(szDrv, szOemInf);
                if (DialogBox(myInstance, MAKEINTRESOURCE(DLG_INSERTDISK),
			hWnd,  AddDriversDlg) == TRUE)
                    PostMessage(hWnd, WM_INITDIALOG, 0, 0L);
                else 
                    pinfOldDefault = infSetDefault(pinfOldDefault);

	        bFindOEM = FALSE;		    		
            }
            wsEndWait();
            break;

        case WM_COMMAND:

            switch ( wParam )
            {
	        case  IDH_DLG_ADD_DRIVERS:
		  goto DoHelp;

		    
                case LB_AVAILABLE:
                    
                    // Hm... We've picked it.
                        
                    if ( HIWORD(lParam) == LBN_DBLCLK )
                        SendMessage(hWnd, WM_COMMAND, IDOK, 0L);
                    break;
                    
                case IDOK: // We've made our selection
                    hWndA = GetDlgItem(hWnd, LB_AVAILABLE);

                    if ( (iIndex = (int)SendMessage(hWndA, LB_GETCURSEL, 0, 0L)) != LB_ERR)
                    {
			if (!iIndex)
			{
		            int iFound;
			    bBadOemSetup = FALSE;

   	                    bFindOEM = TRUE;				
			    hMesgBoxParent = hWnd;
 			    while ((iFound = DialogBox(myInstance, 
				    MAKEINTRESOURCE(DLG_INSERTDISK), hWnd, 
					    AddDriversDlg)) == 2);
			    if (iFound == 1)	    
			    {
				    RemoveAvailable(hWnd);
				    SendDlgItemMessage(hWnd, LB_AVAILABLE, 
					    LB_RESETCONTENT, 0, 0L);
				    PostMessage(hWnd, WM_INITDIALOG, 0, 0L);
			    }
         	            bFindOEM = FALSE;
			}
			else
			{
			    wsStartWait();
			    pstrKey = (PSTR)LOWORD(SendMessage(hWndA, LB_GETITEMDATA, iIndex, 0L));
 			    bCopyingRelated = FALSE;			    
			    bQueryExist = TRUE;
			    if (InstallDrivers(hWndMain, hWnd, pstrKey))
			    {
			       hWndI = GetDlgItem(hWndMain, LB_INSTALLED);
  			       PostMessage(hWndI, LB_SETCURSEL, 0, 0L );
			       PostMessage(hWndMain, WM_COMMAND, LB_INSTALLED,
				         MAKELONG(hWndI, LBN_SELCHANGE));
			       wsEndWait(); 			    
			       if (bRestart)
 			       {
			          iRestartMessage= IDS_RESTART_ADD;
                                  DialogBox(myInstance, 
					  MAKEINTRESOURCE(DLG_RESTART), hWnd, 
					      RestartDlg);
         		       }
 		            }
			    else
			       wsEndWait();			    	
			    bRestart = FALSE;			    
			    bRelated = FALSE;
          		}
                    }
                    EndDialog(hWnd, FALSE);
                    break;
		    
                case IDCANCEL: 
                    EndDialog(hWnd, FALSE);
                    break;
                
                default:
                    return(FALSE);
            }
            break;
        
        case WM_DESTROY:
            //
            // free the strings added as DATAITEM to the avail list

            RemoveAvailable(hWnd);
            return(FALSE);

	default:
            if (uMsg == wHelpMessage) 
	    {
DoHelp:
		WinHelp(hWnd, szDriversHlp, HELP_CONTEXT, IDH_DLG_ADD_DRIVERS);
                return TRUE;
            }
	    else
		return FALSE;
	 break;
    }
    return(TRUE);
}

/* Main CPL proc.  This is for communication with CPL.EXE
*/

LONG FAR PASCAL _loadds CPlApplet(hCPlWnd, uMsg, lParam1, lParam2)
HWND            hCPlWnd;
unsigned int    uMsg;
LONG            lParam1, lParam2;
{
    int i;	   
    LPNEWCPLINFO   lpCPlInfo;
    PSTR pstrOldDir, pstrSysDir;


    switch( uMsg )
    {
        case CPL_INIT:
	    wHelpMessage = RegisterWindowMessage("ShellHelp");		
            return(TRUE);

        case CPL_GETCOUNT:
            return(1);

        case CPL_NEWINQUIRE:
	    i = 0;
            lpCPlInfo = (LPNEWCPLINFO)lParam2;
            lpCPlInfo->hIcon = LoadIcon(myInstance, 
			                  MAKEINTRESOURCE(applets[i].idIcon));
				  
	    if(!LoadString(myInstance, applets[i].idName, lpCPlInfo->szName, 
		                          sizeof(lpCPlInfo->szName)))
		lpCPlInfo->szName[0] = 0;
	
	    if(!LoadString(myInstance, applets[i].idInfo, lpCPlInfo->szInfo, 
		                          sizeof(lpCPlInfo->szInfo)))
		lpCPlInfo->szInfo[0] = 0;

            lpCPlInfo->dwSize = sizeof(NEWCPLINFO);
            lpCPlInfo->lData = (LONG)i;
            lpCPlInfo->dwHelpContext = applets[i].dwContext;
            lstrcpy(lpCPlInfo->szHelpFile, applets[i].pszHelp);	    
            break;

        case CPL_DBLCLK:
	    if (bDriversAppInUse) 
	    {
	       MessageBeep(0);
	       return (FALSE);
            }
	    
            bDriversAppInUse = TRUE;
	    pinfOldDefault = NULL;
            if ( (pstrSysDir = (PSTR)LocalAlloc(LPTR, MAXPATH*2)) == NULL)
	    {
                char szMessage[MAXSTR];
		    
                if (!LoadString(myInstance, IDS_ERROR+ERROR_NOMEMORY, 
						szMessage, sizeof(szMessage)))
                     lstrcpy(szMessage, szError);
                MessageBox(hCPlWnd, szMessage, szDrivers, MB_ICONHAND | MB_OK | MB_ICONEXCLAMATION | MB_TASKMODAL );
	        break;
	    }
	    
	    pstrOldDir = pstrSysDir + MAXPATH;
                
	    GetSystemDirectory(pstrSysDir, MAXPATH);
	    DosCwd(pstrOldDir);
	    DosChDir(pstrSysDir);

	    //
	    // if the file is already somewhere on the path don't copy it!
            //

            wsInfParseInit();		    

            if (DialogBox(myInstance, MAKEINTRESOURCE(DLG_INSTALLED), hCPlWnd,
							    ListInstalledDlg))
            // they changed configuration of a driver and said 'yes, restart'

	       ExitWindows((LONG)WEC_RESTART, 0);			
      
            infClose(NULL);
	    
            DosChDir(pstrOldDir);
            LocalFree((HANDLE)pstrSysDir);

            //SetActiveWindow(hCPlWnd);
            bDriversAppInUse = FALSE;
            return (TRUE);
            break;

        case CPL_EXIT:
            break;
    }
    return(0L);
}

BOOL FAR PASCAL LibMain(HANDLE hInstance, WORD wHeapSize, LPSTR lpszCmdLine)
{
    myInstance = hInstance;
    LoadString(hInstance, IDS_CLOSE,  aszClose, sizeof(aszClose));
    LoadString(myInstance, IDS_DRIVERDESC, szDriversDesc, sizeof(szDriversDesc));    
    LoadString(myInstance, IDS_FILE_ERROR, szFileError, sizeof(szFileError)); 
    LoadString(myInstance, IDS_INSTALLDRIVERS, szMDrivers, sizeof(szMDrivers));        
    LoadString(myInstance, IDS_RELATEDDESC, szRelatedDesc, sizeof(szRelatedDesc));    
    LoadString(myInstance, IDS_USERINSTALLDRIVERS, szUserDrivers, sizeof(szUserDrivers));
    LoadString(myInstance, IDS_UNLISTED, (LPSTR)szUnlisted, sizeof(szUnlisted));
    LoadString(myInstance, IDS_KNOWN, szKnown, sizeof(szKnown));    
    LoadString(myInstance, IDS_OEMSETUP, szOemInf, sizeof(szOemInf));    
    LoadString(myInstance, IDS_SYSTEM, szSystem, sizeof(szSystem));        
    LoadString(myInstance, IDS_ERROR + ERROR_NOMEMORY, szInstallError, sizeof(szInstallError));
    LoadString(myInstance, IDS_CONFIGURE_DRIVER, szNoMemory, sizeof(szNoMemory)); 
    LoadString(myInstance, IDS_OUT_OF_REMOVE_SPACE, szOutOfRemoveSpace, sizeof(szOutOfRemoveSpace));
    LoadString(myInstance, IDS_NO_DESCRIPTION, szNoDesc, sizeof(szNoDesc));
    LoadString(myInstance, IDS_ERRORBOX, szError, sizeof(szError));
    LoadString(myInstance, IDS_REMOVEORNOT, szRemoveOrNot, sizeof(szRemoveOrNot));
    LoadString(myInstance, IDS_REMOVEORNOTSTRICT, szRemoveOrNotStrict, sizeof(szRemoveOrNotStrict));
    LoadString(myInstance, IDS_SETUPINF, szSetupInf, sizeof(szSetupInf)); 
    LoadString(myInstance, IDS_APPNAME, szAppName, sizeof(szAppName));
    
    LoadString(myInstance, IDS_DRIVERS, szDrivers, sizeof(szDrivers));
    LoadString(myInstance, IDS_REMOVE, szRemove, sizeof(szRemove));
    LoadString(myInstance, IDS_CONTROLINI, szControlIni, sizeof(szControlIni));
    LoadString(myInstance, IDS_SYSINI, szSysIni, sizeof(szSysIni));
    LoadString(myInstance, IDS_MCI, szMCI, sizeof(szMCI));
    LoadString(myInstance, IDS_MIDI, szMIDI, sizeof(szMIDI));
    LoadString(myInstance, IDS_WAVE, szWAVE, sizeof(szWAVE));    
    LoadString(myInstance, IDS_DEFDRIVE, szDirOfSrc, sizeof(szDirOfSrc));     
    LoadString(myInstance, IDS_CONTROL_HLP, szDriversHlp, sizeof(szDriversHlp));    
    LoadString(myInstance, IDS_BOOT, szBoot, sizeof(szBoot));
    LoadString(myInstance, IDS_LASTQUERY, szLastQuery, sizeof(szLastQuery));
    
    
    applets[0].idIcon = DRIVERS_ICON;
    applets[0].idName = IDS_NAME;
    applets[0].idInfo = IDS_INFO;
    applets[0].bEnabled = TRUE;
    applets[0].dwContext = IDH_CHILD_DRIVERS;
    applets[0].pszHelp = szDriversHlp;
    return TRUE;
}

/*
** RestartDlg()
**
** Offer user the choice to (not) restart windows.
*/
BOOL FAR PASCAL _loadds RestartDlg(HWND hDlg, unsigned uiMessage, WORD wParam,
							LONG lParam)
{
    switch (uiMessage)
    {
        case WM_COMMAND:
            switch (wParam)
            {
               case IDCANCEL:
                    //
                    // don't restart windows
                    //
                    EndDialog(hDlg, FALSE);
                    break;

                case IDOK:
                    //
                    // do restart windows, *dont* dismiss dialog incase
		    // the user canceled it.
                    //
	            ExitWindows((LONG)WEC_RESTART, 0);
		    SetActiveWindow(hDlg);
                    //EndDialog(hDlg, TRUE);
                    break;

                default:
                    return FALSE;
            }
            return TRUE;

        case WM_INITDIALOG:

	      if (iRestartMessage)
	      {
	        char szMesg1[300];
	        char szMesg2[300];
	      
   	        LoadString(myInstance, iRestartMessage, szMesg1, sizeof(szMesg1));
		wsprintf(szMesg2, szMesg1, (LPSTR)szRestartDrv);
  	        SetDlgItemText(hDlg, IDS_RESTARTTEXT, (LPSTR)szMesg2);	
              }
              return TRUE;

        case WM_KEYUP:
            if (wParam == VK_F3)
                //
                // don't restart windows
                //
                EndDialog(hDlg, FALSE);
            break;

        default:
            break;
    }
    return FALSE;
}

/*
* UserInstalled()
*
*
*/

BOOL NEAR PASCAL UserInstalled(PSTR szKey)
{
	char buf[MAXSTR];
	
	if (GetPrivateProfileString(szUserDrivers, (LPSTR)szKey, NULL,
		buf, MAXSTR, szControlIni))
		return(TRUE);
	else
		return(FALSE);		
}

/* 
*   AddUnlistedDlg()
*
*   The following function processes requests by the user to install unlisted
*   or updated drivers.
*
*   PARAMETERS:  The normal Dialog box parameters
*   RETURN VALUE:  The usual Dialog box return value 
*/

BOOL FAR PASCAL _loadds AddUnlistedDlg(HWND hDlg, unsigned nMsg, WORD wParam, LONG lParam)
{
  switch (nMsg)
  {
      case WM_INITDIALOG:
      {
          HWND hListDrivers;
          BOOL bFoundDrivers;

	  wsStartWait();	
          hListDrivers = GetDlgItem(hDlg, LB_UNLISTED);

          /* Search for printer drivers */
          bFoundDrivers = InitAvailable(hListDrivers, NO_UNLIST_LINE);
          if (!bFoundDrivers)
	  {
                //
                // We weren't able to find the MMDRIVERS section of the
                // setup.inf OR it was corrupt.  Go ahead and query the
                // user to find an oemsetup.inf to make our default.  This
                // is a bad state.
                //

		int iFound;			

                bFindOEM = TRUE;				
  	        bBadOemSetup = TRUE;
		while ((iFound = DialogBox(myInstance, 
			MAKEINTRESOURCE(DLG_INSERTDISK), hMesgBoxParent, 
				AddDriversDlg)) == 2);
		bFindOEM = FALSE;					
		if (iFound == 1)	    
		{
			SendDlgItemMessage(hDlg, LB_AVAILABLE, 
				LB_RESETCONTENT, 0, 0L);
			PostMessage(hDlg, WM_INITDIALOG, 0, 0L);
		}
                EndDialog(hDlg, FALSE); 		
          }		  
          SendMessage(hListDrivers, LB_SETCURSEL, 0, 0L);
	  wsEndWait();	

          break;
        }

      case WM_COMMAND:
        switch (wParam)
        {
	    case IDH_DLG_ADD_UNKNOWN:
	      goto DoHelp;

            case LB_UNLISTED:
              if (HIWORD(lParam) != LBN_DBLCLK)
                  break;

	      // else Fall through here 
            case IDOK:
            {
             HWND hWndI, hWndA;		    
             int iIndex;
	     PSTR pstrKey;
	     
             hWndA = GetDlgItem(hDlg, LB_UNLISTED);
             if ( (iIndex = (int)SendMessage(hWndA, LB_GETCURSEL, 0, 0L)) 
							     != LB_ERR)
	     {
		wsStartWait();
	        pstrKey = (PSTR)LOWORD(SendMessage(hWndA, 
		                        LB_GETITEMDATA, iIndex, 0L));
      	        bCopyingRelated = FALSE;			
     	        bQueryExist = TRUE;		
	        if (InstallDrivers(hWndMain, hDlg, pstrKey))
		{
		   hWndI = GetDlgItem(hWndMain, LB_INSTALLED);		
  	           PostMessage(hWndI, LB_SETCURSEL, 0, 0L );	
		   PostMessage(hWndMain, WM_COMMAND, LB_INSTALLED, 
				    MAKELONG(hWndI, LBN_SELCHANGE));	
		   wsEndWait();			    
        	   if (bRestart)
        	   {
         	      iRestartMessage= IDS_RESTART_ADD;                   
		      DialogBox(myInstance,   MAKEINTRESOURCE(DLG_RESTART), 
						      hDlg, RestartDlg);
		   }
  	         }
		 else
		   wsEndWait();			    			 
       	         bRelated = FALSE;		      		  
		 bRestart = FALSE;
              }
              EndDialog(hDlg, FALSE);
            }
	    break;

            case IDCANCEL:
              EndDialog(hDlg, wParam);
              break;

            default:
              return FALSE;
          }

      default:
       	if (nMsg == wHelpMessage)
        {
DoHelp:
   	    WinHelp(hDlg, szDriversHlp, HELP_CONTEXT, IDH_DLG_ADD_UNKNOWN);
	    break;
	}
        else
	    return FALSE;
   }
   return TRUE;
}

/*
**  CloseDrivers()
**
**  Make the close driver calls on any drivers that were opened.
*/
void NEAR PASCAL CloseDrivers(hWnd)
HWND hWnd;
{
    PIDRIVER    pIDriver;
    int         iIndex;

    // Go through the drivers remaining in the Installed list
    //
    iIndex = (int)SendMessage(hWnd, LB_GETCOUNT, 0, 0L);
    while ( iIndex-- > 0 )
        if ( (int)(pIDriver = (PIDRIVER)SendMessage(hWnd, LB_GETITEMDATA, 
						   iIndex, 0L)) != LB_ERR)
        {
            // Close my handle
            if ( pIDriver->hDriver)
	    {
                CloseDriver(pIDriver->hDriver, 0L, 0L);
		
            }
    	    LocalFree((HLOCAL)pIDriver);	    
        }
		
}


DWORD NEAR PASCAL GetFileDateTime(LPSTR szFilename)
{
    HFILE       fh;
    OFSTRUCT    of;
    DWORD       dwTime;

    fh = OpenFile(szFilename, &of, OF_READ | OF_SHARE_DENY_NONE);
    if (fh == HFILE_ERROR)
        return 0L;
    
    _asm 
    {
        mov     ax, 5700h           ; get file date/time
        mov     bx, fh
        int     21h

        mov     WORD PTR dwTime[0], cx
        mov     WORD PTR dwTime[2], dx
    }        

    _lclose(fh);
    return dwTime;
}

void FAR PASCAL OpenDriverError(HWND hDlg, LPSTR szDriver, LPSTR szFile)
{
	char szMesg[MAXSTR];
	char szMesg2[MAXSTR];	
	char szTitle[50];	

        LoadString(myInstance, IDS_INSTALLING_DRIVERS, szMesg, sizeof(szMesg));	
	LoadString(myInstance, IDS_ERRORBOX, szTitle, sizeof(szTitle));	
	wsprintf(szMesg2, szMesg, szDriver, szFile);
	MessageBox(hDlg, szMesg2, szTitle, MB_OK | MB_ICONEXCLAMATION | MB_TASKMODAL);	

}