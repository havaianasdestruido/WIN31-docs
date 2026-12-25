/*  REMOVE.C
**
**  Copyright (C) Microsoft, 1990, All Rights Reserved.
**
**  Multimedia Control Panel Applet for removing 
**  device drivers.  See the ispec doc DRIVERS.DOC for more information.
**  
**  History:
**
**      Thu Oct 17 1991 -by- Sanjaya
**      Created. Originally part of drivers.c 
*/

#include <windows.h>
#include <mmsysver.h>
#include <mmsystem.h>
#include <memory.h>
#include <direct.h>
#include <string.h>
#include <stdlib.h>
#include <cpl.h>
#include <cphelp.h>

#include "drivers.h"
#include "sulib.h"

BOOL     NEAR PASCAL SetValidAlias      (PSTR, PSTR);
int      NEAR PASCAL FileNameCmp	(char far *, char far *);
void     NEAR PASCAL RemoveDriverEntry  (PSTR, PSTR, PSTR, BOOL);
BOOL     NEAR PASCAL IsOnlyInstance     (HWND, PIDRIVER);
BOOL     NEAR PASCAL FindBootDriver     (char *);
PSTR     NEAR PASCAL strstri            (PSTR, PSTR);
/* 
**  PostRemove()
**
**  Mark an installed driver for removal later AND remove the driver's entry 
**  in SYSTEM.INI to avoid conflicts when we add or remove later.
*/
BOOL NEAR PASCAL PostRemove(hWnd, pIDriver, bLookAtRelated, iIndexMain)
HWND hWnd;
PIDRIVER    pIDriver;
BOOL        bLookAtRelated;
int     iIndexMain;
{
	
    char *keystr;
    static char allkeystr[MAXSTR];
    char szfile[MAXPATH];
    
    if (pIDriver)     // Remove an installed driver 	    
    {
        GetPrivateProfileString(pIDriver->szSection, pIDriver->szAlias,
                  pIDriver->szFile, pIDriver->szFile, MAXPATH, szSysIni);
	if (bLookAtRelated && (!bRelated || pIDriver->bRelated))
           strcpy(szRestartDrv,  pIDriver->szDesc);


        if (pIDriver->hDriver == NULL)
            pIDriver->hDriver = OpenDriver(pIDriver->szAlias,
			                         pIDriver->szSection, 0L);
        if (pIDriver->hDriver)
	{
  	   SendDriverMessage(pIDriver->hDriver, DRV_REMOVE, 0L, 0L);
           CloseDriver(pIDriver->hDriver, 0L, 0L);
   	   pIDriver->hDriver = NULL;
	}
     
        SendMessage(hWnd, LB_DELETESTRING, iIndexMain, 0L); 
        if (bLookAtRelated)
	{
	     char allkeystr[MAXSTR];
	     

             if (GetPrivateProfileString(szRelatedDesc, pIDriver->szAlias,
		       allkeystr, allkeystr, sizeof(allkeystr), szControlIni))
  	     {
               int i, iIndex;
	       BOOL bFound;
	       PIDRIVER pIDriver;
               static char szTemp[MAXSTR];
      
               for (i = 1; infParseField(allkeystr, i, szTemp);i++)
	       {
                 bFound = FALSE;
		 
                 iIndex = (int)SendMessage(hWnd, LB_GETCOUNT, 0, 0L);
                 while ( iIndex-- > 0  && !bFound)
                   if ( (int)(pIDriver = (PIDRIVER)SendMessage(hWnd, LB_GETITEMDATA, iIndex, 0L)) != LB_ERR)

	              if (!FileNameCmp(pIDriver->szFile, szTemp))
		      {
		         PostRemove(hWnd, pIDriver, FALSE, iIndex);
		         bFound = TRUE;
    	              }
               }
            }
            
        }

        // Remove the driver entry from SYSTEM.INI so you don't 
        // conflict with other drivers.  

        GetPrivateProfileString(pIDriver->szSection, NULL, NULL, 
   		                    allkeystr, sizeof(allkeystr), szSysIni);
	keystr = allkeystr;			
	while (strlen(keystr) > 0)
        {
             GetPrivateProfileString(pIDriver->szSection, keystr, NULL, szfile, sizeof(szfile), szSysIni);
	     if (!FileNameCmp(pIDriver->szFile, szfile))
                 RemoveDriverEntry(keystr, pIDriver->szFile, pIDriver->szSection, bLookAtRelated);
             keystr = &keystr[strlen(keystr) + 1];		  
        }
    }
    else
	  return FALSE;      
    return TRUE;
}



void NEAR PASCAL RemoveDriverEntry (szKey, szFile, szSection, bLookAtRelated)
PSTR szKey, szFile, szSection;
BOOL bLookAtRelated;
{
   
    WritePrivateProfileString(szSection, szKey, NULL, szSysIni);
    WritePrivateProfileString(szUserDrivers, szKey, NULL, szControlIni);
    WritePrivateProfileString(szDriversDesc, szFile, NULL, szControlIni);
    WritePrivateProfileString(szRelatedDesc, szKey, NULL, szControlIni);    
    FindBootDriver(szKey);	        	
    if (bLookAtRelated)
       SetValidAlias(szKey, szSection);
}


/*
**  SetValidAlias()
**
** Check to see if the alias removed would create a hole in the device
** numbering scheme. If so switch the last device number with the deleted one.
*/
BOOL NEAR PASCAL SetValidAlias(PSTR pstrType, PSTR pstrSection)
{
    char *keystr;
    static char allkeystr[MAXSTR];
    static char szExKey[MAXSTR], szExFile[MAXSTR], szExDesc[MAXSTR];
    BOOL bfound = FALSE, bExchange = FALSE;
    int val, maxval = 0, typelen, len;

    // Getting length of alias
    
    len = typelen = strlen(pstrType);
    
    // If the last char on the type is a number don't consider it
    if (pstrType[typelen -1] > '0' && pstrType[typelen - 1] <= '9')
	typelen--;

    // Get all the aliases in the drivers section

    GetPrivateProfileString(pstrSection, NULL, NULL, allkeystr, 
					sizeof(allkeystr), szSysIni);
    keystr = allkeystr;		
    while (*keystr != NULL)
    {
       // Compare the root of the aliases	       
       if (!strncmpi(keystr, pstrType, typelen) && ((keystr[typelen] <= '9' && keystr[typelen] > '0') || keystr[typelen] == NULL))
       {
	       
          //We found a common alias	       
	  bfound = TRUE;
          val = atoi(&keystr[typelen]);
          if (val > maxval)
	  {
	     maxval = val;
	     strcpy(szExKey, keystr);
          }
       }
       //Pointer to next alias
       keystr = &keystr[strlen(keystr) + 1];
    }
    //If we found one
    if (bfound)
    {
	if (len == typelen)	    
	    bExchange = TRUE;
        else
            if (atoi(&pstrType[typelen]) < maxval)
		    bExchange = TRUE;
       
       // We need to exchange it with the one we found	    
       if (bExchange)
       {
           //Exchanging the one in the drivers section in system.ini
	    GetPrivateProfileString(pstrSection, szExKey, NULL, szExFile, 
		                            sizeof(szExFile), szSysIni);
            WritePrivateProfileString(pstrSection, szExKey, NULL, szSysIni);
            WritePrivateProfileString(pstrSection, pstrType, szExFile, szSysIni);

#ifdef TRASHDRIVERDESC 
      //Exchanging the one in the drivers description section of control.ini
	    GetPrivateProfileString(szDriversDesc, szExKey, NULL, szExDesc, sizeof(szExFile), szControlIni);
	    WritePrivateProfileString(szDriversDesc, szExKey, NULL, szControlIni);
	    WritePrivateProfileString(szDriversDesc, pstrType, szExDesc, szControlIni);	    
#endif	    
	    
      //If any related drivers were present under old alias switch them
	    GetPrivateProfileString(szRelatedDesc, szExKey, NULL, szExDesc, sizeof(szExFile), szControlIni); 	    
	    
	    if (strlen(szExDesc))
	    {
 	       WritePrivateProfileString(szRelatedDesc, szExKey, NULL, szControlIni);
	       WritePrivateProfileString(szRelatedDesc, pstrType, szExDesc, szControlIni);	    
            } 
	    
      //If user installed driver under old alias switch them
	    GetPrivateProfileString(szUserDrivers, szExKey, NULL, szExDesc, sizeof(szExFile), szControlIni); 	    
	    
	    if (strlen(szExDesc))
	    {
 	       WritePrivateProfileString(szUserDrivers, szExKey, NULL, szControlIni);
	       WritePrivateProfileString(szUserDrivers, pstrType, szExDesc, szControlIni);	    
            } 	    
            if (FindBootDriver(szExKey))
	    {
	       static char szTemp[MAXSTR];
	       
               GetPrivateProfileString(szBoot, szDrivers, szTemp, szTemp, 
			                     sizeof(szTemp), szSysIni);
               strcat(szTemp, " ");
	       strcat(szTemp, pstrType);		 
               WritePrivateProfileString(szBoot, szDrivers, szTemp, szSysIni);
            }		    
	       
       }
    }
    return(bExchange);
}

/*
**  IsOnlyInstance()
**
**  Check to see if this is the only occurance of an open driver, so we can
**  tell if a DRV_INSTALL message has been sent to the driver yet OR
**  if it is the last instance of the driver so we can send a 
**  DRV_REMOVE message.
*/
BOOL NEAR PASCAL IsOnlyInstance( hwndLB, pIDriver )
HWND hwndLB;
PIDRIVER pIDriver;
{
    int iEntries;
    PIDRIVER    pIDTest;
    
    if (pIDriver == NULL)
        return FALSE;
    
    // Check Installed ListBox

    if ((iEntries = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L)) == LB_ERR)
        iEntries = 0;
    else
        while (iEntries-- > 0)
        {
            pIDTest = (PIDRIVER)SendMessage(hwndLB, LB_GETITEMDATA, iEntries,0L);
            if (pIDTest == NULL)
                continue;
                
            if (pIDriver == pIDTest)
                continue;
                
            if (FileNameCmp(pIDTest->szFile,pIDriver->szFile) == 0)
            {
                return FALSE;
            }
        }

    return TRUE;
}

/*
*   FindBootDriver()
*  Checks to see if the driver alias is on the drivers line of the 
*  boot section. If so the alias is removed from the line. 
*/
BOOL NEAR PASCAL FindBootDriver(char *szKey)
{
    char *ptr;  
    int wKeyLen = (int)strlen(szKey);
    char *endkey;
    static char szDriverline[MAXSTR];

    GetPrivateProfileString("boot", "drivers", szDriverline, szDriverline,
				    MAXPATH, szSysIni);
    ptr = strstri(szDriverline, szKey);
    if (ptr)
    {
	    
	if ((((ptr != szDriverline) && (*(ptr - 1) == ' ' )) ||
	      (ptr == szDriverline)) &&
	    (*(ptr + wKeyLen) == ' ' || *(ptr + wKeyLen) == NULL))
	{
	    endkey = ptr + wKeyLen;
	    while (*endkey)
	      *ptr++ = *endkey++;
	    *ptr = NULL;
	    WritePrivateProfileString("boot", "drivers", szDriverline, 
						    szSysIni);
	    return(TRUE);
	}               
    }
    return(FALSE);    
}               
	

int NEAR PASCAL FileNameCmp(char far *pch1, char far *pch2)
{
    LPSTR pchEOS;
        
    while (*pch1 == ' ') pch1++; // eat spaces
    while (*pch2 == ' ') pch2++; // eat spaces

    for (pchEOS = pch1; *pchEOS && *pchEOS != ' '; pchEOS++);

    return strncmpi(pch1, pch2, pchEOS - pch1);
}


PSTR NEAR PASCAL strstri(PSTR pszStr, PSTR pszKey)
{
     while (pszStr)
        if (!strncmpi(pszStr, pszKey, lstrlen(pszKey)))
	     return(pszStr);
        else
             pszStr++;
     return(NULL);
}