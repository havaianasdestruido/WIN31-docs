/*
 *      File:   realize.c
 *
 *              Font enumeration module.
 *
 *              rev:
 *
 *              11-30-86  msd  cleanup/fix checkString() and Translate()
 *              11-16-86  msd  integrated fontSummary structure into RealizObject
 *              11-09-86  msd  cleanup, document and add lots of debug stuff
 *              11-07-86  msd  compile for Wrning level 2
 *
 * $Revision:   1.5  $
 *
 *     $Date:   08 Dec 1989 14:09:14  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/realize.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/realize.c_v  $
 * 
 *    Rev 1.5   08 Dec 1989 14:09:14   steved
 * 
 * 	Added RASTER_FONTTYPE to callback function in the font enumeration
 * 	routine.  We will probably want to use device vector to indicate
 * 	scalable fonts in Aristotle.
 * 
 *    Rev 1.4   06 Nov 1989 17:08:14   steved
 * 
 * 	Removed references to hMd.  This was causing a protected mode page
 * 	fault.
 * 
 *    Rev 1.3   01 Nov 1989 16:11:26   steved
 * 
 * 	Added debug messages.
 * 
 *    Rev 1.2   05 Sep 1989 15:03:00   robinm
 * 
 * 	Added Debugging statements
 * 
 *    Rev 1.1   07 Aug 1989 14:32:54   robinm
 * 
 * 	Added PCL_ routines to lock/unlock data segments
 * 
 *    Rev 1.0   18 Feb 1989 18:23:02   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */


#include "generic.h"
#include "resource.h"
#define FONTMAN_ENABLE
#include "fontman.h"
#include "fonts.h"

/*	lockfont utility
 */
#include "lockfont.c"

/*	Local debug structure.
 */
#ifdef DEBUG
	#undef  LOCAL_DEBUG
	#undef  DBGdumprealize
#endif

#ifdef LOCAL_DEBUG
	/*	Debug switches:	entry - message on entry to primary procs
	 *					err   - message when an unexpected err occurs
	 *					proc  - detailed messages specific to the proc
	 */
	#define DBGtrace(msg)             DBMSG(msg)
	#define DBGentry(msg)             DBMSG(msg)
	#define DBGerr(msg)               DBMSG(msg)
	#define DBGrealizeobject(msg)     DBMSG(msg)
	#define DBGfontselect(msg)        DBMSG(msg)
	#define DBGinfotostruct(msg)      DBMSG(msg)
	#define DBGextractfont(msg)       DBMSG(msg)
	#define DBGenumfonts(msg)         DBMSG(msg)
#else				    
	#define DBGtrace(msg)             /*null*/
	#define DBGentry(msg)             /*null*/
	#define DBGerr(msg)               /*null*/
	#define DBGrealizeobject(msg)     /*null*/
	#define DBGfontselect(msg)        /*null*/
	#define DBGinfotostruct(msg)      /*null*/
	#define DBGextractfont(msg)       /*null*/
	#define DBGenumfonts(msg)         /*null*/
#endif


/*	Macro
 */				   
#define tmPitchTOlfPitch(pitch) \
	((pitch) ? (BYTE)VARIABLE_PITCH : (BYTE)FIXED_PITCH)


/***************************************************************************\
 *							Forward Procedures
\***************************************************************************/

short FAR PASCAL RealizeObject(LPDEVICE,short,LPLOGFONT,LPFONTINFO,LPTEXTXFORM);
int   FAR PASCAL EnumDFonts(LPDEVICE,LPSTR,FARPROC,long);

static void InfoToStruct(LPFONTINFO, short, LPSTR);
static void ExtractFontInfo(LPFONTINFO, LPFONTSUMMARY);


/***************************************************************************\
 *							Exported Procedures
\***************************************************************************/


/****************************************************************************\
 *
 *  name:			PCL_RealizeObject
 *
 *	description:	RealizeObject entry point to lock/unlock the data seg.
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

short FAR PASCAL
PCL_RealizeObject(LPDEVICE lpDevice, short Style, LPLOGFONT lpInObj,
		  LPFONTINFO lpOutObj, LPTEXTXFORM lpTextXForm) {

    short rc;

    LockSegment(-1);

    rc = RealizeObject(lpDevice, Style, lpInObj, lpOutObj, lpTextXForm);

    UnlockSegment(-1);

    return rc;
}

/****************************************************************************\
 *
 *  name:			RealizeObject
 *
 *	description:	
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

short far PASCAL RealizeObject(lpDevice, Style, lpInObj, lpOutObj,
		lpTextXForm)
	LPDEVICE lpDevice;
	short Style;
	LPLOGFONT lpInObj;
	LPFONTINFO lpOutObj;
	LPTEXTXFORM lpTextXForm;
	{
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY lpSummary;	     
	HANDLE hResInfo;
	LPSTR fontNameTable, dfFaceName;
	unsigned long bestvalue, value;
	short tmp, tmp2, ind, bestind, len;

	DBGrealizeobject(("ENTER RealizeObject(realize.c)\n"));

	DBGentry(("RealizeObject(%lp,0x%x,%lp,%lp,%lp) epType = %4xh\n",
		lpDevice, Style, lpInObj, lpOutObj, lpTextXForm, lpDevice->epType));

	/*	We've been asked to delete the font, take no action but
	 *	return success.
	 */
	if (Style == -OBJ_FONT)
		{
		DBGrealizeobject(("RealizeObject(): Style(%d) == -OBJ_FONT(%d)\n",
			Style, OBJ_FONT));
		DBGrealizeobject(("EXIT  RealizeObject()\n"));
		return (1);
		}

	/*	Cannot realize anything but fonts.
	 */
	if (Style != OBJ_FONT)
		{
		DBGrealizeobject(("RealizeObject(): Style(%d) != OBJ_FONT(%d)\n",
			Style, OBJ_FONT));
		DBGrealizeobject(("EXIT  RealizeObject()\n"));
		return dmRealizeObject(lpDevice->epType ? (LPDEVICE) &
			lpDevice->epBmpHdr : lpDevice, Style, (LPSTR)lpInObj,
			(LPSTR)lpOutObj, (LPSTR)lpTextXForm);
		}

	/*	Sanity check: epType should be non-zero.
	 */
	if (!lpDevice->epType)
		{
		DBGerr(("RealizeObject(): !lpDevice->epType\n"));
		DBGrealizeobject(("EXIT  RealizeObject()\n"));
		return (0);
		}

	/*	Cannot realize OEM character sets (vector fonts).
	 */
	if (lpInObj->lfCharSet == OEM_CHARSET || lpDevice->epType == (short)DEV_LAND)
	 	{
#ifdef LOCAL_DEBUG
		if (lpInObj->lfCharSet == OEM_CHARSET )
			DBGtrace(("RealizeObject(): OEM_CHARSET returning 0\n"));
		if (lpDevice->epType == (short)DEV_LAND)
			DBGtrace(("RealizeObject(): DEV_LAND returning 0\n"));
#endif
		DBGrealizeobject(("EXIT  RealizeObject()\n"));
		return (0);
		}

	/*	If the fontSummary structure is not there, cannot continue.
	 */
	if (!(lpFontSummary = lockFontSummary(lpDevice)))
		{
		DBGerr(("RealizeObject(): could *not* lock fontSummary\n"));
		DBGrealizeobject(("EXIT  RealizeObject()\n"));
		return (0);
		}

	lpSummary = &lpFontSummary->f[0];
	len = lpFontSummary->len;
	fontNameTable = (LPSTR) &lpFontSummary->f[len];
	bestvalue = 0xFFFFFFFFL;

	DBGrealizeobject(("RealizeObject(): Searching for font, len=%d\n", len));

	/*	Traverse the list of fonts and locate the font with the
	 *	lowest penalty value.
	 */
	for (ind = 0; ind < len; ++ind, ++lpSummary)
		{
		value = 0L;

		/*	character set
		 */
		if (lpInObj->lfCharSet != lpSummary->dfCharSet)
			{
			value += 1 << CHARSET_WEIGHT;
			DBGfontselect(("   %d: charset %d to %d\n",
				(1 << CHARSET_WEIGHT), lpInObj->lfCharSet,
				lpSummary->dfCharSet));
			}

		/*	facename
		 */
 		dfFaceName = (LPSTR) &fontNameTable[lpSummary->indName];
		DBGfontselect(("FONTSELECT: comparing '%ls' to '%ls' ind = %d\n",
			(LPSTR)lpInObj->lfFaceName, dfFaceName, ind));
      if ((lstrlen((LPSTR)lpInObj->lfFaceName) > 0) &&
         (lstrlen((LPSTR)dfFaceName) > 0))
         {
         /* We got valid face names, penalize if they do not match.
          */
		if (lstrcmp((LPSTR)lpInObj->lfFaceName, dfFaceName))
			if (lstrcmp((LPSTR)lpInObj->lfFaceName, "Courier") ||
			    lstrcmp(dfFaceName, "Courier 10 Pitch"))
		        	{
				value += 1 << FACENAME_WEIGHT;
				DBGfontselect(("   %d: facename\n", (1 << FACENAME_WEIGHT)));
		        	}
         }
      else
         {			
         /* Penalize if we got zero string lengths, but do not penalize
          * if we are looking at a Courier font and the caller has
          * requested a fixed pitch font (this ensures that the stock
          * object will end up being Courier).
          */
         if (!lstrlen((LPSTR)dfFaceName) ||
            !(lpInObj->lfPitchAndFamily & 0x01) ||
            lstrcmp((LPSTR)"Courier 10 Pitch", dfFaceName))
            {
   			value += 1 << FACENAME_WEIGHT;
	   		DBGfontselect(("   %d: NULL facename\n", (1 << FACENAME_WEIGHT)));
            }
         }


		/*	pitch
		 *
		 *	no penalty if lfPitch or dfPitch == dontcare
		 */

		if ((tmp = (lpInObj->lfPitchAndFamily & 0x03)) &&
			(tmp2 = tmPitchTOlfPitch(lpSummary->dfPitchAndFamily & 0x03)) &&
			!(tmp & tmp2))
			{
			value += 1 << PITCH_WEIGHT;
			DBGfontselect(("   %d: pitch %d to %d\n",
				(1 << PITCH_WEIGHT), (unsigned)tmp,
				(unsigned)tmPitchTOlfPitch(lpSummary->dfPitchAndFamily & 0x0F)));
			}

		/*	family
		 *
		 *	no penalty if lfFamily or dfFamily == dontcare
		 */
		if ((tmp = (lpInObj->lfPitchAndFamily & 0xF0)) &&
			(tmp2 = (lpSummary->dfPitchAndFamily & 0xF0)) &&
			(tmp != tmp2))
			{
			value += 1 << FAMILY_WEIGHT;
			DBGfontselect(("   %d: family %d to %d\n",
				(1 << FAMILY_WEIGHT), (unsigned)tmp,
				(unsigned)(lpSummary->dfPitchAndFamily & 0xF0)));
			}

		/*	height
       *
       * If zero height requested, default to 12 points (this guarantees
       * that we will select a 12 point font for the stock object).
		 */
      if (!(tmp = lpInObj->lfHeight))
         {
         tmp = -50;
         }

		if (tmp < 0)
			{
			/*	The height we are asking for is negative, which means
			 *	ignore internal leading.
			 */
			tmp = -tmp + lpSummary->dfInternalLeading;
			}

		/*	Capture the difference in height.
		 */
		tmp -= lpSummary->dfPixHeight;

		if (tmp > 0)
			{
			/*	The height we are asking for is greater than the
			 *	height we have = small penalty.
			 */
			value += tmp << HEIGHT_WEIGHT;
			DBGfontselect(("   %d: taller height %d to %d\n",
				(tmp << HEIGHT_WEIGHT), (tmp + lpSummary->dfPixHeight),
				lpSummary->dfPixHeight));
			}
		else
			{
			/*	The height we are asking for is less than the height
			 *	we have = large penalty.
			 */
			value += (-tmp) << LARGE_HEIGHT_WEIGHT;
			DBGfontselect(("   %d: shorter height %d to %d\n",
				((-tmp) << LARGE_HEIGHT_WEIGHT),
				(tmp + lpSummary->dfPixHeight), lpSummary->dfPixHeight));
			}

		/*	width
		 *
		 *	no penalty if lfWidth or dfAvgWidth == dontcare
		 */
		if ((tmp = lpInObj->lfWidth) &&
			(tmp2 = lpSummary->dfAvgWidth) &&
			(tmp -= tmp2))
			{
			value += abs(tmp) << WIDTH_WEIGHT;
			DBGfontselect(("   %d: width %d to %d\n",
				(abs(tmp) << WIDTH_WEIGHT), (tmp + lpSummary->dfAvgWidth),
				lpSummary->dfAvgWidth));
			}

		/*	italic
		 */
		if (lpInObj->lfItalic != lpSummary->dfItalic)
			{
			value += 1 << ITALIC_WEIGHT;
			DBGfontselect(("   %d: italic %d to %d\n",
				(1 << ITALIC_WEIGHT), lpInObj->lfItalic,
				lpSummary->dfItalic));
			}

		/*	weight
		 *
		 *	no penalty if lfWeight or dfWeight == dontcare
		 */
		if ((tmp = lpInObj->lfWeight) &&
			(tmp2 = lpSummary->dfWeight) &&
			(tmp -= tmp2))
			{
			value += abs(tmp) >> WEIGHT_WEIGHT;
			DBGfontselect(("   %d: weight %d to %d\n",
				(abs(tmp) >> WEIGHT_WEIGHT), (tmp + lpSummary->dfWeight),
				lpSummary->dfWeight));
			}

		DBGfontselect(("   value=%ld, bestvalue=%ld, bestind=%d\n",
			(unsigned long)value, (unsigned long)bestvalue, bestind));

		if (value < bestvalue)
			{
			bestvalue = value;
			bestind = ind;
			}
		}
	lpSummary = &lpFontSummary->f[bestind];

	DBGfontselect(("RealizeObject(): font found at ind=%d, bestvalue=%ld\n",
		bestind, (unsigned long)bestvalue));

	/*	Debug stuff...
	 */
	#ifdef LOCAL_DEBUG
	DBMSG(("\n"));
	DBMSG(("RealizeObject(): Font asked for:\n"));
	dfFaceName = (LPSTR) lpInObj->lfFaceName;
	DBMSG(("%ls %lp\n", dfFaceName, lpInObj));
	DBMSG(("   lfPitchAndFamily = %d\n", lpInObj->lfPitchAndFamily));
	DBMSG(("   lfHeight = %d\n", lpInObj->lfHeight));
	DBMSG(("   lfWidth = %d\n", lpInObj->lfWidth));
	DBMSG(("   lfWeight = %d\n", lpInObj->lfWeight));
	DBMSG(("   lfItalic = %d\n", lpInObj->lfItalic));
	DBMSG(("RealizeObject(): Font Selected:\n"));
	#endif

	/*	Get face name of selected font.
	 */
	dfFaceName = (LPSTR) &fontNameTable[lpSummary->indName];

	/*	If lpOutObj == 0 then the caller only wants the size of
	 *	the struct.
	 */
	ind = sizeof(PRDFONTINFO) + lstrlen(dfFaceName) + 1;
	if (!lpOutObj)
		{
		DBGrealizeobject(("RealizeObject(): !lpOutObj return size %d\n", ind));
		goto exit;
		}

	/*	Init caller's struct.
	 */
	lmemset((LPSTR)lpOutObj, 0, ind);

	/*	Get basic data from fontSummary.
	 */
	ExtractFontInfo(lpOutObj, lpSummary);
	((LPPRDFONTINFO)lpOutObj)->indFontSummary = bestind;

	/*	Load face name.
	 */
	lpOutObj->dfFace = sizeof(PRDFONTINFO);
	lstrcpy((LPSTR)lpOutObj + lpOutObj->dfFace, dfFaceName);

	/*	Chooose symbol translation table.
	 */
	((LPPRDFONTINFO)lpOutObj)->symbolSet = lpSummary->symbolSet;

	/*	Copy to textXform struct.
	 */
	InfoToStruct(lpOutObj, HP_TEXTXFORM, (LPSTR)lpTextXForm);

	/*	Adjust textXform data.
	 */
#ifdef SYM_BOLD
	if ((lpInObj->lfWeight >= FW_BOLD) && (lpOutObj->dfWeight < FW_BOLD))
		{
		/*	Simulated bold (always simulate FW_BOLD regardless of
		 *	how much bolding was requested).
		 */
		lpTextXForm->ftWeight = FW_BOLD;

		/*	Calculate overstrike amount based on point size.
		 */
		lpTextXForm->ftOverhang = 1 + (lpOutObj->dfPixHeight -
			lpOutObj->dfInternalLeading) / TENPT_PIXHEIGHT;

		DBGrealizeobject(("RealizeObject(): simulated bold lfWeight=%d, ftOverhang=%d\n",
			lpInObj->lfWeight, lpTextXForm->ftOverhang));
		}
#endif

	lpTextXForm->ftUnderline = lpInObj->lfUnderline;

	if ((lpTextXForm->ftStrikeOut = lpInObj->lfStrikeOut) &&
		(lpDevice->epCaps & HPJET))
		{
		/*	We detected strikeout on the normal laserjet, which does
		 *	not support the rule/pattern stuff, so we have to let GDI
		 *	simulate the strikeout, which means we'll have to print
		 *	all bands on the page (like vector fonts, the strikeout will
		 *	come across as bitmaps).  The flag epGDItext is set in the
		 *	GDI stub (stubs.c) procedure Pixel().
		 */
		lpTextXForm->ftAccelerator |= TC_SO_ABLE;
		}

exit:
	unlockFontSummary(lpDevice);
	DBGrealizeobject(("EXIT  RealizeObject(), return %d\n", ind));
	return (ind);
	}


/****************************************************************************\
 *
 *  name:			PCL_EnumDFonts
 *
 *	description:	RealizeObject entry point to lock/unlock the data seg.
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

int FAR PASCAL
PCL_EnumDFonts(lpDevice, lpFaceName, lpCallbackFunc, lpClientData)
LPDEVICE lpDevice;
LPSTR lpFaceName;
FARPROC lpCallbackFunc;
long lpClientData;
{
    int rc;

    LockSegment(-1);

    rc = EnumDFonts(lpDevice, lpFaceName, lpCallbackFunc, lpClientData);

    UnlockSegment(-1);

    return rc;
}


/****************************************************************************\
 *
 *  name:			EnumDFonts
 *
 *	description:	
 *
 *	EnumDFonts
 *
 *	Enumerate the lst of fonts available to the application.  This proc
 *	keys itself on the value of lpFaceName:
 *
 *		1. if lpFaceName == NULL, then EnumDFonts lists the available
 *		   family names (Courier, Tms Rmn, Helv) and calls the callback
 *		   procedure with each family name.
 *
 *		2. if lpFacename == font family name, then EnumDFonts lists the
 *		   available faces within the family (Tms Rmn 10pt, Tms Rmn 12pt)
 *		   and calls the callback procedure with each font's logical and
 *		   textmetric information.
 *
 *	The application is expected to enumerate fonts in the following manner:
 *
 *		A. EnumDFonts is called with lpFaceName == NULL and a pointer to
 *		   callback function #1.  EnumDFonts calls callback function #1
 *		   with each font family name.
 *
 *		B. Callback function #1 calls EnumDFonts with lpFaceName == font
 *		   family name and a pointer to callback function #2.  EnumDFonts
 *		   calls callback function #2 with each fonts' logical and
 *		   textmetric information.
 *
 *		C. Callback function #2 stashes the font information into a data
 *		   structure the application uses during execution.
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

far PASCAL EnumDFonts(lpDevice, lpFaceName, lpCallbackFunc, lpClientData)
	LPDEVICE lpDevice;
	LPSTR lpFaceName;
	FARPROC lpCallbackFunc;
	long lpClientData;
	{
	LPFONTSUMMARYHDR lpFontSummary;
	LPFONTSUMMARY lpSummary;
	TEXTMETRIC TextMetric;
	FONTINFO fontInfo;
	LOGFONT LogFont;
	LPSTR fontNameTable, lpRefName;
	short status, ind, len, namelen, indPrevName = -1;

	DBGtrace(("EnumDFonts(%lp,%lp,%lp,%lp) epType = %4xh\n",
		lpDevice, lpFaceName, lpCallbackFunc, lpClientData, lpDevice->epType));

	/*	Cannot enumerate for anything but a LaserJet DC.
	 */
	if (!lpDevice->epType)
		{
		DBGerr(("EnumDFonts(): !lpDevice->epType\n"));
		return (1);
		}

	/*	If the fontSummary structure is not there, cannot continue.
	 */
	if (!(lpFontSummary = lockFontSummary(lpDevice)))
		{
		DBGerr(("EnumDFonts(): could *not* lock fontSummary\n"));
		return (1);
		}

	if (lpDevice->epType == (short)DEV_LAND)
		return(1);

	/*	If a face name was passed in, get its length (used to indicate
	 *	that facename exists).
	 */
	if (lpFaceName && *lpFaceName)
		{
		DBGenumfonts(("EnumDFonts(): FaceName=%ls\n", lpFaceName));
		namelen = lstrlen (lpFaceName);
		}
	else
		namelen = 0;

	lpSummary = &lpFontSummary->f[0];
	len = lpFontSummary->len;
	fontNameTable = (LPSTR) &lpFontSummary->f[len];

	for (status = 1, ind = 0; ind < len; ind++, lpSummary++)
		{
 		lpRefName = (LPSTR) &fontNameTable[lpSummary->indName];

		/* a facename was specified
		 */
		if ((namelen && !lstrcmp(lpFaceName,lpRefName)) ||

			/* no face name specified
			 */
			(!namelen && (lpSummary->indName != indPrevName)))
			{
			indPrevName = lpSummary->indName;
			lmemset((LPSTR)&fontInfo, 0, sizeof(FONTINFO));
			ExtractFontInfo((LPFONTINFO)&fontInfo, lpSummary);
			InfoToStruct((LPFONTINFO)&fontInfo, HP_LOGFONT, (LPSTR) &LogFont);
			InfoToStruct((LPFONTINFO)&fontInfo, HP_TEXTMETRIC, (LPSTR) &TextMetric);
			lstrncpy(LogFont.lfFaceName, lpRefName,
				sizeof(LogFont.lfFaceName)-1);

			#ifdef LOCAL_DEBUG
			if (!namelen) {
				short dbg;
				DBGenumfonts(("EnumDFonts(): no face specified, returning family "));
				for (dbg=0; (LogFont.lfFaceName[dbg] != '\0'); ++dbg) {
					DBGenumfonts(("%c", LogFont.lfFaceName[dbg])); }
				DBGenumfonts(("\n"));
				}
			else {
				short dbg;
				DBGenumfonts(("EnumDFonts(): face requested=%ls\n", lpFaceName));
				DBGenumfonts(("              returning font within face "));
				for (dbg=0; (LogFont.lfFaceName[dbg] != '\0'); ++dbg) {
					DBGenumfonts(("%c", LogFont.lfFaceName[dbg])); }
				DBGenumfonts(("\n"));
				}
			#endif

			DBGenumfonts(("EnumDFonts(): Calling callback function...\n"));
			if ((status = (*lpCallbackFunc)((LPSTR) & LogFont,
					(LPSTR) & TextMetric, DEVICE_FONTTYPE | RASTER_FONTTYPE,
					lpClientData)) == 0)
				{
				DBGenumfonts(("EnumDFonts(): Callback function returned 0, breaking FOR\n"));
				break;
				}
			DBGenumfonts(("EnumDFonts(): Callback function returned %d\n", status));
			}
		}

	#ifdef LOCAL_DEBUG
	if (indPrevName == -1) {
		DBGenumfonts(("EnumDFonts(): Could *not* find facename, return %d\n",
			status));
		}
	#endif

	unlockFontSummary(lpDevice);

	DBGenumfonts(("...end of EnumDFonts, return %d\n", status));
	return status;
	}


/***************************************************************************/
/**************************   Local Procedures   ***************************/


static void InfoToStruct(lpFont, style, info)
	LPFONTINFO lpFont;
	short style;
	LPSTR info;
	{
	DBGinfotostruct(("InfoToStruct(%lp,%d,%lp)\n", lpFont, style, info));

	switch (style)
		{
		case HP_LOGFONT:
			((LPLOGFONT)info)->lfHeight = lpFont->dfPixHeight;
			((LPLOGFONT)info)->lfWidth = lpFont->dfAvgWidth;
			((LPLOGFONT)info)->lfEscapement = 0;
			((LPLOGFONT)info)->lfOrientation = 0;
			((LPLOGFONT)info)->lfUnderline = lpFont->dfUnderline;
			((LPLOGFONT)info)->lfStrikeOut = lpFont->dfStrikeOut;
			((LPLOGFONT)info)->lfCharSet = lpFont->dfCharSet;
			((LPLOGFONT)info)->lfOutPrecision = OUT_CHARACTER_PRECIS;
			((LPLOGFONT)info)->lfClipPrecision = CLIP_CHARACTER_PRECIS;
			((LPLOGFONT)info)->lfQuality = DEFAULT_QUALITY;
			((LPLOGFONT)info)->lfPitchAndFamily =
				(lpFont->dfPitchAndFamily & 0xF0) +
				tmPitchTOlfPitch(lpFont->dfPitchAndFamily & 0x0F);
			((LPLOGFONT)info)->lfItalic = lpFont->dfItalic;
			((LPLOGFONT)info)->lfWeight = lpFont->dfWeight;
			break;
		case HP_TEXTXFORM:
			((LPTEXTXFORM)info)->ftHeight = lpFont->dfPixHeight;
			((LPTEXTXFORM)info)->ftWidth = lpFont->dfAvgWidth;
			((LPTEXTXFORM)info)->ftEscapement = 0;
			((LPTEXTXFORM)info)->ftOrientation = 0;
			((LPTEXTXFORM)info)->ftWeight = lpFont->dfWeight;
			((LPTEXTXFORM)info)->ftItalic = lpFont->dfItalic;
			((LPTEXTXFORM)info)->ftOutPrecision = OUT_CHARACTER_PRECIS;
			((LPTEXTXFORM)info)->ftClipPrecision = CLIP_CHARACTER_PRECIS;
			((LPTEXTXFORM)info)->ftAccelerator = TC_OP_CHARACTER;
			((LPTEXTXFORM)info)->ftOverhang = OVERHANG;
			break;
		case HP_TEXTMETRIC:
			((LPTEXTMETRIC)info)->tmHeight = lpFont->dfPixHeight;
			((LPTEXTMETRIC)info)->tmAscent = lpFont->dfAscent;
			((LPTEXTMETRIC)info)->tmDescent = lpFont->dfPixHeight -
				lpFont->dfAscent;
			((LPTEXTMETRIC)info)->tmInternalLeading =
				lpFont->dfInternalLeading;
			((LPTEXTMETRIC)info)->tmExternalLeading =
				lpFont->dfExternalLeading;
			((LPTEXTMETRIC)info)->tmAveCharWidth = lpFont->dfAvgWidth;
			((LPTEXTMETRIC)info)->tmMaxCharWidth = lpFont->dfMaxWidth;
			((LPTEXTMETRIC)info)->tmItalic = lpFont->dfItalic;
			((LPTEXTMETRIC)info)->tmWeight = lpFont->dfWeight;
			((LPTEXTMETRIC)info)->tmUnderlined = lpFont->dfUnderline;
			((LPTEXTMETRIC)info)->tmStruckOut = lpFont->dfStrikeOut;
			((LPTEXTMETRIC)info)->tmFirstChar = lpFont->dfFirstChar;
			((LPTEXTMETRIC)info)->tmLastChar = lpFont->dfLastChar;
			((LPTEXTMETRIC)info)->tmDefaultChar = lpFont->dfDefaultChar +
				lpFont->dfFirstChar;
			((LPTEXTMETRIC)info)->tmBreakChar = lpFont->dfBreakChar +
				lpFont->dfFirstChar;
			((LPTEXTMETRIC)info)->tmPitchAndFamily = lpFont->dfPitchAndFamily;
			((LPTEXTMETRIC)info)->tmCharSet = lpFont->dfCharSet;
			((LPTEXTMETRIC)info)->tmOverhang = OVERHANG;
			((LPTEXTMETRIC)info)->tmDigitizedAspectX = VDPI;
			((LPTEXTMETRIC)info)->tmDigitizedAspectY = HDPI;
		}
	}


/*	ExtractFontInfo
 *
 *	Copy the metric information stored in the font summary structure
 *	into a FONTINFO structure.
 */
static void ExtractFontInfo(lpFont, lpSummary)
	LPFONTINFO lpFont;
	LPFONTSUMMARY lpSummary;
	{
	DBGextractfont(("ExtractFontInfo(%lp,%lp)\n", lpFont, lpSummary));

	lpFont->dfType				= lpSummary->dfType;
	lpFont->dfPoints			= lpSummary->dfPoints;
	lpFont->dfVertRes			= lpSummary->dfVertRes;
	lpFont->dfHorizRes			= lpSummary->dfHorizRes;
	lpFont->dfAscent			= lpSummary->dfAscent;
	lpFont->dfInternalLeading	= lpSummary->dfInternalLeading;
	lpFont->dfExternalLeading	= lpSummary->dfExternalLeading;
	lpFont->dfItalic			= lpSummary->dfItalic;
	lpFont->dfUnderline			= lpSummary->dfUnderline;
	lpFont->dfStrikeOut			= lpSummary->dfStrikeOut;
	lpFont->dfWeight			= lpSummary->dfWeight;
	lpFont->dfCharSet			= lpSummary->dfCharSet;
	lpFont->dfPixWidth			= lpSummary->dfPixWidth;
	lpFont->dfPixHeight			= lpSummary->dfPixHeight;
	lpFont->dfPitchAndFamily	= lpSummary->dfPitchAndFamily;
	lpFont->dfAvgWidth			= lpSummary->dfAvgWidth;
	lpFont->dfMaxWidth			= lpSummary->dfMaxWidth;
	lpFont->dfFirstChar			= lpSummary->dfFirstChar;
	lpFont->dfLastChar			= lpSummary->dfLastChar;
	lpFont->dfDefaultChar		= lpSummary->dfDefaultChar;
	lpFont->dfBreakChar			= lpSummary->dfBreakChar;
	}


