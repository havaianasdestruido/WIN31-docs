/***************************************************************************

MODULE:


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "pro.h"
#include "logpro.h"


#define US_CODEPAGE 437
extern int xDisplayFont, yDisplayFont;
extern BOOL gbWin3to31;

// Local prototypes

WORD FAR PASCAL fontCopy(int msg, int n, LPSTR szFile);
void PRIVATE wsMungeWinIniForTT(PINF pinf);
void PRIVATE wsLogFontInfo(BOOL bXlat, PSTR szFont, PSTR szInfSect,
                           PINF pinf, WORD wFT, LPLOG_ENTRY *plplog);

BOOL PRIVATE GetFontAspect(LPSTR szFile, int *x, int *y, PSTR szRes)
{
	char buf1[20];

	infParseField(szFile,3,szRes,MAX_ASPECT_STR_LEN);

	if (infParseField(szRes,2,buf1,sizeof(buf1)))
		*x = atoi(buf1);
	else {
      *x = -1;
		return FALSE;
   }

	if (infParseField(szRes,3,buf1,sizeof(buf1)))
		*y = atoi(buf1);
	else {
	   *y = -1;
      return FALSE;
   }

   return TRUE;
}

int abs(int val)
{
	if (val < 0)
		return -val;
	else
		return val;
}

// this assumes that the font module name is the same as the font
// file name (generally this is true)

BOOL PUBLIC FontLoaded(LPSTR lpFileName)
{
	char szModule[20];
	PSTR ptr;

	lstrcpy(szModule, lpFileName);
	ptr = szModule;

	// strip of the extension
	while (*ptr && (*ptr != '.'))
	      ptr++;
	*ptr = 0;

	return GetModuleHandle(szModule);
}

/* void PUBLIC wsAddTTFonts(void);
 *
 * Function will add the TrueType fonts to the file object list.
 *
 * ENTRY: None.
 *
 * EXIT: None.
 *
 */
void PUBLIC wsAddTTFonts(void)
{
   PINF  pinf;
   char  szTTF[MAX_FILE_SPEC];
   char  szFOT[MAX_FILE_SPEC];

   WinAssertE(pinf = infFindSection(NULL, wsLoadSz(IDS_TTFONTS,NULL,0)));

   while ( pinf ) {
      
      infParseField(pinf,1,szFOT,sizeof(szFOT));    // Get name of the .FOT filename.
      infParseField(pinf,3,szTTF,sizeof(szTTF));    // Get name of the .TTF filename.

      if ( szTTF[0] && szFOT[0] ) {
         wsAddFileObject(szFOT,FT_TTFONTS,FF_FONT,gohDstSystem,NULL,pinf);
         wsAddFileObject(szTTF,FT_TTFONTS,0,gohDstSystem,NULL,pinf);
      }
      pinf = infNextLine(pinf);
   }
}

/* void PUBLIC wsAddFonts(int xDisp,int yDisp,int iSectID, WORD wFT, WORD wFF,
 *                        LPLOG_ENTRY *plplog, BOOL bAddNew);
 *
 * This function is responsible for adding any necessary bitmap, vector, or
 * system fonts to the file object list so that they can later be copied and
 * installed into win.ini. This function will also log the needed editing data
 * into the linked list of editing work items.
 *
 * ENTRY: xDisp - int representing the X logical pels/inch to be
 *                used in selecting appropiate font.
 *
 *        yDisp - int representing the Y logical pels/inch to be
 *                used in selecting appropiate font.
 *
 *        iSectID - Setup.inf section name resource ID from which fonts
 *                  will be selected.
 *
 *        wFT - A filetype word to be placed into the file object data
 *              structure with each font file.
 *
 *        wFF - File flag word.
 *
 *        plplog - Pointer to pointer to a profile linked list of log data
 *                 structure. New log nodes will be added to the list so
 *                 we can properly edit the .ini files to reflect the new
 *                 font installations.
 *
 *        bAddNew - This BOOL value indicates to the function whether new
 *                  fonts are being added or old fonts are being logged for
 *                  removal. If were adding fonts the filenames must be added
 *                  to the object list, but if were removing fonts, we only
 *                  need log the removal editing info into the log.
 * EXIT: None.
 *
 */
void PUBLIC wsAddFonts(xDisp, yDisp, iSectID, wFT, wFF, plplog, bAddNew)
int     xDisp;
int     yDisp;
int     iSectID;
WORD    wFT;
WORD    wFF;
LPLOG_ENTRY *plplog;
BOOL    bAddNew;
{
   PINF    pinf;
   BOOL    bXlat;
   BOOL    bXlatLatch = FALSE;  // Use a latch BOOL so I can tell if ANY translation occured. 
   BOOL    bFontFound = FALSE;
   OHANDLE ohCurrent = 0;
   OHANDLE ohSave;
   int     x, y;
   int     xFont = 0;
   int     yFont = 0;
   char    szBuf[MAX_SECT_NAME_LEN];
   char    szRes[MAX_ASPECT_STR_LEN];
   char    szVector[MAX_DESC_LEN];
   char    szInfSect[MAX_SECT_NAME_LEN];

   ohSave = GetDefaultInfObject();

   while( bFontFound == FALSE ) {
      wsLoadSz(iSectID,szInfSect,sizeof(szInfSect));
      pinf = infFindSection(NULL,szInfSect);

      // run through all fonts, for the font set with the closest values to the
      // xDisp and yDisp parameters, store those as the font aspect values.

      while( pinf ) {
         if ( GetFontAspect(pinf,&x,&y,szRes) ) {
            if ((abs(x - xDisp) + abs(y - yDisp)) < (abs(xFont - xDisp) + abs(yFont - yDisp))) {
               xFont = x;
               yFont = y;
            }
         }
         pinf = infNextLine(pinf);
      }
      /*
       * Ok, I better expalne this pretty well. If this is a first time install and
       * The user is installing an OEM display we'll need to select bitmap and vector
       * fonts from the OEM disk set. But, there is one catch, were only going to
       * install the OEM fonts if we find an EXACT match. Then, we will install the
       * closest font set from setup.inf IF no translation occured. This is important
       * becasue if translation occured while installing fonts from the OEM disks, we
       * really don't need to install fonts from our disk set.
       */
      if ( fFirstTime && (gohSetupInf != GetDefaultInfObject()) ) {
         DPRINTF(("OEM Display chosen: Display = %d %d Font = %d %d\n",xDisp,yDisp,xFont,yFont))
         if ( (xFont != xDisp) || (yFont != yDisp) ) {
            SetDefaultInfObject(gohSetupInf);
            continue;
         }
      }
      DPRINTF(("Font aspect to use %d %d\n", xFont, yFont))

      /*  now xFont & yFont are set to the values of the closest font set. Now add
       *  this font set to the file objext list. Also, remember to install the scalable
       *  vector fonts identified as "CONTINUOUSSCALING"
       */
      pinf = infFindSection(NULL,szInfSect);

      if ( fFirstTime )
         wsLoadSz(IDS_CONTINUOUSSCALING,szVector,sizeof(szVector));

      while( pinf ) {
         GetFontAspect(pinf,&x,&y,szRes);
         if ( (x == xFont) && (y == yFont) || (fFirstTime && (!lstrcmpi(szRes,szVector))) ) {
            bFontFound = TRUE;   // We found at least one font.
            if ( bAddNew ) {
               infParseField(pinf,1,szBuf,sizeof(szBuf));
               bXlatLatch |= bXlat = wsAddFileObject(szBuf,wFT,(FF_FONT|wFF),
                                                     gohDstSystem,NULL,pinf);
            }
            else {
               bXlat = FALSE;
               szBuf[0] = '\0';
            }
            /*
             *  If filename translation occurs, a new filename will be returned in
             *  szBuf. For this reason, we'll need to add the font installation instructions
             *  to the log after the call to wsAddFileObject. In addition, if translation
             *  has taken place, we now get szLHS info from setup.inf, not oem*.inf.
             */
            if ( plplog )
               wsLogFontInfo(bXlat,szBuf,szInfSect,pinf,wFT,plplog);
         }
         pinf = infNextLine(pinf);
      }
      if (! bFontFound ) {
         ohCurrent = GetDefaultInfObject();
         if ( gohSetupInf == ohCurrent ) {
            bFontFound = TRUE;              // No more places to look for fonts !!
            WinAssert(FALSE);
         }
         else
            /*  Ok, were dealing with a .inf file thats not setup.inf so we'll
             *  need to temporarly switch to setup.inf to find fonts.
             */
            SetDefaultInfObject(gohSetupInf);
      }
      else {
         /*
          *  This is the new code that will cause us to install the closest font set
          *  from setup.inf for OEM displays during first time install. We'll only do
          *  this if we did NOT translate any of the fonts from the OEM .inf file.
          */ 
         if ( fFirstTime && (gohSetupInf != GetDefaultInfObject()) && !bXlatLatch ) {
            SetDefaultInfObject(gohSetupInf);
            bFontFound = FALSE;
         }
      }
   }
   SetDefaultInfObject(ohSave);
}

/* void PRIVATE wsLogFontInfo(BOOL bXlat, PSTR szFont, PSTR szInfSect,
 *                            PINF pinf, WORD wFT, LPLOG_ENTRY *plplog);
 *
 * Function is responsible for adding the win.ini and system.ini font
 * installation information to the log for future editing.
 *
 * Sprcial Note: If this function is called with bXlat == FALSE and
 *               szFont[0] == NULL then we add the LHS font profile
 *               to the log with a NULL RHS. This will cause the font
 *               entry to be removed from win.ini
 *
 * ENTRY: bXlat - Tells us is the font name was translated.
 *
 *        szFont - Font Name.
 *
 *        szInfSect - Pointer to .inf section name from which the font
 *                    installation information can be parsed.
 *
 *        pinf - Pointer to font information in the "current" .inf file.
 *
 *        wFT - Tells us what type of font were dealing with.
 *
 *        plplog - Pointer to the profile log data structure.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsLogFontInfo(bXlat,szFont,szInfSect,pinf,wFT,plplog)
BOOL        bXlat;
PSTR        szFont;
PSTR        szInfSect;
PINF        pinf;
WORD        wFT;
LPLOG_ENTRY *plplog;
{
   PINF          pSetupInf;
   INF_NODE_TAG  InfObject;
   char          szBuf2[MAX_FILE_SPEC];
   char          szLHS[MAX_DESC_LEN];
   char          szIniSect[MAX_SECT_NAME_LEN];

   if ( wFT == FT_BMFONTS ) {
	   wsLoadSz(IDS_FONTS,szIniSect,sizeof(szIniSect));
      if ( bXlat ) {  // shit! translation occured, use setup.inf, not pinf.
         GLGetObject(glhInfList,gohSetupInf,(LPSTR)&InfObject);
         pSetupInf = InfObject.pinfLocation;
         WinAssertE(pSetupInf = infFindSection(pSetupInf,szInfSect));
         while( pSetupInf ) {
            infParseField(pSetupInf,1,szBuf2,sizeof(szBuf2));
            if (! lstrcmpi(szFont,szBuf2) ) {
               infParseField(pSetupInf,2,szLHS,sizeof(szLHS));
               break;
            }
            else
               pSetupInf = infNextLine(pSetupInf);
         }
      }   
      else
         infParseField(pinf,2,szLHS,sizeof(szLHS));

      if ( szFont[0] )
         *plplog = LogProfileWrite(*plplog,szIniSect,szLHS,FileName(szFont),"win.ini");
      else
         *plplog = LogProfileWrite(*plplog,szIniSect,szLHS,(LPSTR)"","win.ini");
   }
   else {
      wsLoadSz(IDS_BOOT,szIniSect,sizeof(szIniSect));

      switch( wFT ) {
         case FT_SYSFONTS:
            wsLoadSz(IDS_SYSFONT_PROF,szLHS,sizeof(szLHS));
            break;

         case FT_OEMFONTS:
            wsLoadSz(IDS_OEMFONT_PROF,szLHS,sizeof(szLHS));
            break;

         case FT_FIXEDFONTS:
            wsLoadSz(IDS_FIXFONT_PROF,szLHS,sizeof(szLHS));
            break;
      }
      *plplog = LogProfileWrite(*plplog,szIniSect,szLHS,FileName(szFont),szSystemIni);
   }
}

/* BOOL PUBLIC DisplayEquFont(PSTR szAspect,int *xDisp,int *yDisp,int *xFont,int *yFont);
 *
 * ENTRY: szAspect - Pointer to buffer containing a setup.inf style aspect
 *                   ratio string of the form "ZZZ,XXX,YYY".
 *
 *        xDisp - Pointer to an int in which the X logical pels/inch
 *                will be returned (derived from szAspect.)
 *
 *        yDisp - Pointer to an int in which the Y logical pels/inch
 *                will be returned (derived from szAspect.)
 *
 *        xFont - Pointer to an int in which the X logical pels/inch
 *                for the current system font will be returned.
 *
 *        yFont - Pointer to an int in which the Y logical pels/inch
 *                for the current system font will be returned.
 *
 * EXIT: TRUE  = the suspected driver matches aspects with the current display
 *	      FALSE = aspects don't match
 *
 */
BOOL PUBLIC DisplayEquFont(PSTR szAspect, int *xDisp, int *yDisp, int *xFont, int *yFont)
{
	HDC        hdc;
   TEXTMETRIC tm;
	char       szX[6];
   char       szY[6];

	/* get params from the current system font. */

   hdc = GetDC(NULL);

   /*  Seems silly, but tmDigitizedAspectX returns the DPI for the Y dimension
    *  and tmDigitizedAspectY returns the DPI for the X direction.
    */

   if ( hdc ) {
      if ( GetTextMetrics(hdc,&tm) ) {
         *yFont = tm.tmDigitizedAspectX;
         *xFont = tm.tmDigitizedAspectY;
      }
   }
	ReleaseDC(NULL,hdc);

	/* now get the same from the driver refrenced by pinf */

   if ( szAspect ) {
      infParseField(szAspect,2,szX,sizeof(szX));
      *xDisp = atoi(szX);

      infParseField(szAspect,3,szY,sizeof(szY));
      *yDisp = atoi(szY);
   }
	DPRINTF(("DisplayEquFont()\n"))
	DPRINTF(("  driver:%d,%d  current system font:%d,%d\n", *xDisp, *yDisp, *xFont, *yFont))

	return ((*xDisp == *xFont) && (*yDisp == *yFont));
}

/* void PUBLIC AddOldAppFonts(PSTR szGrabber, LPLOG_ENTRY *plplog, WORD wFF);
 *
 * Function is responsible for adding oldapp font files to the
 * file object list.
 *
 *	ENTRY:  szGrabber -  used a key for finding old app fonts.
 *
 *         plplog - Pointer to pointer to a profile linked list of log data
 *                  structure. New log nodes will be added to the list so
 *                  we can properly edit the .ini files to reflect the new
 *                  oldapp font installations.
 *
 *         wFF - File flag to be or'ed with FF_FONT when file object is added
 *               to the object list.
 *
 * EXIT: None.
 *
 * NOTES: Please note that it is acceptable to pass a NULL pointer for the
 *        plplog argument. In the plplog == NULL case the function will
 *        still add oldapp font file objects to the filelist but will not
 *        log any profile writes.
 *
 */
void PUBLIC AddOldAppFonts(szGrabber, plplog, wFF)
PSTR        szGrabber;
LPLOG_ENTRY *plplog;
WORD        wFF;
{
	PINF    pinf;
   BOOL    bFontFound = FALSE;
   BOOL    bLastResort = FALSE;
   OHANDLE ohCurrent = 0;
   OHANDLE ohSave;
	int     i;
	char    szSect[MAX_SECT_NAME_LEN];
	char    buf[MAXSTR];
   int     CodePage;
	int     ver;

   ohSave = GetDefaultInfObject();

	ver = DosVersion();
	if (LOBYTE(ver) > 3 || (LOBYTE(ver) == 3 && HIBYTE(ver) >= 30)) {
		
      CodePage = GetCodePage();        // dos 3.3 or higher
	}
   else {
		infLookup("data.defxlat", buf, sizeof(buf));  // old bogus doses
		CodePage = atoi(buf);
	}
   DPRINTF(("DosVersion=%x\n", DosVersion()))
	DPRINTF(("CodePage=%d\n", CodePage))

	// add more code pages here
		
	switch (CodePage) {
	   case US_CODEPAGE:	// US code page
		   i = 1;
		   break;

      case 850:
         i = 2;
         break;

	   default:
		   i = 1;	   	// 437 fonts
	}
   wsLoadSz(IDS_386SECTION, szSect, sizeof(szSect));
   pinf = infFindSection(NULL, szGrabber);

   while(! bFontFound ) {
      while( pinf ) {
			if ( infParseField(pinf,i,buf,sizeof(buf)) ) {
            bFontFound = TRUE;
            wsAddFileObject(buf,FT_WOAFONT,(wFF|FF_FONT),gohDstSystem,NULL,pinf);
            if ( plplog )
               *plplog = LogProfileWrite(*plplog,szSect,FileName(buf),FileName(buf),szSystemIni);
         }
         pinf = infNextLine(pinf);
		}
      if (! bFontFound ) {
         ohCurrent = GetDefaultInfObject();
         if ( ohCurrent == gohSetupInf ) {
            if (! bLastResort ) {
               pinf = infFindSection(NULL,"VGA.3GR");
               bLastResort = TRUE;
            }
            else {
               bFontFound = TRUE;      // No more places to look for fonts !!
               WinAssert(FALSE);       // Something really bad has happened !!
            }
         }
         else {
            /*  Ok, were dealing with a .inf file thats not setup.inf so we'll
             *  need to temporarly switch to setup.inf to find fonts.
             */
            SetDefaultInfObject(gohSetupInf);
            pinf = infFindSection(NULL, szGrabber);
         }
      }
   }
   SetDefaultInfObject(ohSave);
}

#if 0

/* void PUBLIC wsCleanUpFonts(void);
 *
 * This function will clean out the [fonts] section of win.ini based upon
 * the following algorythem:
 *
 * 1.) Iterate each line in the [fonts] section and parse the font name.
 *
 * 2.) determine if that font has been loaded via FontLoaded(); call
 *     which relies on GetModuleHandle(); and assumes font module name
 *     is the same as the font name.
 *
 * 3.) If the font is not loaded, remove it.
 *
 * ENTRY: None
 *
 * EXIT: None
 *
 */
void PUBLIC wsCleanUpFonts(void)
{
   char   szSect[MAX_SECT_NAME_LEN];
   char   szRHS[MAXPATHLEN];
   HANDLE hBuf;
   LPSTR  lpBuf;

   wsLoadSz(IDS_FONTS,szSect,sizeof(szSect));    // Get section name.

   if (! (hBuf = wsGetSectionProfiles(szSect)) ) // Get pointer to section profiles.
      return;

   lpBuf = GlobalLock(hBuf);   // Trade handle for pointer to profile strings.

   while ( *lpBuf && *(lpBuf+1) ) {  // Double NULL terminated list.

      GetProfileString(szSect,lpBuf,(LPSTR)"",szRHS,sizeof(szRHS));

      if (! FontLoaded(FileName(szRHS)) )        // if the font's not loaded,
         WriteProfileString(szSect,lpBuf,NULL);  // delete it from win.ini !!

      // Now, seek to next profile in lpBuf.

      while( *lpBuf )
         ++lpBuf;      // Seek to end of current profile.
      ++lpBuf;         // Increment pointer to beginning of next profile.
   }
   GlobalUnlock(hBuf);
   GlobalFree(hBuf);
}

#endif

