/*  INSTALL.C
**
**  Copyright (C) Microsoft, 1991, All Rights Reserved.
**
**  History:
**
**      Thu Oct 17 1991 -by- Sanjaya
**      Created. Culled out of drivers.c 
*/

#include <windows.h>
#include <mmsysver.h>
#include <mmsystem.h>
#include <memory.h>
#include <direct.h>
#include <string.h>
#include <cpl.h>
#include <cphelp.h>
#include <stdlib.h>
#include "drivers.h"
#include "sulib.h"

BOOL     NEAR PASCAL GetValidAlias		 (HWND, PSTR, PSTR);
BOOL     NEAR PASCAL SelectInstalled		 (HWND, PIDRIVER);
void     NEAR PASCAL InitDrvConfigInfo		 (LPDRVCONFIGINFO, PIDRIVER );
BOOL     NEAR PASCAL InstallDrivers		 (HWND, HWND, PSTR);
void     NEAR PASCAL RemoveAlreadyInstalled      (PSTR, PSTR);
void     NEAR PASCAL CheckIniDrivers             (PSTR, PSTR);
void     NEAR PASCAL RemoveDriverParams          (LPSTR);
extern void     NEAR PASCAL RemoveDriverEntry  (PSTR, PSTR, PSTR, BOOL);
extern int      NEAR PASCAL FileNameCmp	(char far *, char far *);

char     szAUX[5] = "AUX";
/*
**  InstallDrivers()
**
**  Install a driver and set of driver types.  
*/
BOOL NEAR PASCAL InstallDrivers(HWND hWnd, HWND hWndAvail, PSTR pstrKey)
{
    static IDRIVER  IDTemplate; // temporary for installing, removing, etc.
    PIDRIVER    pIDriver=NULL;
    int         n,iIndex;
    HWND        hWndI;
    static char szTemp[MAXSTR];
    static char szTypes[MAX_VDD_LEN],
                szType[MAX_VDD_LEN];

    szTypes[0] = '\0';
    
    hMesgBoxParent = hWndAvail;	        
    
    // mmAddNewDriver needs a buffer for all types we've actually installed
    // User critical errors will pop up a task modal
    IDTemplate.bRelated = FALSE;
    IDTemplate.szRemove[0] = NULL;
    
    if (!mmAddNewDriver(pstrKey, szTypes, &IDTemplate))
        return FALSE; 
    
    szTypes[lstrlen(szTypes)-1] = '\0';
    RemoveAlreadyInstalled(IDTemplate.szFile, IDTemplate.szSection);
    
    // At this point we assume the drivers are actually copied.
    // Now we need to add them to the installed list.
    // For each driver type we create an IDRIVER and add to the listbox

    hWndI = GetDlgItem(hWnd, LB_INSTALLED);
    for (n = 1; infParseField(szTypes, n, szType); n++)
    {
        if (GetValidAlias(hWndI, szType, IDTemplate.szSection) == FALSE)
        {
            // Exceeded the maximum, ASSERT?

            PSTR pstrMessage;
            static char szApp[30]; 
            static char szMessage[MAXSTR]; 
		    
            LoadString(myInstance, IDS_CONFIGURE_DRIVER, szApp, 
		                                               sizeof(szApp));
            LoadString(myInstance, IDS_TOO_MANY_DRIVERS, szMessage, 
		                                           sizeof(szMessage));
            if (pstrMessage = (PSTR)LocalAlloc(LPTR,sizeof(szMessage)+
		                                             lstrlen(szType)))
            {
                wsprintf(pstrMessage, szMessage, (LPSTR)szType);
                MessageBox(hWndAvail, pstrMessage, szApp, MB_OK | 
			                     MB_ICONEXCLAMATION|MB_TASKMODAL);
                LocalFree((HANDLE)pstrMessage);
            }
            continue;
        }

        if ( pIDriver = (PIDRIVER)LocalAlloc(LPTR, sizeof(IDRIVER)) )
        {
            // Copy all fields
            
            memcpy(pIDriver, &IDTemplate, sizeof(IDRIVER));
            _fstrncpy(pIDriver->szAlias, szType, sizeof(pIDriver->szAlias));

	    //Want only one instance of each driver to show up in the list
            //of installed drivers. Thus for the remaining drivers just
	    //place an entry in the drivers section of system.ini
		    
            if ( n > 1)

                 WritePrivateProfileString(pIDriver->szSection, 
                              pIDriver->szAlias, pIDriver->szFile, szSysIni);
	    else
	    {
	      if ((iIndex = (int)SendMessage(hWndI, LB_ADDSTRING, 0, 
			      (LONG)(LPSTR)pIDriver->szDesc)) >= LB_OKAY)
              {
		      
     	         SendMessage(hWndI, LB_SETITEMDATA, iIndex, 
			                              MAKELONG(pIDriver, 0));
		 RemoveDriverParams(pIDriver->szFile);
		 WritePrivateProfileString(pIDriver->szSection, 
                              pIDriver->szAlias, pIDriver->szFile, szSysIni);
	         if (!SelectInstalled(hWndAvail, pIDriver))
		 {
	            WritePrivateProfileString(pIDriver->szSection, 
                              pIDriver->szAlias, NULL, szSysIni);
		    SendMessage(hWndI, LB_DELETESTRING, iIndex, 0L);
		    return FALSE; 			
   	         }

		 // for displaying the driver desc. in the restart mesg	
		 if (!bRelated || pIDriver->bRelated)
		 {
   		    strcpy(szRestartDrv, pIDriver->szDesc);                 

                 }
	        // Send a message to select the driver

	         // We need to write out the driver description to the 
                 // control.ini so we can differentiate between user and 
	         // system drivers
                
	         WritePrivateProfileString(szUserDrivers, pIDriver->szAlias,
					pIDriver->szFile, szControlIni);
				
	         WritePrivateProfileString(szRelatedDesc, pIDriver->szAlias,
					pIDriver->szRemove, szControlIni);
	       
  	         // cache the description string in control.ini in the 
	         // drivers description section
			 
                 WritePrivateProfileString(szDriversDesc, pIDriver->szFile, 
			       pIDriver->szDesc, szControlIni);
	 
		 if (bInstallBootLine)
		 {
                   GetPrivateProfileString(szBoot, szDrivers, szTemp, szTemp, 
			                     sizeof(szTemp), szSysIni);
	  	   strcat(szTemp, " ");
		   strcat(szTemp, pIDriver->szAlias);		 
                   WritePrivateProfileString(szBoot, szDrivers, szTemp,
			                     szSysIni);
		   bInstallBootLine = FALSE;
	         }
              }
              else
              {
                 // Problem getting an alias or adding a driver to the listbox

                 LocalFree((HANDLE)pIDriver);
                 pIDriver = NULL;                
                 return FALSE; //ERROR
              }
           }
        }
        else
            return FALSE; //ERROR
    }
    if (pIDriver->bRelated == TRUE)
    {
      int i;
      static char szTemp[MAXSTR];

      bCopyingRelated = TRUE;
      for (i = 1; infParseField(pIDriver->szRelated, i, szTemp);i++)
	      InstallDrivers(hWnd, hWndAvail, szTemp);
    }    
    return TRUE;
}


/*
**  SelectInstalled()
**
**  Return a boolean value indicating whether the passed driver is 
**  configurable.
*/
BOOL NEAR PASCAL SelectInstalled(HWND hwnd, PIDRIVER pIDriver)
{
    DRVCONFIGINFO DrvConfigInfo;
    
    wsStartWait();
    //
    //
    //
    if (pIDriver->hDriver == NULL ) 
	    pIDriver->hDriver = OpenDriver(pIDriver->szFile, NULL, 0L);

    if (pIDriver->hDriver)
    {
    	     InitDrvConfigInfo(&DrvConfigInfo, pIDriver);
                    
            if (SendDriverMessage( pIDriver->hDriver, DRV_INSTALL, 0L, 
                    (LONG)(LPDRVCONFIGINFO)&DrvConfigInfo ) == DRVCNF_RESTART)
                    bRestart = TRUE;
	    pIDriver->fQueryable = (int)SendDriverMessage(pIDriver->hDriver, 
                DRV_QUERYCONFIGURE, 0L, 0L);

 	    if (pIDriver->fQueryable)
		    if (SendDriverMessage(pIDriver->hDriver, DRV_CONFIGURE,
			(LONG)hwnd, (LONG)(LPDRVCONFIGINFO)&DrvConfigInfo) 
				                            == DRVCNF_RESTART)
	                    bRestart = TRUE;
     }
     else
     {
	     OpenDriverError(hwnd, pIDriver->szDesc, pIDriver->szFile);
	     wsEndWait();	     		     
	     return(FALSE);
     }
     CloseDriver(pIDriver->hDriver, 0L, 0L);	
     pIDriver->hDriver = NULL;
     wsEndWait();
     return(TRUE);
}

/*
**  InitDrvConfigInfo()
**
**  Initialize Driver Configuration Information.
*/
void NEAR PASCAL InitDrvConfigInfo( lpDrvConfigInfo, pIDriver )
LPDRVCONFIGINFO lpDrvConfigInfo;
PIDRIVER        pIDriver;
{
    lpDrvConfigInfo->dwDCISize          = sizeof(DRVCONFIGINFO);
    lpDrvConfigInfo->lpszDCISectionName = pIDriver->szSection;
    lpDrvConfigInfo->lpszDCIAliasName   = pIDriver->szAlias;
}

/*
**  GetValidAlias()
**
**  Create a valid alias name for a type.  Searches the system.ini file
** in the drivers section
*/
BOOL NEAR PASCAL GetValidAlias(HWND hwnd, PSTR pstrType, PSTR pstrSection)
{
    #define MAXDRVTYPES 10
    #define MAXMCITYPES 10
    char *keystr;
    static char allkeystr[MAXSTR];
    BOOL found = FALSE;
    int val, maxval = 0, typelen;
    
    typelen = strlen(pstrType);
    GetPrivateProfileString(pstrSection, NULL, NULL, allkeystr, 
					sizeof(allkeystr), szSysIni);
    keystr = allkeystr;		
    while (*keystr != NULL)
    {
       if (!strncmpi(keystr, pstrType, typelen) && ((keystr[typelen] > '0' &&
                                                    keystr[typelen] <= '9') ||
						    keystr[typelen] == NULL ))
       {
	  found = TRUE;
          val = atoi(&keystr[typelen]);
          if (val > maxval)
	     maxval = val;
       }
       keystr = &keystr[strlen(keystr) + 1];
    }

    if (found)
    {
      if (strncmpi(pstrSection,szMCI,lstrlen(pstrSection)) == 0)
      {
        if ( maxval == MAXMCITYPES)
            return FALSE; // too many of my type!
      }
      else 
	if (strncmpi(pstrType, szMIDI, strlen(szMIDI)) == 0 || 
                            strncmpi(pstrType, szAUX, strlen(szAUX)) == 0 ||
                              strncmpi(pstrType, szWAVE, strlen(szWAVE)) == 0)
        {
            if (maxval == MAXDRVTYPES)
                return FALSE; // too many of the special case!
        }
        else 
            return FALSE;

      pstrType[typelen] = (char)(maxval + '1');
      pstrType[typelen+1] = '\0';
    }
        
    return TRUE;
}


BOOL NEAR PASCAL IsConfigurable(PIDRIVER pIDriver, HWND hwnd)
{

    wsStartWait();
    //
    // have we ever checked if this driver is queryable?
    //
    if ( pIDriver->fQueryable == -1 )
    {
        //
        // have we ever opened this driver?
        //
        if ( pIDriver->hDriver == NULL ) 
		pIDriver->hDriver = OpenDriver(pIDriver->szAlias, 
                    pIDriver->szSection, 0L);

        if (pIDriver->hDriver)
	{
            pIDriver->fQueryable = (int)SendDriverMessage(pIDriver->hDriver, 
                DRV_QUERYCONFIGURE, 0L, 0L);
            CloseDriver(pIDriver->hDriver, 0L, 0L);
  	    pIDriver->hDriver = NULL;
        }
        else
	{
	     pIDriver->fQueryable = 0;
	     OpenDriverError(hwnd, pIDriver->szDesc, pIDriver->szFile);
	     wsEndWait();	     
	     return(FALSE);
         }
    }                                         
    wsEndWait();
    return((BOOL)pIDriver->fQueryable);
}

void NEAR PASCAL RemoveAlreadyInstalled(PSTR szFile, PSTR szSection)
{
    int iIndex;
    PIDRIVER pIDriver;

    iIndex = (int)SendMessage(hlistbox, LB_GETCOUNT, 0, 0L);
    while ( iIndex-- > 0)
      if ( (int)(pIDriver = (PIDRIVER)SendMessage(hlistbox, LB_GETITEMDATA, iIndex, 0L)) != LB_ERR)
      {

	if (!FileNameCmp(pIDriver->szFile, szFile))
	{
	    PostRemove(hlistbox, pIDriver, FALSE, iIndex);
	    return;
        }
      }
     CheckIniDrivers(szFile, szSection);
}
     

void NEAR PASCAL CheckIniDrivers(PSTR szFile, PSTR szSection)
{
    static char allkeystr[MAXSTR * 2];
    static char szRemovefile[20];
    char *keystr;
 
    GetPrivateProfileString(szSection, NULL, NULL, 
   		                    allkeystr, sizeof(allkeystr), szSysIni);
			    
    keystr = allkeystr;			
    while (strlen(keystr) > 0)
    {
	    
         GetPrivateProfileString(szSection, keystr, NULL, szRemovefile, sizeof(szRemovefile), szSysIni);

         if (!FileNameCmp(szFile, szRemovefile))
               RemoveDriverEntry(keystr, szFile, szSection, FALSE);
          keystr = &keystr[strlen(keystr) + 1];		  
    }
}

void NEAR PASCAL RemoveDriverParams(LPSTR szFile)
{
   for(;*szFile == ' '; szFile++);
   for(;*szFile != ' ' && *szFile != NULL; szFile++);
   if (*szFile == ' ')
      *szFile = '\0';
}
