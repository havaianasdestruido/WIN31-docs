/*
 * dsudisp.c - higher level text and popup display code.
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 15, 1989
 *
 *  Modification History:
 *
 *  4/30/91 vlads I changed ChooseOptions function and added case-sensitive
 *            help to it. Before calling function caller should set global
 *            variable gCurrentCSHelp to point to HELPSCREENS array with 
 *            screens connected with options. After return caller should
 *            reset this pointer to NULL.
 *
 *  3/15/89  MC  This is all new code, since I decided to have colors and
 *               popup windows for setup 3.0 I decided to rewrite this code.
 *
 */


/* Microsoft C include files */  

#include <dos.h>     /* for int86() */
#include <stdio.h>   /* for NULL definition, etc. */
#include <stdlib.h>  /* for exit() */
#include <string.h>  /* for strlen and strupr */
#include <malloc.h>
#include "dsu_hdr.h" // standard header for DOS portion of setup
#include "hw_asm_c.inc"

/* SETUP include files */

//#include "setup.h"
//#include "color.h"

/* Functions resolved in this module and used only in this module: */

void fnMySprintf(LPSTR, char**, char*,int);
void fnDisplayOpt(char*, BYTE, BYTE);
void fnPaintHelpInfo(HELPSCREENS,unsigned,BOOL,BOOL*,char**);
void fnPaintCSHelpInfo(HELPSCREENS,unsigned,BOOL,BOOL*,char**);
void fnOptSprintf(LPSTR, unsigned char*, unsigned char*,int);

/* fnMySprintf(SrcStr LPSTR, SubStr char**, DstStr char*,int iDestSize)
 *
 * fnMySprintf() this function is a crude but sufficent substitute for
 *               sprintf(). The first argument is a pointer to the text
 *               string. The second argument is a string pointer to the
 *               string that is to be substituted into the window text.
 *               The last argument is a pointer to a buffer. This is the
 *               buffer in which the new string will be formed.
 *
 * ENTRY: String pointers for the source, substitute string, and destination
 * EXIT:  Returns a filled destination buffer.
 */
void fnMySprintf(lpszOrigString, npszSubString, npszDstBuf,iDestSize)
LPSTR lpszOrigString;
char **npszSubString;
char *npszDstBuf;
int  iDestSize;
{
   int    iSubIndex;
   int    iLen = 0,iRightLen = 0;
   int    iMaxToMove = iDestSize - 1;

   ++lpszOrigString;      /* skip past the period in the string */

   /* Loop is continuing until it reaches NULL or # of characters
    * copied exceeds sizoef destination buffer - 1
    */

   while (*lpszOrigString != NULLCHAR && iLen < iMaxToMove )
   {
      if (*lpszOrigString != varText)
      {
         *npszDstBuf = *lpszOrigString;
         ++lpszOrigString;
         ++npszDstBuf;
         ++iLen;
      }
      else
         if (ISDIGIT(*(lpszOrigString+1)))
         {
            /* Calculate index in substitute string array            */
	         iSubIndex =  *(lpszOrigString+1) - '0';

            /* Calculate max # of characters we are allowed to subst
             * withour overwriting the buffer. It is min of length of
             * subst string and # of chars left in buffer
             */
            iRightLen = MIN((int)strlen(npszSubString[iSubIndex]),iMaxToMove-iLen);

            /* Copy calculated # of characters to destination buffer */
            strncpy(npszDstBuf,npszSubString[iSubIndex],iRightLen);
            npszDstBuf += iRightLen;
	         lpszOrigString += 2;
            iLen += iRightLen;
         }
         else
         {         
	         *npszDstBuf = *lpszOrigString;
	         ++lpszOrigString;
	         ++npszDstBuf;
            ++iLen;
         }
   }

   *npszDstBuf = NULLCHAR;

}

/* fnDrawStandardFooter(color, char*,...)
 *
 * DrawStandardFooter will paint the footer onto the main screen. 
 *
 *
 * ENTRY:
 * EXIT:
 */
void fnDrawStandardFooter(Color, pFooterOpts, ...)
BYTE      Color;
char*     pFooterOpts;
{
   char**             pOptStr;
   BYTE               xpos = 2;    /* start at column 2 */

   pOptStr = &pFooterOpts;

   CLRSTDFOOTER(Color);

   while( *pOptStr ) {                             /* Paint footer text */
      TextOutAbs(xpos,MAXSCREENSIZE,*pOptStr,
		 strlen(*pOptStr),(Color));
      xpos = xpos + (BYTE)(2 + strlen(*pOptStr));  /* Two spaces      */
      *pOptStr++;                                  /* between options */
   }
}

/* fnPaintErrorText(LPTEXTLINE, char*, unsigned, char*, ...);
 *
 * fnPaintErrorText will paint the given error message screen to the display.
 *                  The string given in npszSubStrings will be inserted into
 *                  the error popup.
 *
 * ENTRY: LPTEXTLINE     : is a pointer to an error screen. 
 *        npszSubStrings : is a string that will be substituted into the
 *                         pop-up at the indicated location.
 *                         (see sutext.c for explanation.)
 *        unsigned       : this argument is a flag that can take on any of
 *                         the following mutually exclusive values:
 *
 *                         FATAL     = The function will process the F3
 *                                     keypress and will never return to the
 *                                     caller.
 *
 *                         NON_FATAL = Function will exit to DOS on F3 and
 *                                     will return to caller on an ENTER
 *                                     keystroke. In this mode the function
 *                                     will also take care of saving and
 *                                     restoring the background screen.
 *
 *                         CUSTOM    = Functon will not do any keyboard
 *                                     processing. caller is also expected
 *                                     to save and restore background screen.
 *
 *        char*,...      : These are the footer options that will be painted
 *                         into the footer of the error popup.
 *
 * EXIT:  None
 *
 */
void fnPaintErrorText(lpErrScr, npszSubs, ErrTypeFlag, FooterOpts,...)
LPTEXTLINE      lpErrScr;
char            **npszSubs;
unsigned        ErrTypeFlag;
char            *FooterOpts;
{        
   BYTE              x;
   BYTE              y;
   char              **Optp;
   unsigned short    i = 0;
   static char       npszBuff[EWINLENGTH+10];

   if ( ErrTypeFlag == NON_FATAL )  /* if NON_FATAL save background */
      fnSaveScreen();

   CLRSTDFOOTER(STDFOOTERCOLOR);    /* always clear the standard footer */
   
   TextOutAbs(ELEFT,ETOP,ErrWindowTop,EWINLENGTH,ERRTEXTCOLOR); /* win top */

   while ( lpErrScr[i].line != NULL) {
      TextOutAbs(ELEFT,lpErrScr[i].y,
		 ErrWindowMiddle,EWINLENGTH,  /* Blank out requested Line */
		 ERRTEXTCOLOR);

      if (*(lpErrScr[i].line) == varline) {
	 fnMySprintf(lpErrScr[i].line,npszSubs,npszBuff,EWINLENGTH);
	 TextOutAbs(lpErrScr[i].x,lpErrScr[i].y,npszBuff, /* paint text  */
		    strlen(npszBuff),ERRTEXTCOLOR);         /* with insert */
	 }
      else /* paint regular text (no insert text */
      	 TextOutAbs(lpErrScr[i].x,lpErrScr[i].y,lpErrScr[i].line,
		               lstrlen(lpErrScr[i].line),ERRTEXTCOLOR);
      ++i;
   }
   /* Paint in some room at the bottom of the window for the footer */

   x = (BYTE)ELEFT;
   y = (BYTE)(ETOP+i+1);
   TextOutAbs(x,y,ErrWindowMiddle,EWINLENGTH,ERRTEXTCOLOR);
   TextOutAbs(x,(BYTE)(y+1),ErrWindowMiddle,EWINLENGTH,ERRTEXTCOLOR);
   TextOutAbs(x,(BYTE)(y+2),ErrWindowBottom,EWINLENGTH,ERRTEXTCOLOR);

   /* Paint in the footer options */

   Optp = &FooterOpts;
   TextOutAbs((BYTE)(x+1),y++,ErrFooterLine,EWINLENGTH-2, /* Paint separator line */
	     (ERRFOOTERTEXTCOLOR));

   x += 3;    /* Start Options three chars from the left side of window */   
   while ( *Optp ) {
      TextOutAbs(x,y,*Optp,strlen(*Optp),
		(ERRFOOTERTEXTCOLOR));     /* Paint footer option text */
      x = x + (BYTE)(strlen(*Optp) + 2);   /* Adjust X coordinate for next */
      *Optp++;                             /* option string */
   }
   if ( ErrTypeFlag == CUSTOM ) /* If custom error pop-up return to caller */
      return;

   fnFlushKeys();          // First, flush out key buffer.

   do
   {
      switch (fnMyGetc())
      {
	      case ENTER:
     	      if ( ErrTypeFlag == NON_FATAL )
            {
               // NON_FATAL type errors return to caller on ENTER keystroke.
	            fnRestoreScreen();
		         return;
	         }
	         break;

	      case F3:
	         fnFinished();     /* For either NON_FATAL or FATAL type    */
	         break;            /* errors we exit to DOS on F3 keystroke */
      }
   } while (TRUE);  /* Break from this loop only on correct keystroke. */
}

/* void fnDrawInfoText(LPTEXTLINE, char*, COLORGROUP*)
 *
 * DrawInfoText will paint the given info text to the display. Information
 * screens do not appear in popup's
 *
 * ENTRY: Pointer to text screen information to be printed. A substitution
 *        string if applicable. A pointer to a colorgroup structure.
 *
 * EXIT:  None.
 *
 */
void fnDrawInfoText(lpInfoScr,npszSubs,ScreenColors)
LPTEXTLINE  lpInfoScr;
char        **npszSubs;
COLORGROUP  *ScreenColors;
{
unsigned short           i = 0;
BYTE                        nx;                /* New X coordinate */
char     npszSBuff[TWINLENGTH+10];

   while (lpInfoScr[i].line != NULL)
   {
      if ((*(lpInfoScr[i].line) != editStart) &&
         (*(lpInfoScr[i].line) != choiceItem))
      {  /* Skip Edit Fields */
         if (*(lpInfoScr[i].line) == varline)
            fnMySprintf(lpInfoScr[i].line,npszSubs,npszSBuff,TWINLENGTH);
         else
         {
            MyLstrcpyn(npszSBuff,lpInfoScr[i].line,TWINLENGTH);
            npszSBuff[TWINLENGTH] = '\0';
         }

         if (lpInfoScr[i].x == -1)
            nx = (BYTE)((TWINLENGTH - strlen(npszSBuff)) / 2);  /* Center */
         else
            nx = lpInfoScr[i].x;

         if (npszSBuff[0] == Titleline)      /* Finaly, if it's a title ? */
            TextOutAbs(nx, lpInfoScr[i].y,
                       npszSBuff+1,
                       strlen(npszSBuff+1),            /* Now paint text */
                       ScreenColors->TitleColor);
         else
            TextOutAbs(nx, lpInfoScr[i].y,
                       npszSBuff,
                       strlen(npszSBuff),              /* Now paint text */
                       ScreenColors->StdtextColor);
      }
      ++i;
   }
}

/* unsigned I24HardError(unsigned,unsigned)
 *
 * I24HardError() will paint the given error popup to the screen and will
 *                then allow user to retry or exit to DOS. Only error I
 *                handle is drive not ready.
 *
 * ENTRY: Drive and error.
 * EXIT:  to caller.
 */
unsigned I24HardError(iDrive, iError)
unsigned    iDrive;
unsigned    iError;
{
   BOOL  bStopLoop = FALSE;
   char  DriveStr[2];
   char  *szTmp[2] ;
   int   iRetVal;

   /* In different screens used later we have disk code sometimes %0 ,
    * other times %1. To be prepared for both .
    */

   szTmp[0] = szTmp[1] = DriveStr;

   /* Very first thing to do - save DOS extended error code in the shared
    * memory to use in InstallFile.
    * So even if our handler failed we still have correct error
    */

   giLastDOSHardError = iError;

   iDrive += 'A';
   DriveStr[0] = (char)iDrive;
   DriveStr[1] = '\0';

   if ( gbPathSearch )
      return ABORT;

   iRetVal = ABORT;

   /* Save screen content because we will display dialog  */
   SAVESCREEN(npScreenBuff);

   if ( iError == ERR_FLOPPY_NOTREADY )
   {

      /* Drive is not ready - we give user opportunity to press Esc -
         that is analogue to DOS Fail
       */

      if (!gbWaitForDiskChange)
      {

        if ( gbNotUseEsc )
          fnPaintErrorText(DiskError,szTmp,CUSTOM,EnterOpt,ExitOpt,0);
        else
          fnPaintErrorText(DiskError,szTmp,CUSTOM,EnterOpt,EscOpt,ExitOpt,0);
      
        fnFlushKeys();          // First, flush out key buffer.
        bStopLoop = FALSE;
      
        do
        {
           switch (fnMyGetc())
           {
              case ENTER:
	               iRetVal = RETRY;
                  bStopLoop = TRUE;
		            break;
      
              case ESC:
                  if ( !gbNotUseEsc )
                  {
                    iRetVal = ABORT;
                    bStopLoop = TRUE;
                  }
                  break;
                        
              case F3:
                  bStopLoop = TRUE;
	               fnFinished();     /* For either NON_FATAL or FATAL type    */
	               break;            /* errors we exit to DOS on F3 keystroke */

	        }
        } while (!bStopLoop);  /* Break from this loop only on correct keystroke. */
      
	   }
      else
        iRetVal = ABORT;

   }
   else
   {
      if ( iError == ERR_WRITE )
      {
         fnPaintErrorText(DiskWriteError,szTmp,NON_FATAL,EnterOpt,ExitOpt,0);
         iRetVal = RETRY;
      }
      else
         if ( iError > NET_ERROR )
         {
            fnPaintErrorText(NetError,szTmp,NON_FATAL,EnterOpt,ExitOpt,0);
            iRetVal = RETRY;
         }
      
   }

   /* Restore saved screen and go back     */
   RESTORESCREEN(npScreenBuff);

   return iRetVal;

}


/* void WDCtrlHangError(unsigned uError);
 *
 * WDCtrlHangError() will paint the given error popup to the screen and
 *                   return to the caller.  The user is not allowed to retry
 *                   or exit to DOS.  This is assumed to be a heinous fatal
 *                   error, after which the caller will hang the machine.
 *
 * ENTRY: WDCtrl error code.
 *
 * EXIT:  To caller.
 */
void FAR WDCtrlHangError(unsigned uWDCtrlError)
{
   if (uWDCtrlError == ERR_WDCTRL_BAD_SOFTWARE)
      fnPaintErrorText(WDCtrlBadSoftwareError, NULL, CUSTOM, RebootOpt, NULL);
   else // ASSERT: (uWDCtrlError == ERR_WDCTRL_FATAL)
      fnPaintErrorText(WDCtrlFatalError, NULL, CUSTOM, RebootOpt, NULL);

   return;
}

/* int fnChooseOption(LPTEXTLINE, char**, HELPSCREENS, char**, char*);
 *
 *
 *
 * ENTRY:
 * EXIT:
 *w
 */
int fnChooseOption(Infoscreen,szSubStrings,Helps,Choices,szEscapeOpt)
LPTEXTLINE     Infoscreen;
char           **szSubStrings;
HELPSCREENS    Helps;
char           *Choices[];
char           *szEscapeOpt;
{

#define   SCROLL_UP       6
#define   SCROLL_DOWN     7

   BYTE  yCoords[MAXCHOICES];    /* Array to hold Y cordinates for opts  */
   char          DestBuf[100];
   unsigned            i = 0;
   int                 y = 0;
   unsigned           sl = 0;    /* Number of avaliable screen locations. */
   unsigned               fc;
   unsigned               lc;
   unsigned     nRightOption;
   BYTE                   LY;    /* Last Y coord avaliable.              */
   BYTE                   hx;
   BYTE              xOptPtr;    /* X coordinate of Option pointer.      */
   LPSTR           SearchPtr;    /* Used to look through strings for opt */
   BOOL              bScrool;

   BOOL          First, Last;    /* paint help info reqs                 */
   unsigned    uHiLight;


   if ((ID.Machine == TOSHIBA_1200XE) ||
       (ID.Machine == TOSHIBA_1600) ||
       (ID.Machine == TOSHIBA_5200))
      uHiLight = DMMAPF | ISAWHITEONBLACK;
   else
      uHiLight = HILIGHT_ON;


   /* Compute Y coordinate for Option pointer position */
   while (*(Infoscreen[i].line) != choiceItem)
      ++i;
   yCoords[0] = Infoscreen[i].y; /* Y screen coordinate for first choice */
   fc = i;

   /* Now, find the X coordinate where the option pointer will be drawn */

   SearchPtr = Infoscreen[i].line;
   while ( *SearchPtr != choicePtr && *SearchPtr != '\0' )
      SearchPtr = OFFSET(AnsiNext(SearchPtr));
   if ( *SearchPtr != '\0' )   
      xOptPtr =(BYTE)((SearchPtr - Infoscreen[i].line ) + LEFTINFOMARG - 1 );
   else
      xOptPtr = LEFTINFOMARG + 1;

   fnDrawInfoText(Infoscreen,szSubStrings,&StdColors); // Paint Info Text
   
   /* Now, draw in the option strings ! */
   while ( *(Infoscreen[i].line) == choiceItem ) {
      if ( Choices[y] != NULL ) {
	 fnOptSprintf(Infoscreen[i].line,Choices[y],DestBuf,sizeof(DestBuf));
	 fnDisplayOpt(DestBuf,Infoscreen[i].x,Infoscreen[i].y);
	 yCoords[y] = Infoscreen[i].y;

	 /* If right-sided help windows will present we will need right
	    option margin to set and reset highlighting  VS              */
	 nRightOption = LEFTINFOMARG + strlen(DestBuf) - 2;
	 
	 ++y,++sl;
      }
      else {
	 fnOptSprintf(Infoscreen[i].line," ",DestBuf,sizeof(DestBuf));
	 fnDisplayOpt(DestBuf,Infoscreen[i].x,Infoscreen[i].y);
      }
      ++i;
   }
   yCoords[y] = 0;      /* Terminate list of Y option string coordinates. */
   --y;
   --sl;

   lc = i-1;
   LY = yCoords[y];     /* need last Y coord for scrolling. */

   if ( bScrool = ( Choices[sl+1] != NULL ) )
      fnDisplayOpt(szMoreUp,Infoscreen[lc].x,(BYTE)(Infoscreen[lc].y+2));

   if ( szEscapeOpt ) {
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,
			   HelpOpt,ExitOpt,szEscapeOpt,NULL);
      y = 0,sl = 0;  /* If it's a change option, start pointer at top. */
   }
   /* Otherwise, start pointer on "No Changes" option. */
   else
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,
			   HelpOpt,ExitOpt,NULL);

   /* Initialize highlight. Depends on presenting of right-sided help. */

   if ( gCurrentCSHelp == NULL ) 
     hx = (BYTE)(strlen(Modeless) + LEFTINFOMARG - 1);
   else
     hx = (BYTE)nRightOption;

   FillArc(xOptPtr,yCoords[y],hx,(BYTE)(yCoords[y]+1),' ',uHiLight);
   
   fnFlushKeys();          // First, flush out key buffer.
   do {
      /* Draw right-sided case sensitive help window */
      fnPaintCSHelpInfo(gCurrentCSHelp, sl, First, &Last, szSubStrings);

      switch (fnMyGetc()) { 
      case ENTER:
	 return(sl);
      case F3:
	 return(F3);                               /* Return F3 keypress */
      case ESC:
	 if ( szEscapeOpt )
	    return ESC_KEY;
	 break;
      case F1:
	 if ( Helps )                              /* Need Help ? */
	    fnHelp(Helps,szSubStrings);            /* Then display Help */
	 break;
      case DOWN:
	 if ( yCoords[y+1] ) {
	    FillArc(xOptPtr,yCoords[y],hx,(BYTE)(yCoords[y]+1),' ',HILIGHT_OFF);
	    ++y;
	    ++sl;
	    FillArc(xOptPtr,yCoords[y],hx,(BYTE)(yCoords[y]+1),' ',uHiLight);
	 }
	 else if ( Choices[sl+1] != NULL ) {
	    ++sl;
	    fnScroll(LEFTINFOMARG,yCoords[0],RIGHTINFMARG,LY,SCROLL_UP,
		     CAMAKE(COCYAN,COCYAN));
	    fnOptSprintf(Infoscreen[fc].line,Choices[sl],DestBuf,sizeof(DestBuf));
	    fnDisplayOpt(DestBuf,Infoscreen[lc].x,Infoscreen[lc].y);
	    FillArc(xOptPtr,yCoords[y-1],hx,(BYTE)(yCoords[y-1]+1),' ',HILIGHT_OFF);
	    FillArc(xOptPtr,yCoords[y],hx,(BYTE)(yCoords[y]+1),' ',uHiLight);
	 }
	 else if ( bScrool )
	    fnDisplayOpt(szMoreDown,Infoscreen[lc].x,(BYTE)(Infoscreen[lc].y+2));
	 break;
      case UP:
	 if ( y-1 >= 0 ) {
	    FillArc(xOptPtr,yCoords[y],hx,(BYTE)(yCoords[y]+1),' ',HILIGHT_OFF);
	    --y;
	    --sl;
	    FillArc(xOptPtr,yCoords[y],hx,(BYTE)(yCoords[y]+1),' ',uHiLight);
	 }
	 else if ( sl > 0 ) {
	    --sl;
	    fnScroll(LEFTINFOMARG,yCoords[0],RIGHTINFMARG,LY,SCROLL_DOWN,
		     CAMAKE(COCYAN,COCYAN));
	    fnOptSprintf(Infoscreen[fc].line,Choices[sl],DestBuf,sizeof(DestBuf));
	    fnDisplayOpt(DestBuf,Infoscreen[fc].x,Infoscreen[fc].y);
	    FillArc(xOptPtr,yCoords[y+1],hx,(BYTE)(yCoords[y+1]+1),' ',HILIGHT_OFF);
	    FillArc(xOptPtr,yCoords[y],hx,(BYTE)(yCoords[y]+1),' ',uHiLight);
	 }
	 else if ( bScrool )
	    fnDisplayOpt(szMoreUp,Infoscreen[lc].x,(BYTE)(Infoscreen[lc].y+2));
	 break;
      }
   } while (TRUE); /* break loop via return from func on ENTER or ESC; */
}

/* void fnDisplayOpt(char* String, BYTE x, BYTE y);
 *
 * Function is used to paint choices in a modeless list box.
 *
 * ENTRY: String: String to be printed.
 *        x     : X screen coordinate for printing string.
 *        y     : Y screen coordinate for printing string.
 *
 * EXIT: None
 *
 */
void fnDisplayOpt(String, x, y)
char   *String;
BYTE         x;
BYTE         y;
{

   TextOutAbs(LEFTINFOMARG , y, Modeless,
	      strlen(Modeless),               // Paint modeless window line.
	      OPTIONTEXTCOLOR);
   TextOutAbs(x, y, String,
	      strlen(String),                 // Paint Description Strings.
	      OPTIONTEXTCOLOR);
}

/* void fnOptSprintf(LPSTR SrcBuf, char *SubStr, char *DestBuf, int iDestSize);
 *
 * Function is used to prepare a 'raw' text line containing format chars
 * into a printable choice string.
 *
 * ENTRY: SrcBuf : Source string 'raw' string containing formatting chars.
 *        SubStr : Characters to be placeed into the formatted buffer.
 *        DestBuf: Buffer in which the formatted string will be returned.
 *
 * EXIT: None
 *
 */
void fnOptSprintf(SrcBuf, SubStr, DestBuf,iDestSize)
LPSTR SrcBuf;
unsigned char *SubStr;
unsigned char *DestBuf;
int      iDestSize;
{
   int  charcnt = 0;
   int  iMaxToCopy = iDestSize - 1;
   int  iRightLen = 0;

   SrcBuf = AnsiNext(SrcBuf);          /* skip past the tilde '~' in the string */
   while ( *SrcBuf != NULLCHAR )
   {
      if ( *SrcBuf != choicePtr )
      {
	      if (IsDBCSLeadByte(*SrcBuf) )
         {    // If it's a double byte, copy both !
	         *DestBuf++ = *SrcBuf++;
	         *DestBuf = *SrcBuf;
            charcnt++;
         }
	      else
	         *DestBuf = *SrcBuf;
	      SrcBuf = AnsiNext(SrcBuf);
	      DestBuf = OFFSET(AnsiNext(DestBuf));
	      charcnt++;
      }
      else
      {
        iRightLen = MIN((int)strlen(SubStr),iMaxToCopy - charcnt);
     	  strncpy(DestBuf,SubStr,iRightLen);
        *(DestBuf+iRightLen) = NULLCHAR;
        charcnt+=iRightLen;
	     SrcBuf = AnsiNext(SrcBuf);
        if ( charcnt >= iMaxToCopy )
        {
           *(DestBuf+iDestSize-1) = NULLCHAR;
           break;
        }

        if ( *SrcBuf == '³' )
        {
           DestBuf += strlen(DestBuf);

	        for (;charcnt < RIGHTINFMARG-LEFTINFOMARG; ++charcnt)
           {
	           *DestBuf = ' ';
	           DestBuf = OFFSET(AnsiNext(DestBuf));
	        }
	        *DestBuf = '³';
	        *(DestBuf+1) = '\0';
	     }
	     else 
	        lstrcpy(DestBuf+strlen(SubStr) , SrcBuf);    /* Copy the rest of source string */
   	  break;
      }
   }
}

/* void fnDisplayStatus(char *szPreamble, char *szFile);
 *
 * fnDisplayStatus  is called with a char* to the name of the file that was
 *                  just copied. This function displays that file name. The
 *                  function also displays the given pre-amble to the status
 *                  line.
 *
 * ENTRY: szPreamble - char pointer to the status pre-amble.
 *
 *        szFile -     char pointer to a status message, normaly a file name.
 *
 * EXIT:  None
 */
void fnDisplayStatus(szPreamble,szFile)
char   *szPreamble;
char   *szFile;
{

   CLRSTDSTATUS(STDFOOTERCOLOR); // clear the status line before the text out

   TextOutAbs(STATUSX+2,STATUSY,szPreamble,strlen(szPreamble),
	     (STDFOOTERTEXTCOLOR));

   if ( !IsDBCSLeadByte(*szFile) && szFile[1] == ':' )  /* Don't display virtual disk number */
      szFile += 2;

   TextOutAbs((BYTE)(STATUSX+2 + strlen(szPreamble)),STATUSY,
	     szFile,strlen(szFile),(STDFOOTERTEXTCOLOR));
}

/* void fnHelp(HELPSCREENS HelpScreens, char **szSubs);
 *
 * ENTRY:
 * EXIT:
 *
 *
 */
void fnHelp(HelpScreens,szSubs)
HELPSCREENS     HelpScreens;
char            **szSubs;
{
   BOOL          LastScr = FALSE;
   BOOL          FirstScr = TRUE;
   unsigned      Screen = 0;

   fnSaveScreen();                    /* Save what's underneath ! */
   CLEARALL(HLPWINDOWCOLOR);          /* Prepare screen for help display */

   TextOutAbs(1,1,HelpBanner,strlen(HelpBanner),HLPBANNERCOLOR);
   TextOutAbs(0,2,Parsley,strlen(Parsley),HLPPARSLEYCOLOR);

   AssertF( HelpScreens[Screen][0].line != NULL );
   fnPaintHelpInfo(HelpScreens,Screen,FirstScr,&LastScr,szSubs);

   fnFlushKeys();

   while ( HelpScreens[Screen][0].line != NULL ) {
      switch (fnMyGetc()) {                        // Process Keyboard input.
      case ENTER:
	 if ( !LastScr ) {
	    CLEARSCREEN(HLPWINDOWCOLOR);
	    ++Screen, FirstScr = FALSE;
	    fnPaintHelpInfo(HelpScreens,Screen,FirstScr,&LastScr,szSubs);
	 }
	 break;
      case   ESC:
	 fnRestoreScreen();
	 return;
      case    BS:
	 if ( !FirstScr ) {
	    CLEARSCREEN(HLPWINDOWCOLOR);
	    --Screen, LastScr = FALSE;            
	    FirstScr = ( Screen == 0 ) ? TRUE : FALSE;
	    fnPaintHelpInfo(HelpScreens,Screen,FirstScr,&LastScr,szSubs);
	 }
	 break;
      }
   }
}

/* void fnPaintHelpInfo(HELPSCREENS,unsigned,BOOL,BOOL*,char**);
 *
 *
 * ENTRY:
 * EXIT:
 *
 *
 */
void fnPaintHelpInfo(HlpScreens,ScrIndex,First,Last,szSubs)
HELPSCREENS      HlpScreens;
unsigned         ScrIndex;
BOOL             First;
BOOL             *Last;
char             **szSubs;
{
   char          FooterOptsBuff[80];   /* Buffer to build footer line in */
   
   CLRALLFOOTER(HLPFOOTERCOLOR);
   fnDrawInfoText(HlpScreens[ScrIndex],szSubs,&HelpColors);
   FooterOptsBuff[0] = '\0';
   if ( HlpScreens[ScrIndex+1][0].line != NULL ) { /* Build Footer Line */
      strcat(FooterOptsBuff,EnterHelpOpt);
      strcat(FooterOptsBuff,"  ");
   }
   else
      *Last = TRUE;
   if ( !First ) {
      strcat(FooterOptsBuff,PrevHelpOpt);
      strcat(FooterOptsBuff,"  ");
   }
   strcat(FooterOptsBuff,HelpEscOpt);
   fnDrawStandardFooter(HLPFOOTERTEXTCOLOR,FooterOptsBuff,NULL);
}


/* void fnPaintCSHelpInfo(HELPSCREENS,unsigned,BOOL,BOOL*,char**);
 * Draws case-sensitive help window usually right sided 
 * Also draws window frame.
 *
 * ENTRY:
 * EXIT:
 *
 *
 */
void fnPaintCSHelpInfo(HlpScreens,ScrIndex,First,Last,szSubs)
HELPSCREENS      HlpScreens;
unsigned         ScrIndex;
BOOL             First;
BOOL             *Last;
char             **szSubs;
{
   int              i;

   if (! HlpScreens )
      return;

   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,HelpOpt,ExitOpt,NULL);
  
   TextOutAbs(LEFTCSHELPMARG-4,CSHELPTOP,
	      ErrWindowTop,strlen(ErrWindowTop) ,HLPTEXTCOLOR); /* win top */

   for(i=0; i < CSHELPLINES; i++) 
      TextOutAbs((BYTE)(LEFTCSHELPMARG-4), (BYTE)(CSHELPTOP+i+1),
		 ErrWindowMiddle,strlen(ErrWindowMiddle),
		 HLPTEXTCOLOR);
   
   TextOutAbs(LEFTCSHELPMARG-4 , 
	      CSHELPTOP+CSHELPLINES+1,ErrWindowBottom,
	      strlen(ErrWindowBottom), HLPTEXTCOLOR);

   fnDrawInfoText(HlpScreens[ScrIndex],szSubs,&HelpColors);
}

/*
 *
 * fnSaveScreen  & fnRestoreScreen
 * -------------------------------
 *
 * Saves current video screen in allocated far heap memory.
 * Create a new entry in special screen stack
 *
 * ENTRY : none
 *
 * EXIT  : none
 *
 */

PRIVATE LPSTR rlpScreens[10];
PRIVATE int iSavedIndex = 0;

void fnSaveScreen(void)
{
  int  iSize = 25*80*2;
  LPSTR lpNew = NULL;
  
  lpNew = FALLOC(iSize);
   
  rlpScreens[iSavedIndex++] = lpNew;

  if ( lpNew )
     SaveArc(0,0,80,25,lpNew);

}


void fnRestoreScreen(void)
{
  LPSTR lpOld ;

  lpOld = rlpScreens[--iSavedIndex];
  rlpScreens[iSavedIndex] = NULL;
  
  if ( lpOld )
  {
     RestoreArc(0,0,80,25,lpOld);
     FFREE(lpOld);
  }

}
