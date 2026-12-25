/*
 *      File:   stubs.c
 *
 * $Revision:   1.3  $
 *
 *     $Date:   01 Nov 1989 16:11:50  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/stubs.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/stubs.c_v  $
 * 
 *    Rev 1.3   01 Nov 1989 16:11:50   steved
 * 
 * 	Added debug messages.
 * 
 *    Rev 1.2   30 Oct 1989  9:39:40   steved
 * 
 * 	Added debug info.
 * 
 *    Rev 1.1   07 Aug 1989 14:27:52   robinm
 * 
 * 	Added PCL_ entry to lock/unlock data segment
 * 
 *    Rev 1.0   18 Feb 1989 18:23:54   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

/*
 *  NOTE:  Currently in this module only the Output routine has a PCL_*
 *     entry point to lock/unlock the driver's data segment.  The
 *     other exported routines were not given these entry points
 *     because at this time they do not appear to use the data seg.
 *     If that should change (like uncommenting the debug msgs),
 *     they should then lock/unlock the data seg.
 *
 */

#include "generic.h"
#include "resource.h"
#define FONTMAN_UTILS
#include "fontman.h"
#include "strings.h"
#undef LASERJET

/*	debug
 */
#ifdef DEBUG
	#undef  LOCAL_DEBUG
	#undef  DBGdumpwidth
#endif

#ifdef LOCAL_DEBUG
	#define DBGtrace(msg)        DBMSG(msg)
	#define DBGbitblt(msg)       DBMSG(msg)
	#define DBGpixel(msg)        DBMSG(msg)
	#define DBGoutput(msg)       DBMSG(msg)
	#define DBGfake(msg)         DBMSG(msg)
#else
	#define DBGtrace(msg)        /* null */
	#define DBGbitblt(msg)       /* null */
	#define DBGpixel(msg)        /* null */
	#define DBGoutput(msg)       /* null */
	#define DBGfake(msg)         /* null */
#endif

/*	these output routines call the brute to do all the work; they
 *	1.  fake the lpDevice as a memory bitmap
 *	2.  change x, y coordinates to support banding	
 */
#define HYPOTENUSE      14
#define YMAJOR          10
#define XMAJOR          10
#define MAXSTYLEERR     HYPOTENUSE*2


static short fake(LPDEVICE far *, short far *, short far *);
ASPECT aspect = { MAXSTYLEERR, HYPOTENUSE, XMAJOR, YMAJOR };



char *faceescape = "\033(s0T";

/*	forward references
 */
int    FAR PASCAL Output(LPDEVICE,short,short,LPPOINT,long,long,long,long);
#ifdef LASERJET
static short FakeBoldOverhang(LPFONTINFO, LPTEXTXFORM);
#endif
LPSTR	FAR PASCAL lmemcpy( LPSTR, LPSTR, WORD );

/*	Ternary raster operations
 */
far PASCAL Bitblt(lpDevice, DstxOrg, DstyOrg, lpSrcDev, SrcxOrg, SrcyOrg,
		xExt, yExt, Rop, lpBrush, lpDrawmode)
	LPDEVICE lpDevice;			/* --> to destination bitmap descriptor */
	short DstxOrg;				/* Destination origin - x coordinate    */
	short DstyOrg;				/* Destination origin - y coordinate    */
	BITMAP far *lpSrcDev;		/* --> to source bitmap descriptor      */
	short SrcxOrg;				/* Source origin - x coordinate         */
	short SrcyOrg;				/* Source origin - y coordinate         */
	short xExt;					/* x extent of the BLT                  */
	short yExt;					/* x extent of the BLT                  */
	long Rop;					/* Raster operation descriptor          */
	long lpBrush;				/* --> to a physical brush (pattern)    */
	long lpDrawmode;
	{
	DBGbitblt(("ENTER BitBlt(stubs.c),xExt=%d,yExt=%d\n",xExt,yExt));
	 

	/*			only allow memory bitmap as source DC
	 *	if (lpSrcDev && lpSrcDev->bmType != DEV_MEMORY)
	 *			return 0;
	 */
	if (!fake(&lpDevice, &DstxOrg, &DstyOrg))
		{
		DBGbitblt(("EXIT  BitBlt(), return FALSE\n"));
		return FALSE;
		}

	DBGbitblt(("EXIT  BitBlt(), return dmBitblt\n"));
	return dmBitblt(lpDevice, DstxOrg, DstyOrg, lpSrcDev, SrcxOrg, SrcyOrg,
		xExt, yExt, Rop, lpBrush, lpDrawmode);
	}


far PASCAL Pixel(lpDevice, x, y, Color, lpDrawMode)
	LPDEVICE lpDevice;
	short x;
	short y;
	long Color;
	long lpDrawMode;
	{
	/*	If the application is using the BANDINFO escape and this is a
	 *	text band, then the only graphics that could be coming from
	 *	GDI would be those necessary to simulate text (i.e., vector
	 *	fonts) or a text attribute (i.e., strike-through).  If this is
	 *	the case, then we have to set a special flag (epGDItext) which
	 *	indicates to the banding code that we will have to ask the
	 *	application to send down text on the graphic bands, just so
	 *	we can band through GDI's simulations.  If the application is
	 *	not using the BANDINFO escape, then the state of this flag does
	 *	not matter because the application will be sending text and
	 *	graphics on every band.
	 */

	DBGpixel(("ENTER Pixel(stubs.c)\n"));

  	if (lpDevice->epNband == TEXTBAND)
		lpDevice->epGDItext = TRUE;     


	if (!fake(&lpDevice, &x, &y))
		{
		DBGpixel(("EXIT  Pixel(), return FALSE\n"));
		return FALSE;
		}

	/*	DBGtrace(("Setting Pixel,x=%d,y=%d\n", x, y));
	 */

	DBGpixel(("EXIT  Pixel(), return dmPixel\n"));
	return dmPixel(lpDevice, x, y, Color, lpDrawMode);
	}


/*  PCL_Output
 *
 *  Output entry point to lock/unlock the data segment.
 */

/****************************************************************************\
 *
 *  name:			PCL_Output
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

int FAR PASCAL
PCL_Output(lpDevice,style,count,lpPoints,lpPPen,lpPBrush,lpDrawMode,lpClipRect)
LPDEVICE lpDevice;
short style, count;
LPPOINT lpPoints;
long lpPPen, lpPBrush, lpDrawMode, lpClipRect;
{
    int rc;

    LockSegment(-1);

    rc = Output(lpDevice, style, count, lpPoints, lpPPen, lpPBrush,
	      lpDrawMode, lpClipRect);

    UnlockSegment(-1);

    return rc;
}


/****************************************************************************\
 *
 *  name:			Output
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

far PASCAL Output(lpDevice, style, count, lpPoints, lpPPen, lpPBrush,
		lpDrawMode, lpClipRect)
	LPDEVICE lpDevice;			/* --> to the destination */
	short style;				/* Output operation                   */
	short count;				/* # of points                        */
	LPPOINT lpPoints;			/* --> to a set of points             */
	long lpPPen;				/* --> to physical pen                */
	long lpPBrush;				/* --> to physical brush              */
	long lpDrawMode;			/* --> to a Drawing mode              */
	long lpClipRect;			/* --> to a clipping rectange if <> 0 */
	{
	short status;
	HANDLE hPoints = 0;

	DBGoutput(("ENTER Output(stubs.c)\n"));

	if (lpDevice->epType)
		{
		register short i;
		register short far *p;

		/* set flag to indicate graphics on PAGE */
		lpDevice->epMode |= ANYGRX;
/*  DBMSG(("ANYGRX set\n"));  */


		if (lpDevice->epNband == TEXTBAND)
			{
			DBGoutput(("EXIT  Output(), return FALSE (TEXTBAND)\n"));
			return FALSE;
			}

		if (lpDevice->epMode & DRAFTFLAG)
			{
			DBGoutput(("EXIT  Output(), return FALSE (DRAFTFLAG)\n"));
			return FALSE;
			}

		/* make our own copy of the points
		 */
		if (!(hPoints = (HANDLE)GlobalAlloc(GMEM_MOVEABLE,
				(DWORD)(count * sizeof(POINT)))))
			{
			DBGoutput(("EXIT  Output(), return FALSE (GlobalAlloc failure)\n"));
			return FALSE;
			}

		if (!(p = (short far *)GlobalLock(hPoints)))
			{
			GlobalFree(hPoints);
			DBGoutput(("EXIT  Output(), return FALSE (GlobalLock failure)\n"));
			return FALSE;
			}

		lmemcpy((LPSTR)p, (LPSTR)lpPoints, count * sizeof(POINT));
		lpPoints = (LPPOINT)p;

		if (style == OS_SCANLINES)
			{
			p++;
			*p++ -= lpDevice->epYOffset >> lpDevice->epScaleFac;
			i = (count << 1) - 2;

			for ( ; i; --i)
				*p++ -= lpDevice->epXOffset >> lpDevice->epScaleFac;
			}
		else
			FatalExit(0x06);

		/* set flag to indicate graphics in BAND */
		lpDevice->epMode |= GRXFLAG;
/*  DBMSG(("GRXFLAG set\n"));  */

		/* point to location of actual storage for bitmap */
		lpDevice->epBmpHdr.bmBits = lpDevice->epBmp;
		lpDevice = (LPDEVICE) &lpDevice->epBmpHdr;
		}

	/*	DBGtrace(("    calling dmOutput(), count=%d\n", count));
	 */

	status = dmOutput(lpDevice, style, count, lpPoints, lpPPen, lpPBrush,
		lpDrawMode, *((long *) &aspect));

	if (hPoints)
		{
		GlobalUnlock(hPoints);
		GlobalFree(hPoints);
		}

	DBGoutput(("EXIT  Output(), return status %d\n", status));
	return status;
	}


int far PASCAL DeviceBitmap(lpDevice, command, lpBitmap, lpBits)
	LPDEVICE lpDevice;
	int command;
	BITMAP far *lpBitmap;
	BYTE far *lpBits;
	{
	DBGtrace(("In DeviceBitmap\n"));
	return (0);
	}


int far PASCAL FastBorder(lpRect, borderWidth, borderDepth,
		rasterOp, lpDevice, lpPBrush, lpDrawMode, lpClipRect)
	LPRECT lpRect;
	WORD borderWidth;
	WORD borderDepth;
	DWORD rasterOp;
	LPDEVICE lpDevice;
	LPSTR lpPBrush;
	LPDRAWMODE lpDrawMode;
	LPRECT lpClipRect;
	{
	DBGtrace(("In FastBorder\n"));
	return (0);
	}


int far PASCAL SetAttribute(lpDevice, stateNum, index, attribute)
	LPDEVICE lpDevice;
	int stateNum;
	int index;
	int attribute;
	{
	DBGtrace(("In SetAttribute\n"));
	return (0);
	}


far PASCAL ScanLR(lpDevice, x, y, Color, DirStyle)
	LPDEVICE lpDevice;
	short x;
	short y;
	long Color;
	short DirStyle;
	{
	short status;
	DBGtrace(("In ScanLR\n"));

	if (!fake(&lpDevice, &x, &y))
		return FALSE;

	return dmScanLR(lpDevice, x, y, Color, DirStyle);
	}


far PASCAL EnumObj(lpDevice, style, lpCallbackFunc, lpClientData)
	LPDEVICE lpDevice;
	short style;
	long lpCallbackFunc;
	long lpClientData;
	{
	DBGtrace(("In EnumObj\n"));
	return dmEnumObj((lpDevice->epType ? (LPDEVICE) & lpDevice->epBmpHdr :
		lpDevice), style, lpCallbackFunc, lpClientData);
	}

far PASCAL ColorInfo(lpDevice, ColorIn, lpPhysBits)
	LPDEVICE lpDevice;
	long ColorIn;
	long lpPhysBits;
	{
	DBGtrace(("In ColorInfo\n"));
	return dmColorInfo((lpDevice->epType ? (LPDEVICE) & lpDevice->epBmpHdr :
		lpDevice), ColorIn, lpPhysBits);
	}

static short fake(lplpDevice, x, y)
	LPDEVICE far *lplpDevice;
	short far *x, far *y;
	{
	register LPDEVICE lpDevice;

	DBGfake(("ENTER fake(stubs.c)\n"));

	lpDevice = *lplpDevice;

	if (lpDevice->epType)
		{
		lpDevice->epMode |= ANYGRX;

		if (lpDevice->epMode & DRAFTFLAG)
			{
			DBGfake(("EXIT  fake(), return FALSE (DRAFTFLAG)\n"));
			return FALSE;
			}

		if (lpDevice->epNband == TEXTBAND)
			{
			DBGfake(("EXIT  fake(), return FALSE (TEXTBAND)\n"));
			return FALSE;
			}

		lpDevice->epBmpHdr.bmBits = lpDevice->epBmp;
			/*point to lpDevice 
				location for storing the bitmap*/

		if (y)
			*y -= lpDevice->epYOffset >> lpDevice->epScaleFac;

		if (x)
			*x -= lpDevice->epXOffset >> lpDevice->epScaleFac;

		lpDevice->epMode |= GRXFLAG;
		*lplpDevice = (LPDEVICE) & lpDevice->epBmpHdr;
			/*fake bitmap within
					LPDEVICE as the actual bitmap*/
		}	

	DBGfake(("EXIT  fake(), return TRUE\n"));
	return TRUE;
	}


#ifdef LASERJET
/*	FakeBoldOverhang
 *
 *	Calculate the overhang amount if we have to synthesize bolding.
 */
static short FakeBoldOverhang(lpFont, lpXform)
	LPFONTINFO lpFont;
	LPTEXTXFORM lpXform;
	{
	short overhang;

	if (lpFont->dfWeight < lpXform->ftWeight)
		{
		overhang = lpXform->ftOverhang;
		DBGtrace(("Overhang for synthesized bold=%d\n", overhang));
		}
	else
		overhang = 0;

	return (overhang);
	}
#endif

