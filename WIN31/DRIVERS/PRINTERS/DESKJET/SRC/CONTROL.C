/*
 *      File:   control.c
 *
 * $Revision:   1.13  $
 *
 *     $Date:   12 Jan 1990 13:04:56  $
 *
 *   $Author:   robinm  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/control.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/control.c_v  $
 * 
 *    Rev 1.13   12 Jan 1990 13:04:56   robinm
 * 
 * 	Altered Replaced DEFTRAY LOWTRAY MANFEED AUTOFEED with new papersource
 * 	flags DMBIN_FIRST - DMBIN_LAST
 * 
 *    Rev 1.12   07 Nov 1989 10:08:32   steved
 * 
 * 	Changed all occurences of lpDevice->ephMd to hLibInst
 * 
 *    Rev 1.11   01 Nov 1989 16:12:12   steved
 * 
 * 	Added debug messages.
 * 
 *    Rev 1.10   28 Sep 1989 11:04:58   steved
 * 
 * 	Cleaned up debug messages.
 * 
 *    Rev 1.9   13 Sep 1989 16:25:22   robinm
 * 
 * 	Undefined BYTESIZE so that we wont have compiler warning
 * 
 *    Rev 1.8   05 Sep 1989 16:30:26   robinm
 * 
 * 	Changed call to new version of MakeAppName30
 * 
 *    Rev 1.7   05 Sep 1989 15:06:06   robinm
 * 
 * 	Changed structure member orient to dm.dmOrientation
 * 	Changed structure member tray to dm.dmDefaultSource
 * 
 * 
 *    Rev 1.6   31 Aug 1989 13:53:50   robinm
 * 
 * 	Added paperbin control. Updated GETSETPAPERBINS. Added GETTECHNOLORY.
 * 	MOVED PCL_Control to escquery.c
 * 
 *    Rev 1.5   11 Aug 1989 17:31:36   steved
 * 
 * 	Added PCL_ routines to lock/unlock data segment.
 * 
 *    Rev 1.4   07 Aug 1989 14:52:00   robinm
 * 
 * 	Removed QUERYESCSUPPORT from Control proc and put it into
 * 	escquery.c file
 * 
 *    Rev 1.3   01 Aug 1989 16:25:54   robinm
 * 
 * 	Changed PaperFormat fileds to match new structure
 * 
 *    Rev 1.2   29 Jul 1989 12:13:26   robinm
 * 
 * 	Changed call to MakeEnvironment to match new MakeEnvironment
 * 
 *    Rev 1.1   06 Jul 1989 16:49:30   robinm
 * Renamed DEVMODE structure to DJDEVMODE
 * 
 * 
 *    Rev 1.0   18 Feb 1989 17:50:06   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

/*
 *	;*************************************************************************
 *	;                                                                         
 *	;   Copyright (C) 1983,1984 by Microsoft Inc.                             
 *	;                                                                         
 *	;***********************************************************************
 */

/***************************************************************************\
 *							Include  Files
\***************************************************************************/

#undef LASERJET			/* used to remove LaserJet spcific code */
#include "generic.h"
#include "resource.h"
#include "strings.h"
#undef BYTESIZE
#include "spool.h"
#define FONTMAN_UTILS
#include "fontman.h"
#ifdef LASERJET
#define SEG_PHYSICAL
#include "memoman.h"
#endif
#include "environ.h"
#include "utils.h"
#include "extescs.h"

/***************************************************************************\
 *							Utilities
\***************************************************************************/

#include "appname.c"
#include "message.c"
#include "lockfont.c"
#ifdef LASERJET
#include "makefsnm.c"
#include "loadfile.c"
#endif


/***************************************************************************\
 *							Debugging Definintions
\***************************************************************************/

#ifdef DEBUG
	#undef  LOCAL_DEBUG
#endif

#ifdef LOCAL_DEBUG
	#define DBGcontrol_ii(msg)    DBMSG(msg)
	#define DBGtrace(msg)         DBMSG(msg)
	#define DBGErr(msg)           DBMSG(msg)
	#define DBGMem(msg)           DBMSG(msg)
	#define DBGBandInfo(msg)      DBMSG(msg)
#else
	#define DBGcontrol_ii(msg)    /* null */
	#define DBGtrace(msg)         /* null */  
	#define DBGErr(msg)           /* null */  
	#define DBGMem(msg)           /* null */
	#define DBGBandInfo(msg)      /* null */
#endif
/***************************************************************************\
 *							Additional Constants
\***************************************************************************/

/*	Constants used by ChangeEnvironment()  */

#define CHG_ORIENT   1
#define CHG_PAPERBIN 2

/*  Set this bit to change current rather than default paper bin  */

#define GSPB_CURRENT 0x8000
#define GSPB_DEFAULT 0x0000

#define LOCAL static

/***************************************************************************\
 *
 *	Stuff for "okToReset"
 *
 *	This is probably TEMPORARY -- we'll either find we don't need
 *	okToReset() or we'll make it part of devmode.
 *
\***************************************************************************/

#include "lclstr.h"							/* Needed for MakeAppName30 */
static BOOL okToReset(LPDEVICE);
#define RESET_UNDEFINED 0
#define RESET_ENABLED   1
#define RESET_DISABLED  2
short gResetVal = RESET_UNDEFINED;

/***************************************************************************\
 *							Structure Definitions
\***************************************************************************/

#ifdef LASERJET
/*	For DRAWPATTERNRECT
 */
typedef struct {
	POINT prPosition;
	POINT prSize;
	WORD  prStyle;
	WORD  prPattern;
	} DRAWPATRECT;
typedef DRAWPATRECT FAR * LPDRAWPATRECT;
#endif

/*	For SETALLJUSTVALUES
 */
typedef struct {
	short nCharExtra;
	WORD nCharCount;
	short nBreakExtra;
	WORD nBreakCount;
	} ALLJUSTREC;
typedef ALLJUSTREC FAR * LPALLJUSTREC;


/*	BinInfo data structures for GETSETPAPERBINS.
 */
typedef struct {
	short binNum;
	short numOfBins;
	short reserve1;
	short reserve2;
	short reserve3;
	short reserve4;
	} BININFO;
typedef BININFO FAR * LPBININFO;

#define MAXBINS ((DMBIN_LAST - DMBIN_FIRST) + 2)
#define BINSTRLEN 24

typedef struct {
	short binList[1];
	char paperNames[BINSTRLEN];
	} BINLIST;
typedef BINLIST FAR * LPBINLIST;


typedef struct {
	short startpos;
	short endpos;
	} SCANARRAY;
typedef SCANARRAY FAR * LPSCANARRAY;


/***************************************************************************\
 *							Global Variables
\***************************************************************************/

extern HANDLE hLibInst; 	/* driver's instance handle */

/***************************************************************************\
 *							Forward Procedures
\***************************************************************************/

static void CalcBreaks (LPJUSTBREAKREC, short, WORD);
void PASCAL far AbortJob (LPDEVICE);
LOCAL BOOL SpoolerON (LPDEVICE);
static long ScanSofts(LPDEVICE);
static void InitStartDoc(LPDEVICE);
static BOOL LoadPFMStruct(LPDEVICE, LPFONTINFO, LPSTR, WORD);
short far PASCAL dump(LPDEVICE);
short far PASCAL ch_line_out(LPDEVICE, short, char);
static void initpage(LPDEVICE);
static short setjust(LPDEVICE, LPSTR);
static void epsscan(LPSTR, short, LPSCANARRAY);
static void ChangeEnvironment(LPDEVICE, WORD, short);
static BOOL EnumPaperBins(LPDEVICE, LPBINLIST, LPBININFO, short far *, short);

/***************************************************************************\
 *							Debugging Code
\***************************************************************************/

#ifdef DEBUG
static void debugEsc(LPSTR, short);
#define DBGepmode(mode) dump_epmode(mode)
static void dump_epmode(short);
static void dump_epmode(mode)
	short mode;
	{
	if (mode & DRAFTFLAG)
		{ DBGtrace((" DRAFTFLAG")); }
	if (mode & BREAKFLAG)
		{ DBGtrace((" BREAKFLAG")); }
	if (mode & GRXFLAG)
		{ DBGtrace((" GRXFLAG")); }
	if (mode & LOWRES)
		{ DBGtrace((" LOWRES")); }
	if (mode & TEXTFLAG)
		{ DBGtrace((" TEXTFLAG")); }
	if (mode & INFO)
		{ DBGtrace((" INFO")); }
	if (mode & ANYGRX)
		{ DBGtrace((" ANYGRX")); }
	}
#else
#define DBGepmode(mode) /*null*/
#endif
/***************************************************************************\
 *									Code
\***************************************************************************/

/****************************************************************************\
 *
 *  name:			Control
 *
 *	description:	Windows Escape() function.
 *
 *	return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

int far PASCAL Control_II(lpDevice, function, lpInData, lpOutData)
	LPDEVICE lpDevice;
	short function;
	LPSTR lpInData;
	LPPOINT lpOutData;
	{
	unsigned i;
	register char far *p;
	short n, maxband;
#ifdef LASERJET
	ESCtype escstr;							      
#endif	

  	DBGcontrol_ii(("ENTER Control_II(control.c)\n"));      

	switch (function)
		{
		case NEXTBAND:
			DBGtrace(("   NEXTBAND\n"));
			if (lpDevice->epDoc != TRUE)
				{
				DBGErr(("lpDevice->epDoc != TRUE, goto SpoolFail\n"));
				goto SpoolFail;
				}
				
			maxband = lpDevice->epPF.MaxBand >> lpDevice->epScaleFac;
			n = lpDevice->epNband++;

			DBGtrace(("   epNband = %d, epMode = %d",
				lpDevice->epNband, lpDevice->epMode));
			DBGepmode(lpDevice->epMode);
			DBGtrace(("\n"));


				switch (n)
				{       
				case 0:     
					if ((lpDevice->epDoc =	
							StartSpoolPage(lpDevice->epJob)) != TRUE)
						{
						DBGErr(("Failed to StartSpoolPage(), goto SpoolFail\n"));
						goto SpoolFail;
						}

					initpage(lpDevice);

					/*	set first band to whole page
					 */
					SetRect((LPRECT)lpOutData, 0, 0, lpDevice->epPF.xImage,lpDevice->epPF.yImage);
	
setnoscale:
					((LPPOINT)lpInData)->xcoord = ((LPPOINT)lpInData)->ycoord
						= 0;
					/* send out initialization sequences */
					myWriteSpool(lpDevice); 
					
					break;

				case 1:
					/* Reset spool buffer pointer */
					lpDevice->epPtr = 0;
					
					if ((lpDevice->epMode & DRAFTFLAG) ||
						(	!(lpDevice->epMode & ANYGRX) &&
							!lpDevice->epGDItext)	)
						{
						/*	don't band further if in draftmode or if no
						 *	graphics on the page
						 */
						n = maxband + 1;
						goto setnoscale;
						}
					/* set desired printer resolution */
					if (!(lpDevice->epScaleFac))
						myWrite(lpDevice, (LPSTR) HP_SET_300RES);
					else
						if (lpDevice->epScaleFac==1)
							myWrite(lpDevice, (LPSTR) HP_SET_150RES);
						else
							myWrite(lpDevice, (LPSTR) HP_SET_75RES);
					p = (LPSTR)lpDevice->epBmp;
					/*clear the bitmap*/
					for (i = 0; i < (unsigned )lpDevice->epBmpHdr.bmWidthPlanes; i++)
						*p++ = (char)0xFF;

					xmoveto(lpDevice, 0);
					ymoveto(lpDevice, 0);

					/* fall through
					 */

				default:

					/*calculate coordinates for next band*/
					if (lpDevice->epType == (short) DEV_LAND)
						{
						lpDevice->epXOffset = (n - 1) * 
							(lpDevice->epPF.BandWidth << lpDevice->epScaleFac);
						SetRect((LPRECT)lpOutData, lpDevice->epXOffset,
							0, (lpDevice->epXOffset +
							(lpDevice->epPF.BandWidth << lpDevice->epScaleFac)),
							lpDevice->epPF.yImage);
						}							     
					else								   
						{
						lpDevice->epYOffset = (n - 1) * 
								(lpDevice->epPF.BandHeight << lpDevice->epScaleFac);
						SetRect((LPRECT)lpOutData, 0,
							lpDevice->epYOffset, lpDevice->epPF.xImage,
							(lpDevice->epYOffset +
							(lpDevice->epPF.BandHeight << lpDevice->epScaleFac)));
						}
					if (lpDevice->epMode & GRXFLAG)
						/*if graphics in it, then send current band to the spooler*/
						{
						if (lpDevice->epType == (short)DEV_LAND)
							{
							/*start raster graphics*/
							myWrite(lpDevice, (LPSTR)LAND_START_GRX);
							}
						else
							{
							if (!lpDevice->graphics)
								{
								myWrite(lpDevice, (LPSTR)PORT_START_GRX);
								lpDevice->graphics = 1;
								}
							}					 
														
						dump(lpDevice); /* send the band*/
						/*clear the bitmap*/
						p = (LPSTR)lpDevice->epBmp;
						for (i = 0; i < (unsigned)lpDevice->epBmpHdr.bmWidthPlanes; i++)
							*p++ = (char)0xFF;
						lpDevice->epMode &= ~(GRXFLAG); 
						}							
					else {
						DBGtrace(("   Skip Band: (No Graphics)\n"));
						/*no graphics in this band so skip it*/
  						if (lpDevice->epMode & TEXTFLAG)
							{					    
							myWrite(lpDevice, (LPSTR)HP_END_GRX);
							lpDevice->graphics = 0;				       
							/* send out any text that lies within the current band */
							
							if (!ch_line_out(lpDevice, lpDevice->epYOffset, FALSE))
								lpDevice->epMode &= ~TEXTFLAG;
						
							}   
					}

 				((LPPOINT)lpInData)->xcoord = ((LPPOINT)lpInData)->ycoord
					= lpDevice->epScaleFac;   


				}


			if (n == maxband + 1)
				{
				/* Clear out any text still in the queue */
				ch_line_out(lpDevice, lpDevice->epPF.yImage, FALSE);
				myWriteSpool(lpDevice);
				
				/*no next band*/
				lpDevice->epNband = 0;
				lpDevice->epPtr = 0;			
				/* Turn off graphics if still ON */
				if (lpDevice->graphics)
					{
					myWrite(lpDevice, (LPSTR)HP_END_GRX);
					lpDevice->graphics = 0;
					}
				/* reset to default font*/
				myWrite(lpDevice, FONT_DEFAULT);
				myWrite(lpDevice, HP_FF);
				myWriteSpool(lpDevice);

				if (lpDevice->epDoc == TRUE)
					lpDevice->epDoc = EndSpoolPage(lpDevice->epJob);
				/*send empty rect to indicate last band*/
				SetRectEmpty((LPRECT)lpOutData);
				((LPPOINT)lpInData)->xcoord = ((LPPOINT)lpInData)->ycoord = 0;
				}

			if (lpDevice->epDoc != TRUE)
SpoolFail:							  
				{
				SetRectEmpty((LPRECT)lpOutData);

				DBGErr(("SpoolFail:  calling AbortJob()\n"));
				AbortJob(lpDevice);
				}

			/* fall through and return the status
			 */
			DBGtrace(("   Band Rect is left=%d,top=%d,right=%d,bottom=%d\n",
						(*(LPRECT)lpOutData).left,(*(LPRECT)lpOutData).top,
						(*(LPRECT)lpOutData).right,(*(LPRECT)lpOutData).bottom));
		  	DBGcontrol_ii(("EXIT  Control_II(), return %d\n", lpDevice->epDoc));      
			return lpDevice->epDoc;
		case NEWFRAME:
			DBGtrace(("   NEW FRAME\n"));
#ifdef LASERJET
			lpDevice->epFreeMem = lpDevice->epAvailMem-ScanSofts(lpDevice);
#endif
			lpDevice->text_baseline = 0;
		  	DBGcontrol_ii(("EXIT  Control_II(), return %d\n", lpDevice->epDoc));      
			return lpDevice->epDoc;
		case GETSCALINGFACTOR:
  			DBGtrace(("   GETSCALINGFACTOR,returns %d\n",lpDevice->epScaleFac));
  			((LPPOINT)lpOutData)->xcoord = ((LPPOINT)lpOutData)->ycoord =
					lpDevice->epScaleFac;   

			break;
		case DRAFTMODE:
			DBGtrace(("   DRAFTMODE\n"));
			lpDevice->epMode |= *(short far *)lpInData ? DRAFTFLAG : 0;
			break;
		case STARTDOC:
			DBGtrace(("   STARTDOC: %ls\n", (LPSTR)lpInData));

			if (lpDevice->epDoc != 0)
				{
				/*	There is another job spooling!  Return an "out of space"
				 *	err to indicate that the job cannot be processed.
				 */
				DBGErr(("...aborting job because another job spooling!\n"));
			  	DBGcontrol_ii(("EXIT  Control_II(), return SP_OUTOFDISK\n"));      
				return SP_OUTOFDISK;
				}

			InitStartDoc(lpDevice);
#ifdef LASERJET
			lpDevice->epFreeMem = lpDevice->epAvailMem - ScanSofts(lpDevice);
			lpDevice->epPageCount = 0;

			/*check that minimum memory is available*/
			DBGMem(("   free mem is %ld\n",lpDevice->epFreeMem));
			if (lpDevice->epFreeMem < MINMEM)
				{
				ErrorMsg(lpDevice, MAX_PERM_DL);
			  	DBGcontrol_ii(("EXIT  Control_II(), return FALSE, not enough memory\n"));      
				return FALSE;
				}	
#endif
			if ((lpDevice->epJob = OpenJob((LPSTR)lpDevice->epPort,
					lpInData, lpDevice->ephDC)) > 0)
				{
				lpDevice->epDoc = TRUE;
				}
			#ifdef DEBUG
			else
				{
				DBGErr(("...failed to OpenJob()\n"));
				}
			#endif

		  	DBGcontrol_ii(("EXIT  Control_II(), return epJob %d\n", lpDevice->epJob));      
			return (lpDevice->epJob);

		case ENDDOC:
			DBGtrace(("   ENDDOC\n"));
#ifdef LASERJET
			/*	If printing duplex and we output an uneven number
			 *	of pages, then send down an extra page eject.
			 */		    
			if ((lpDevice->epCaps & PRINTDUPLEX) && (lpDevice->epDuplex) &&
				(lpDevice->epPageCount % 2) && (lpDevice->epDoc == TRUE) &&
				(lpDevice->epDoc = StartSpoolPage(lpDevice->epJob)))
				{
				DBGErr(("UNEVEN NUMBER OF PAGES -- SENDING DOWN PAGE EJECT\n"));
				myWrite(lpDevice, (LPSTR)lpDevice->epPF.select,
					lstrlen((LPSTR)lpDevice->epPF.select));
				++lpDevice->epPageCount;
				myWriteSpool(lpDevice);
				lpDevice->epDoc = EndSpoolPage(lpDevice->epJob);
				}
#endif
			if (okToReset(lpDevice) && (lpDevice->epDoc == TRUE) &&
				(lpDevice->epDoc = StartSpoolPage(lpDevice->epJob)))
				{
				myWrite(lpDevice, RESET);
				myWriteSpool(lpDevice);
				lpDevice->epDoc = EndSpoolPage(lpDevice->epJob);
				}

			if (lpDevice->epDoc == TRUE)
				CloseJob(lpDevice->epJob);
			lpDevice->epDoc = 0;
		  	DBGcontrol_ii(("EXIT  Control_II(), return TRUE\n"));      
			return TRUE;
		case GETPHYSPAGESIZE:
			DBGtrace(("   GETPHYSPAGESIZE\n"));
			lpOutData->xcoord = lpDevice->epPF.xPhys;
			lpOutData->ycoord = lpDevice->epPF.yPhys;
			break;
		case GETPRINTINGOFFSET:		      
			DBGtrace(("   GETPRINTINGOFFSET\n"));
			lpOutData->xcoord = lpDevice->epPF.xPrintingOffset;
			lpOutData->ycoord = lpDevice->epPF.yPrintingOffset;
			break;
		case SETABORTPROC:
			DBGtrace(("   SETABORTPROC\n"));
			lpDevice->ephDC = *(HANDLE far *)lpInData;
			break;
		case ABORTDOC:
			DBGtrace(("   ABORTDOC\n"));
			AbortJob(lpDevice);
			break;
#ifdef LASERJET
		case SETCOPYCOUNT:
			DBGtrace(("   SETCOPYCOUNT\n"));
			if (lpInData!=NULL)
			myWrite(lpDevice, (LPSTR)&escstr, 				
				MakeEscape((lpESC)&escstr,HP_COPIES, *lpInData));
			lpDevice->epCopies = *lpInData;
			*((LPSTR)lpOutData) = *lpInData;
			break;
#endif
		case BANDINFO:
			DBGtrace(("   BANDINFO\n"));
			if (lpInData!=NULL) {
				if ((lpDevice->epNband-1)==0) {
					if (*((BOOL far *)lpInData)++) { 
						/*	set flag to indicate graphics on page
						 */
						lpDevice->epMode |= ANYGRX;
						DBGBandInfo(("graphics on page\n"));
					}
				}
				if (*((BOOL far *)lpInData)++) {
					DBGBandInfo(("text on page\n"));
				}
				lpDevice->epGrxRect = *((RECT far *)lpInData);
				DBGBandInfo(("BandInfo Rect is left=%d,top=%d,right=%d,bottom=%d\n",
						lpDevice->epGrxRect.left,lpDevice->epGrxRect.top,
						lpDevice->epGrxRect.right,lpDevice->epGrxRect.bottom));
				}

			if ((lpDevice->epNband-1)==0) {
				*((BOOL far *)lpOutData)++=FALSE; /*no graphics on first band*/
				*((BOOL far *)lpOutData)=TRUE; /*text on first band*/
			}
			else {
				*((BOOL far *)lpOutData)++=TRUE; /*graphics on all other bands*/
				if (lpDevice->epGDItext || lpDevice->epOpaqText) 
					*((BOOL far *)lpOutData)=TRUE; /*text 'cause vector fonts used */
				else
					*((BOOL far *)lpOutData)=FALSE;	 /*no text*/
			  }  								     
			break;

	    case DEVICEDATA:
			DBGtrace(("   DEVICEDATA\n"));
			if (lpInData!=NULL) {
				short bytenum;
				bytenum = *((short far *)lpInData)++;
				myWrite(lpDevice,(LPSTR)lpInData,(short)bytenum);
				bytenum=(short)myWriteSpool(lpDevice);
				if (bytenum>0)
					{
				  	DBGcontrol_ii(("EXIT  Control_II(), return bytenum %d\n", bytenum));      
		    		return(bytenum);
					}
				else
				{
			  	DBGcontrol_ii(("EXIT  Control_II(), return (!NULL) -1\n"));      
		    	return(-1);
				}
			}
		  	DBGcontrol_ii(("EXIT  Control_II(), return (NULL) -1\n"));      
	    	return(-1);
	    	break;

		case SETALLJUSTVALUES:
			{
			DBGtrace(("   SETALLJUSTVALUES\n"));
			
			if(!setjust(lpDevice, lpInData))
				{
			  	DBGcontrol_ii(("EXIT  Control_II(), return -1\n"));      
				return(FALSE);
				}
			break;
			}
#ifdef LASERJET
		case DRAWPATTERNRECT:
			{
			LPDRAWPATRECT lpPatRect = (LPDRAWPATRECT)lpInData;
			WORD pattern, style;

			DBGtrace(("   DRAWPATTERNRECT\n"));

			if (lpDevice->epCaps & HPJET)
				return FALSE;		/* Printer cannot do rules */

			if (lpDevice->epNband != TEXTBAND)
				return TRUE;		/* Do not draw rules on non-text bands */

			/*	Range-check the pattern based upon kind of rule.
			 */
			switch (style = lpPatRect->prStyle)
				{
				case 0:
					pattern = 0;
					break;
				case 2:
					if ((pattern = lpPatRect->prPattern) < 1)
						pattern = 1;
					if (pattern > 100)
						pattern = 100;
					break;
				case 3:
					if ((pattern = lpPatRect->prPattern) < 1)
						pattern = 1;
					if (pattern > 6)
						pattern = 6;
					break;
				default:
					pattern = 0;
					style = 0;
					break;
				}

			/*	Move to output position.
			 */
			xmoveto(lpDevice, lpPatRect->prPosition.xcoord);
			ymoveto(lpDevice, lpPatRect->prPosition.ycoord);

			/*	Set size of rule.
			 */
			myWrite(lpDevice, (LPSTR)&escstr, 				
				MakeEscape((lpESC)&escstr,DOT_HRPS,lpPatRect->prSize.xcoord));
			myWrite(lpDevice, (LPSTR)&escstr, 				
				MakeEscape((lpESC)&escstr,DOT_VRPS,lpPatRect->prSize.ycoord));

			/*	Set the pattern if applicable.
			 */
			if (pattern)
				{
				myWrite(lpDevice, (LPSTR)&escstr, 				
					MakeEscape((lpESC)&escstr,PAT_ID,pattern));
				}

			/*	Output pattern/rule.
			 */
			myWrite(lpDevice, (LPSTR)&escstr, 				
				MakeEscape((lpESC)&escstr,PAT_PRINT,style));
			}
			break;

		case ENABLEDUPLEX:
			DBGtrace(("   ENABLEDUPLEX\n"));

			if (lpInData && (lpDevice->epCaps & PRINTDUPLEX))
				{
				if (*(short far *)lpInData)
					lpDevice->epDuplex = 1;		/* Print duplex */
				else
					lpDevice->epDuplex = 0;		/* Print simplex */
				}
			break;
		case GETEXTENDEDTEXTMETRICS:
			DBGtrace(("   GETEXTENDEDTEXTMETRICS\n"));
			i = FNTLD_EXTMETRICS;
			goto loadPFM;
		case GETPAIRKERNTABLE:
			DBGtrace(("   GETPAIRKERNTABLE\n"));
			i = FNTLD_PAIRKERN;
			goto loadPFM;
		case GETTRACKKERNTABLE:
			DBGtrace(("   GETTRACKKERNTABLE\n"));
			i = FNTLD_TRACKKERN;
loadPFM:		 
			{

			LPFONTINFO lpFont = ((LPEXTTEXTDATA)lpInData)->lpFont;
				
			return (LoadPFMStruct(lpDevice, lpFont, (LPSTR)lpOutData, i));

			}
		case GETSETPRINTORIENT:
			{
			/*	For this escape, 1 = PORTRAIT, 2 = LANDSCAPE.
			 */
			short oldOrient;

			DBGtrace(("   GETSETPRINTORIENT\n"));

			if (lpDevice->epType == (short)DEV_LAND)
				oldOrient = 2;
			else if (lpDevice->epType == (short)DEV_PORT)
				oldOrient = 1;
			else
				oldOrient = -1;

			if ((oldOrient > 0) && lpInData)
				{
				short orient = lpDevice->epType;

				if (*(short far *)lpInData == 2)
					orient = (short)DEV_LAND;
				else if (*(short far *)lpInData == 1)
					orient = (short)DEV_PORT;
				else
					oldOrient = -1;

				if (orient != lpDevice->epType)
					{
					ChangeEnvironment(lpDevice, CHG_ORIENT,
						(orient == (short)DEV_LAND) ? LANDSCAPE : PORTRAIT);
					}
				}

			return (oldOrient);
			}

#endif /* LASERJET*/

		case GETSETPAPERBINS:
            DBGtrace(("GETSETPAPERBINS\n"));

            if (lpInData)
                {
                BININFO binInfo;
                LPBININFO lpBinInfo;
                short binNum = (~GSPB_CURRENT) & *((short far *)lpInData);
                short fDefault = !(GSPB_CURRENT & *((short far *)lpInData));
                short xbin[MAXBINS];

                if (lpOutData)
                    lpBinInfo = (LPBININFO)lpOutData;
                else
                    lpBinInfo = &binInfo;

                if (EnumPaperBins(lpDevice,0L,lpBinInfo,xbin,MAXBINS) &&
                    (binNum >= 0) && (binNum < lpBinInfo->numOfBins))
                    {
                    if (fDefault && xbin[binNum] != lpDevice->epTray)
                        /* set the default environment */
                        ChangeEnvironment(lpDevice,CHG_PAPERBIN,xbin[binNum]);
                    else
                        /* set the bin for the current job */
                        lpDevice->epTray = xbin[binNum];
                    }
                else
						{
					  	DBGcontrol_ii(("EXIT  Control_II(), return FALSE, bin not in range\n"));      
                    return FALSE;
						}
                }
            else if (lpOutData)
					{
				  	DBGcontrol_ii(("EXIT  Control_II(), return EnumPaperBins\n"));      
                return(EnumPaperBins(
			lpDevice,0L,(LPBININFO)lpOutData,0L,MAXBINS));
					}
            else
					{
				  	DBGcontrol_ii(("EXIT  Control_II(), return FALSE, !lpOutData\n"));      
                return FALSE;
					}
            break;

		case ENUMPAPERBINS:
			DBGtrace(("   ENUMPAPERBINS\n"));

			if (lpInData && lpOutData)
				{
				short maxBins = *((short far *)lpInData);

				if (maxBins > 0)
					{
				  	DBGcontrol_ii(("EXIT  Control_II(), return EnumPaperBins\n"));      
					return(EnumPaperBins(lpDevice,(LPBINLIST)lpOutData,0L,0L,maxBins));
					}
				else
					{
				  	DBGcontrol_ii(("EXIT  Control_II(), return FALSE, maxBins < 0\n"));      
					return FALSE;
					}
				}
			else
				{
			  	DBGcontrol_ii(("EXIT  Control_II(), return FALSE, !(lpInData && lpOutData)\n"));      
				return FALSE;
				}
			break;

        case GETTECHNOLOGY:

#ifdef NODEF /* Uneccesary code for DeskJet */
            if (lpDevice->epOptions & OPTIONS_DPTEKCARD)
                lmemcpy((LPSTR)lpOutData, (LPSTR)"PCL\0LaserPort\0\0", 15);
            else
#endif
                lmemcpy((LPSTR)lpOutData, (LPSTR)"PCL\0\0", 5);
            break;

		default:
		  	DBGcontrol_ii(("EXIT  Control_II(), return FALSE, default case\n"));      
			return FALSE;
		}

  	DBGcontrol_ii(("EXIT  Control_II(), return TRUE, Escape successful\n"));      
	return TRUE;  /*return true if Escape is successful*/
	}


static void initpage(lpDevice)
LPDEVICE lpDevice;
{
short i;

i = 0;
i |= lpDevice->epMode & DRAFTFLAG;  /*set draftflag*/
lpDevice->epMode = i;

lpDevice->epECtl = -1;
lpDevice->current_ctl = -1;
lpDevice->epCurx = lpDevice->epCury = -1;
lpDevice->epXerr = 0;
lpDevice->epGDItext = FALSE;
lpDevice->epOpaqText = FALSE;
lpDevice->epXOffset = 0;
lpDevice->epYOffset = 0;
lpDevice->index = 0;
lpDevice->max_point_size = 0;				    
lpDevice->look_ahead = 0;
lpDevice->start_queue = 0;
if (okToReset(lpDevice))
	myWrite(lpDevice, START_RESET);

/* Clear the Text Queue */

if (lpDevice->epType == (short) DEV_PORT)
	{
	lpDevice->epHPptr = 0;
	lpDevice->epHPsize = INIT_BUF;
	if (! GlobalReAlloc(lpDevice->epHeap, (long)lpDevice->epHPsize, GMEM_MOVEABLE))
		{
		GlobalFree(lpDevice->epHeap);
		DBGtrace(("	Couldn't ReAlloc space for heap at beginning of new page.\n"));
		}
	}

lpDevice->text_baseline = 0;



#ifdef LASERJET
		
/*	Increment page count and, if the first page,
 *	send down job control commands (reset, number
 *	of copies, simplex/duplex).
 */
if (++lpDevice->epPageCount == 1)
	{

	myWrite(lpDevice, (LPSTR)&escstr, 				
		MakeEscape((lpESC)&escstr,HP_COPIES,lpDevice->epCopies));

	if (lpDevice->epCaps & PRINTDUPLEX)
		{
		myWrite(lpDevice, (LPSTR)&escstr, 				
			MakeEscape((lpESC)&escstr,HP_DUPLEX,lpDevice->epDuplex));
		}
	else
		lpDevice->epDuplex = 0;
	}

DBGtrace(("epPageCount=%d\n", lpDevice->epPageCount));


if (!lpDevice->epDuplex || (lpDevice->epPageCount % 2))
	{
	/*	initialize the page (orientation, size, offset)
	 */
#endif			


myWrite(lpDevice, (LPSTR)lpDevice->epPF.select,lstrlen((LPSTR)lpDevice->epPF.select));
/*	set the paper tray
 */
if (lpDevice->epTray == DEFTRAY)
	myWrite(lpDevice, (LPSTR)UPPER_TRAY);
else if (lpDevice->epTray == MANFEED)
	myWrite(lpDevice, (LPSTR)MAN_FEED);
#ifdef LASERJET
	else if (lpDevice->epTray == LOWTRAY)
		myWrite(lpDevice, (LPSTR)LOWER_TRAY);
	else if (lpDevice->epTray == AUTOFEED)
		myWrite(lpDevice, (LPSTR)PAPER_DECK);
	}
#endif

}


static short setjust(lpDevice, lpInData)
LPDEVICE lpDevice;
LPSTR lpInData;
{	   	
short i = TRUE;

LPEXTTEXTDATA lpExtText = (LPEXTTEXTDATA)lpInData;
LPALLJUSTREC lpAllJust = (LPALLJUSTREC)lpExtText->lpInData;
LPDRAWMODE lpDrawMode = lpExtText->lpDrawMode;
LPFONTINFO lpFont = lpExtText->lpFont;

lpDrawMode->TBreakExtra = 0;
lpDrawMode->BreakExtra = 0;
lpDrawMode->BreakErr = 1;
lpDrawMode->BreakRem = 0;
lpDrawMode->BreakCount = 0;
lpDrawMode->CharExtra = 0;

if (lpFont->dfCharSet == OEM_CHARSET)
	{
	/*	Vector font: disable ALLJUSTVALUES and
	 *	return false.
	 */
	lpDevice->epJust = fromdrawmode;
	i = FALSE;
	}

if (lpInData)
	{
	CalcBreaks (&lpDevice->epJustWB, lpAllJust->nBreakExtra,
		lpAllJust->nBreakCount);
	CalcBreaks (&lpDevice->epJustLTR, lpAllJust->nCharExtra,
		lpAllJust->nCharCount);

	if (lpDevice->epJustWB.extra || lpDevice->epJustWB.rem ||
		lpDevice->epJustLTR.extra || lpDevice->epJustLTR.rem)
		{
		if (lpDevice->epJustLTR.rem)
			lpDevice->epJust = justifyletters;
		else
			lpDevice->epJust = justifywordbreaks;
		}
	else
		/*	Zero justification == shut off ALLJUSTVALUES.
		 */
		lpDevice->epJust = fromdrawmode;
	}	
return(i);

}




/*	CalcBreaks
 */
static void CalcBreaks (lpJustBreak, BreakExtra, Count)
	LPJUSTBREAKREC lpJustBreak;
	short BreakExtra;
	WORD Count;
	{
	if (Count > 0)
		{
		/*	Fill in JustBreak values.  May be positive or negative.
		 */
		lpJustBreak->extra = BreakExtra / (short)Count;
		lpJustBreak->rem = BreakExtra % (short)Count;
		lpJustBreak->err = (short)Count / 2 + 1;
		lpJustBreak->count = Count;
		lpJustBreak->ccount = 0;

		/*	Negative justification:  invert rem so the justification algorithm
		 *	works properly.
		 */
		if (lpJustBreak->rem < 0)
			{
			--lpJustBreak->extra;
			lpJustBreak->rem += (short)Count;
			}
		}
	else
		{
		/*	Count = zero, set up justification rec so the algorithm
		 *	always returns zero adjustment.
		 */
		lpJustBreak->extra = 0;
		lpJustBreak->rem = 0;
		lpJustBreak->err = 1;
		lpJustBreak->count = 0;
		lpJustBreak->ccount = 0;
		}
	}


/*	AbortJob
 *
 *	Abort the print job -- send down an escape-E to reset the printer
 *	if its okay to do that.
 */
void far PASCAL AbortJob (lpDevice)
	LPDEVICE lpDevice;
	{
	DBGtrace(("   AbortJob()\n"));

	if (lpDevice->epJob)
		{
		DBGtrace(("   AbortJob(): epJob == TRUE\n"));

		if (SpoolerON(lpDevice))
			{
			/*	Spooler on, DeleteJob() will discard the current
			 *	page without sending any miscellaneous data to
			 *	the printer.
			 */
			DBGtrace(("   AbortJob(): DeleteJob (spooler ON)\n"));
			DeleteJob(lpDevice->epJob, 0);
			}
		else
			{
			/*	Spooler off, output a RESET and end the job normally,
			 *	this will flush the job out of the printer (the last
			 *	page will probably come out garbaged).
			 */
			if (okToReset(lpDevice) && (lpDevice->epDoc == TRUE) &&
				(lpDevice->epDoc = StartSpoolPage(lpDevice->epJob)))
				{
				DBGtrace(("   AbortJob(): StartSpoolPage, send RESET, EndSpoolPage\n"));

				myWrite(lpDevice, RESET);
				myWriteSpool(lpDevice);
				lpDevice->epDoc = EndSpoolPage(lpDevice->epJob);
				}

			DBGtrace(("   AbortJob(): CloseJob (spooler OFF)\n"));
			CloseJob(lpDevice->epJob);
			}

		lpDevice->epDoc = 0;
		lpDevice->epJob = 0;
		}
	}


/*	okToReset
 *
 *	Check to see if the user placed an entry in the win.ini file "reset=no."
 *	Return FALSE if it is there, otherwise return true -- we will not send
 *	a ctrl-E to the printer if "reset=no."
 *
 *	This is probably TEMPORARY -- we'll either find we don't need
 *	okToReset() or we'll make it part of devmode.
 */
static BOOL okToReset (lpDevice)
	LPDEVICE lpDevice;
	{
	if (gResetVal == RESET_UNDEFINED)
		{
		char appName[64];
		char resetStr[12];

		lmemset((LPSTR)appName, 0, sizeof(appName));
		lmemset((LPSTR)resetStr, 0, sizeof(resetStr));
		MakeAppName30(ModuleNameStr, (LPSTR)lpDevice->epPort, (LPSTR)appName, sizeof(appName));

		GetProfileString((LPSTR)appName, (LPSTR)"reset", (LPSTR)resetStr,
			(LPSTR)resetStr, sizeof(resetStr));

		if ((resetStr[0] == 'n') || (resetStr[0] == 'N'))
			gResetVal = RESET_DISABLED;
		else
			gResetVal = RESET_ENABLED;
		}

	return (gResetVal == RESET_ENABLED);
	}


/*	SpoolerON
 *
 *	Return TRUE if spooler=yes in the win.ini file.
 */
LOCAL BOOL SpoolerON (lpDevice)
	LPDEVICE lpDevice;
	{
	char nmWin[32];
	char nmSpl[32];
	char s[12];

	lmemset(s, 0, sizeof(s));

	if (LoadString(hLibInst, IDS_WINDOWS, nmWin, sizeof(nmWin)) &&
		LoadString(hLibInst, IDS_SPOOLER, nmSpl, sizeof(nmSpl)) &&
		GetProfileString(nmWin, nmSpl, s, s, sizeof(s)))
		{
		if ((s[0] == 'n') || (s[0] == 'N'))
			return FALSE;
		else
			return TRUE;
		}
	}

/*	ChangeEnvironment
 *
 *	An escape has been executed which changes the environment -- get the
 *	current environment and make the change, write it back, then broadcast
 *	a WM_DEVMODECHANGE message.  Responsible applications should then
 *	Disable() and then (re-) Enable() the driver to correctly effect the
 *	change.
 */
static void ChangeEnvironment(lpDevice, field, value)
	LPDEVICE lpDevice;
	WORD field;
	short value;
	{
	DJDEVMODE devmode;

	/*	Get the current environment.
	 */
	MakeEnvironment(&devmode, lpDevice->epDevice, lpDevice->epPort, NULL);

	/*	Modify the specified field.
	 */
	switch (field)
		{
		case CHG_ORIENT:
			devmode.dm.dmOrientation = value;
			break;

		case CHG_PAPERBIN:
			devmode.dm.dmDefaultSource = value;
			break;
		}

	/*	Update the environment with the change.
	 */
	SetEnvironment(lpDevice->epPort, (LPSTR)&devmode, sizeof(DJDEVMODE));

	/*	Tell the world.
	 */
	SendMessage(0xffff, WM_DEVMODECHANGE, 0, (LONG)(LPSTR)lpDevice->epDevice);
	}

/****************************************************************************\
 *
 *  EnumPaperBins
 *
 *  Count the number of paper bins that are currently in use.  If passed
 *  in lpBinInfo, then collect the number of bins and the bin number
 *  (0 through MAXBINS) of the currently selected paper bin.  If passed
 *  in xbin, then build a translation table which relates the bin number
 *  (0 through MAXBINS) to the devmode tray number (DMBIN_FIRST...).
 *  If passed in lpOut, then fill in a structure with bin numbers and
 *  corresponding paper description strings.
 *
\****************************************************************************/

LOCAL BOOL
EnumPaperBins(LPDEVICE lpDevice, LPBINLIST lpOut, LPBININFO lpBinInfo,
	      short far *lpXbin, short max) {

    int   i, tray;
    LPSTR lpPaperNames = 0L;
    short far *lpBinList = 0L;
    short cBins = 0, count = 0;

    DBGtrace(("EnumPaperBins(%lp,%lp,%lp,%lp, %d)\n",
        lpDevice, lpOut, lpBinInfo, lpXbin, max));

    if (lpOut) {
        lpBinList = lpOut->binList;
        lpPaperNames = (LPSTR)lpOut->binList + (max * 2);
    }

    if (lpBinInfo)
        lmemset((LPSTR)lpBinInfo, 0, sizeof(BININFO));

    for (count = 0, tray = DMBIN_FIRST; (tray <= DMBIN_LAST) &&
	(count < max); ++tray, ++count) {

	switch (tray)
		{
	    case DMBIN_UPPER:
			i = IDS_UPPER;
			break;

	    case DMBIN_MANUAL:
			if (!(lpDevice->epCaps & NOMAN))
			i = IDS_MANUAL;
			break;

#ifdef NODEF /* We currently don't support any of these options */

	    case DMBIN_LOWER:
			if (lpDevice->epCaps & LOTRAY);
			i = IDS_LOWER;
			break;

	    case DMBIN_ENVELOPE:
			if (lpDevice->epCaps & ANYENVFEED)
			i = IDS_ENVELOPE;
			break;

	    case DMBIN_AUTO:
			if (lpDevice->epCaps & AUTOSELECT)
			i = IDS_AUTO;
			break;
#endif
	    default:
			i = 0;
			break;
		}

	if (i) {
            /*  Bin translation table.
             */
            if (lpXbin)
		*(lpXbin++) = tray;

            /*  List of bin indices and corresponding description strings.
             */
	    if (lpOut) {

                *(lpBinList++) = cBins;
		LoadString(hLibInst, i, lpPaperNames, BINSTRLEN);
                lpPaperNames += BINSTRLEN;
	    }

	    if (lpBinInfo) {

                /*  Current tray selection.
                 */
                if (lpDevice->epTray == tray)
                    lpBinInfo->binNum = cBins;
	    }
            cBins++;
	}
    }

    if (lpBinInfo)
        lpBinInfo->numOfBins = cBins;

    return (tray > DMBIN_LAST);
}
#ifdef LASERJET
static long ScanSofts(lpDevice)
	LPDEVICE lpDevice;
	/*this is called at start of a page in order to	find how much memory is
	occupied by downloaded fonts. The routine also clears the onPage flags
	and sets epTotSoftNum in lpDevice and returns the sum of memory used by all permanents. Memory is in
	bytes. It also resets the printer if the fontsummary information has been
	newly created in order that any previous temp soft fonts are deleted*/
	{
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY	lpSummary;  /*array of all fonts*/
	short  ind,len;
	long memused=0L;

	if (!(lpFontSummary = lockFontSummary(lpDevice)))
		{
		/*if fontsummary can't be accessed then exit*/
		DBGErr(("ScanSofts: can't access fontsummary table\n"));
		}
	else {
		lpSummary=&lpFontSummary->f[0];
		len = lpFontSummary->len;

		/*traverse the list of fonts and check for any that are downloaded*/

		for (ind=0; ind < len; ++ind, ++lpSummary) {
			if ((lpSummary->memUsage != 0) && (lpSummary->indDLName==-1 ||
				lpSummary->LRUcount!=-1)) {
				DBGtrace(("ScanSofts:MEM for fontind %d is %ld\n",ind,
					lpSummary->memUsage));
				memused += lpSummary->memUsage;
				lpSummary->onPage = FALSE;
				lpDevice->epTotSoftNum++;
			}
		}
		unlockFontSummary(lpDevice);
	}
	return memused; 
	}
#endif

static void InitStartDoc(lpDevice)
	LPDEVICE lpDevice;
	{
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY	lpSummary;  /*array of all fonts*/
	short  ind,len;
	long memused=0L;

	if (!(lpFontSummary = lockFontSummary(lpDevice)))
		{
		/*if fontsummary can't be accessed then exit*/
		DBGErr(("ScanPermSofts: can't access fontsummary table\n"));
		}
	else {
		lpSummary=&lpFontSummary->f[0];
		len = lpFontSummary->len;
		/*traverse the list of fonts clear onPage flags*/
		for (ind=0; ind < len; ++ind, ++lpSummary) {
#ifdef LASERJET
			lpSummary->onPage = FALSE;
#endif			
			lpSummary->LRUcount = -1;
		}
		unlockFontSummary(lpDevice);
	}
#ifdef LASERJET
	lpDevice->epPgSoftNum=0;
#endif
	lpDevice->epFontSub=FALSE;
	}
#ifdef LASERJET

/*	LoadPFMStruct
 *
 *	Load a printer font metrics structure, like width, pair-kern, or
 *	track-kern tables.
 */
static BOOL LoadPFMStruct(lpDevice, lpFont, lpDest, kind)
	LPDEVICE lpDevice;
	LPFONTINFO lpFont;
	LPSTR lpDest;
	WORD kind;
	{
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY lpSummary;
	BOOL success = FALSE;
	short fontInd;

	DBGtrace(("LoadPFMStruct(%lp.%lp.%lp.%d)\n",
		lpDevice, lpFont, lpDest, (WORD)kind));

	if (lpFontSummary = lockFontSummary(lpDevice))
		{
		fontInd = ((LPPRDFONTINFO)lpFont)->indFontSummary;

		if ((fontInd >= 0) && (fontInd < lpFontSummary->len))
			{
			lpSummary = &lpFontSummary->f[fontInd];

			success =loadStructFromFile(lpFontSummary,lpSummary,lpDest,kind);
			}

		unlockFontSummary(lpDevice);
		}

	return (success);
	}

#endif

