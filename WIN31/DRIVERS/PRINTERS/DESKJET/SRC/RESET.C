/*
 *      File:   reset.c
 *
 *              Enable and Disable driver, called on CreateIC/DC.
 *
 *              rev:
 *
 *              11-14-86  msd  added calls to Init/FreeFontSummary
 *
 * $Revision:   1.16  $
 *
 *     $Date:   30 Jan 1990 12:04:26  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/reset.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/reset.c_v  $
 * 
 *    Rev 1.16   30 Jan 1990 12:04:26   steved
 * 
 * 	Changes for math8 support.
 * 
 *    Rev 1.15   12 Jan 1990 15:13:36   steved
 * 
 * 	Changed GDIINFO GDIdefault from 0x203 to 0x300.  This change is 
 * 	necessary for the driver to work under 3.0!!!
 * 
 *    Rev 1.14   07 Nov 1989 11:12:00   steved
 * 
 * 	Removed call to GetModuleHandle and replaced with hLibInst global.
 * 	changed two occurrences of lstrcmp to lstrcmpi.
 * 
 *    Rev 1.13   01 Nov 1989 16:12:32   steved
 * 
 * 	Added debug messages.
 * 
 *    Rev 1.12   27 Oct 1989 16:48:42   steved
 * 
 * 	Added debug information.  After call to GetPaperFormat, we were always
 * 	returning FALSE because of an added debug message.
 * 
 *    Rev 1.11   27 Oct 1989 13:14:52   steved
 * 
 * 	Added debug code.
 * 
 *    Rev 1.10   13 Sep 1989 16:23:42   robinm
 * 
 * 	Added comments and debugging cleanup
 * 
 *    Rev 1.9   07 Sep 1989 11:11:52   robinm
 * 
 * 	Removed windows 2.0 version of GetPaperFormat
 * 
 *    Rev 1.8   06 Sep 1989  9:09:42   steved
 * 
 * 	Modified calls to MakeAppName.
 * 
 *    Rev 1.7   16 Aug 1989 16:08:10   steved
 * 
 * 	Added debuging statements.
 * 
 *    Rev 1.6   12 Aug 1989  9:26:50   steved
 * 
 * 	Added debug statements and local function to dump 
 * 	part of the LPDJDEVMODE structure.
 * 
 *    Rev 1.5   07 Aug 1989 14:31:04   robinm
 * 
 * 	Added PCL_ routines to lock/unlock data sement
 * 
 *    Rev 1.4   01 Aug 1989 16:22:44   robinm
 * 
 * 	Replaced module_hInst handle with hLibInst
 * 	Changed call to GetPaperFormat to match new routine
 * 	Changed LPDEVICE fields to match new driver structure
 * 
 *    Rev 1.3   29 Jul 1989 12:14:44   robinm
 * 
 * 	Changed call to MakeEnvironment to match new one.
 * 
 *    Rev 1.2   07 Jul 1989  7:39:06   robinm
 * 
 * 	Changed DEVMODE to DJDEVMODE
 * 
 *    Rev 1.1   13 Jun 1989 10:10:40   steved
 * 
 * 	Added code to Enable to initialize the printer index field
 * 	in the lpDevice structure variable (lpDevice->prtIndex).
 * 
 *    Rev 1.0   18 Feb 1989 18:23:28   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

/***************************************************************************\
 *							Include  Files
\***************************************************************************/

#include "generic.h"
#include "resource.h"
#define FONTMAN_ENABLE
#define FONTMAN_DISABLE
#include "fontman.h"
#include "strings.h"
#include "environ.h"
#include "utils.h"
#include "dump.h"
#include "paper.h"
#include "version.h"

#define LOCAL static
#undef LASERJET

/***************************************************************************\
 *							Debugging Definintions
\***************************************************************************/

#ifdef DEBUG
	#undef LOCAL_DEBUG
	#undef  DBGpaperfmt
	#undef  DBGdumpenvflag
	#undef  DBGprtcapsflag
#endif

#ifdef LOCAL_DEBUG
	#define DBGentry(msg)           DBMSG(msg)
	#define DBGheap(msg)            DBMSG(msg)
	#define DBGenable(msg)          DBMSG(msg)
	#define DBGdisable(msg)         DBMSG(msg)
	#define DBGgetgdiinfo(msg)      DBMSG(msg)
	#define DBGwep(msg)             DBMSG(msg)
#else
	#define DBGentry(msg)           /* null */
	#define DBGheap(msg)            /* null */
	#define DBGenable(msg)          /* null */
	#define DBGdisable(msg)         /* null */
	#define DBGgetgdiinfo(msg)      /* null */
	#define DBGwep(msg)             /* null */
#endif

#ifdef LOCAL_DEBUG
	LOCAL void DBGdumpEnvironment(LPDJDEVMODE);
#endif

/***************************************************************************\
 *							Forward Procedures
\***************************************************************************/

void PASCAL GetGdiInfo(GDIINFO FAR *, short, short);
static int heapinit(LPDEVICE);
short FAR PASCAL Enable(LPDEVICE,short,LPSTR,LPSTR,LPDJDEVMODE);
int   FAR PASCAL Disable(LPDEVICE);

/***************************************************************************\
 * The default portrait GDI info (for portrait mode) to describe the printer
 * to windows
\***************************************************************************/

GDIINFO GDIdefault = { 0x300,	/* dpVersion = 3.00 */
	DT_RASPRINTER,				/* devices classification */
	0,							/* dpHorzSize = page width in millimeters */
	0,							/* dpVertSize = page height in millimeters */
	0,							/* dpHorzRes = pixel width of page */
	0,							/* dpVertRes = pixel height of page */
	1,							/* dpBitsPixel = bits per pixel */
	1,							/* dpPlanes = number of bit planes */
	17,							/* dpNumBrushes = number of brushes */
	2,							/* dpNumPens = number of pens on the device */
	0,							/* futureuse (not documented) */
	4,						/* dpNumFonts = number of fonts the device has */
	2,					/* dpNumColors = number of colors in the color table*/
	0,						/* dpDEVICEsize = size of the device desciptor */
	CC_NONE,					/* dpCurves = no curve capabilities */
	LC_NONE,					/* dpLines = no line capabilities */
	PC_SCANLINE,				/* dpPolygonals = scanline capabilities */
	TC_OP_CHARACTER | TC_UA_ABLE,                           /* dpText */
	CP_NONE,					/* dpClip = no clipping of output */
	RC_BITBLT | RC_BANDING | RC_SCALING | RC_GDI15_OUTPUT,	/* dpRaster = (BitBlt only) */
	XASPECT,					/* dpAspectY = x major distance */
	YASPECT,					/* dpAspectX = y major distance */
	XYASPECT,					/* dpAspectXY = hypotenuse distance */
	MAXSTYLELEN,		/* dpStyleLen = Length of segment for line style */
		{ 254, 254 },		/* dpMLoWin: tenths of a millimeter in an inch */
		{ HDPI, -VDPI },	/* dpMLoVpt: device resolution in dots per inch */
		{ 2540, 2540 },	/* dpMHiWin: hundreths of a millimeter in an inch */
		{ HDPI, -VDPI },	/* dpMHiVpt: device resolution in dots per inch */
		{ 100, 100 },		/* dpELoWin: hundreths of an inch in an inch */
		{ HDPI, -VDPI },	/* dpELoVpt: device resolution in dots per inch */
		{ 1000, 1000 },		/* dpEHiWin: thousandths of an inch in an inch */
		{ HDPI, -VDPI },	/* dpEHiVpt: device resolution in dots per inch */
		{ 1440, 1440 },			/* dpTwpWin: twips in an inch */
		{ HDPI, -VDPI },	/* dpTwpVpt: device resolution in dots per inch */
	HDPI,						/* dpLogPixelsX */
	VDPI,						/* dpLogPixelsY */
	DC_SPDevice,	/* dpDCManage: Seperate PDevice required per filename*/
	0, 0, 0, 0, 0				/* futureuse3 to futureuse 7 */
	};

/***************************************************************************\
 *							Debugging Procedures
\***************************************************************************/

#ifdef LOCAL_DEBUG
static void dumplpDevice(lpDevice)
	LPDEVICE lpDevice;
	{
	DBMSG(("lpDevice=%lp\n", lpDevice));
	DBMSG(("epType = %d\n", lpDevice->epType));
	DBMSG(("epBmpHdr = %p\n", lpDevice->epBmpHdr));
	DBMSG(("  epBmpHdr.bmType = %d\n", lpDevice->epBmpHdr.bmType));
	DBMSG(("  epBmpHdr.bmWidth = %d\n",
		(unsigned)lpDevice->epBmpHdr.bmWidth));
	DBMSG(("  epBmpHdr.bmHeight = %d\n",
		(unsigned)lpDevice->epBmpHdr.bmHeight));
	DBMSG(("  epBmpHdr.bmWidthBytes = %d\n",
		(unsigned)lpDevice->epBmpHdr.bmWidthBytes));
	DBMSG(("  epBmpHdr.bmPlanes = %d\n", (BYTE)lpDevice->epBmpHdr.bmPlanes));
	DBMSG(("  epBmpHdr.bmBits = %lp\n", lpDevice->epBmpHdr.bmBits));
	DBMSG(("  epBmpHdr.bmWidthPlanes = %ld\n",
		(unsigned long)lpDevice->epBmpHdr.bmWidthPlanes));
	DBMSG(("  epBmpHdr.bmlpBDevice = %lp\n", lpDevice->epBmpHdr.bmlpPDevice));
/*
	DBMSG(("  epBmpHdr.bmSegmentIndex = %d\n",
		(unsigned)lpDevice->epBmpHdr.bmSegmentIndex));
	DBMSG(("  epBmpHdr.bmScanSegment = %d\n",
		(unsigned)lpDevice->epBmpHdr.bmScanSegment));
	DBMSG(("  epBmpHdr.bmFillBytes = %d\n",
		(unsigned)lpDevice->epBmpHdr.bmFillBytes));
	DBMSG(("  epBmpHdr.futureUse4 = %d\n",
		(unsigned)lpDevice->epBmpHdr.futureUse4));
	DBMSG(("  epBmpHdr.futureUse5 = %d\n",
		(unsigned)lpDevice->epBmpHdr.futureUse5));
*/
	DBMSG(("epPF = %p\n", lpDevice->epPF));
	DBMSG(("ephDC = %d\n", lpDevice->ephDC));
	DBMSG(("epMode = %d\n", lpDevice->epMode));
	DBMSG(("epNband = %d\n", lpDevice->epNband));
	DBMSG(("epXOffset = %d\n", lpDevice->epXOffset));
	DBMSG(("epYOffset = %d\n", lpDevice->epYOffset));
	DBMSG(("epJob = %d\n", lpDevice->epJob));
	DBMSG(("epDoc = %d\n", lpDevice->epDoc));
	DBMSG(("epPtr = %d\n", (unsigned)lpDevice->epPtr));
	DBMSG(("epXerr = %d\n", lpDevice->epXerr));
	DBMSG(("epECtl = %d\n", lpDevice->epECtl));
	DBMSG(("epCurx = %d\n", lpDevice->epCurx));
	DBMSG(("epCury = %d\n", lpDevice->epCury));
	DBMSG(("epHFntSum = %d\n", lpDevice->epHFntSum));
	}
#endif

/***************************************************************************\
 *								Code
\***************************************************************************/

/*
 *  PCL_Enable
 *
 *  Enable entry point to lock/unlock data segment.
 */

short FAR PASCAL
PCL_Enable(lpDevice, style, lpDeviceType, lpOutputFile, lpStuff)
LPDEVICE lpDevice;
short style;
LPSTR lpDeviceType;
LPSTR lpOutputFile;
LPDJDEVMODE lpStuff;
{
    short rc;

    LockSegment(-1);

    rc = Enable(lpDevice, style, lpDeviceType, lpOutputFile, lpStuff);

    UnlockSegment(-1);

    return rc;
}

/*	Enable
 *
 *	GDI calls this proc when the application does a CreateIC or CreateDC.
 */
short FAR PASCAL Enable(lpDevice, style, lpDeviceType, lpOutputFile, lpStuff)
	LPDEVICE lpDevice;
	short style;
	LPSTR lpDeviceType;
	LPSTR lpOutputFile;
	LPDJDEVMODE lpStuff;
	{
	PAPERFORMAT pf;
	DJDEVMODE tempEnviron;
	extern HANDLE hLibInst;


	DBGenable(("Enable(reset.c): ENTER\n"));

	DBGentry(("Enable(%lp,%d,%lp,%lp,%lp)\n", lpDevice, style, lpDeviceType,
		lpOutputFile, lpStuff));
	DBGentry(("Enable(): lpDeviceType=%ls\n", lpDeviceType));
	DBGentry(("Enable(): lpOutputFile=%ls\n", lpOutputFile));

#ifdef LOCAL_DEBUG

	DBGenable(("Enable(): style=%d", style));
	if (style & InquireInfo)
		DBGenable((", InquireInfo"));
	if (style & EnableDevice)
		DBGenable((", EnableDevice"));
	if (style & InfoContext)
		DBGenable((", InfoContext"));
	DBGenable(("\n"));

#endif

    /*	If the caller has passed in an environment, make sure it's valid.
     *	If one wasn't passed in, then build one.
     */

	if (lpStuff)
		{
		DBGenable(("Enable(): Environment passed in\n"));
		if (lpStuff->dm.dmSize != sizeof(DEVMODE) ||
			lpStuff->dm.dmDriverVersion != VNUMint ||
			lpStuff->dm.dmSpecVersion != DM_SPECVERSION ||
			lpStuff->dm.dmDriverExtra != sizeof(DJDEVMODE)-sizeof(DEVMODE) ||
			lstrcmpi((LPSTR)lpDeviceType, (LPSTR)lpStuff->dm.dmDeviceName))
			{
			DBGenable(("Enable(): EXIT, returning FALSE, incomming "
				"environment invalid\n"));
			return FALSE;
			}
		}
	else
		{
		DBGenable(("Enable(): Environment NOT passed in\n"));
		DBGenable(("   ... creating one...\n"));
		MakeEnvironment(&tempEnviron, lpDeviceType, lpOutputFile, NULL);
		SetEnvironment(lpOutputFile, (LPSTR)&tempEnviron, sizeof(DJDEVMODE));
		lpStuff = &tempEnviron;
		}

#ifdef DBGdumpenvflag
	DBGdumpEnvironment(lpStuff);
#endif

	/*	Read the paper format resource.
	 */
	if (!GetPaperFormat(&pf, hLibInst, lpStuff->paperInd,
		lpStuff->dm.dmPaperSize,lpStuff->dm.dmOrientation))
		{
		DBGenable(("Enable(): EXIT, returning false, no paper format\n"));
		return FALSE;
		}

	if (style & InquireInfo)
		{
		/*fill in GDIInfo structure
		 */
		GetGdiInfo((GDIINFO FAR *)lpDevice, lpStuff->dm.dmOrientation,
			lpStuff->prtCaps);

		/* give GDIINFO needed size of LPDEVICE structure
		 */
		((GDIINFO far *)lpDevice)->dpDEVICEsize = style & InfoContext ?
			sizeof(DEVICEHDR) : (sizeof (DEVICE) +
			/*add size of storage for 300 dpi memory bitmap*/
			(((pf.BandWidth >> 3) * pf.BandHeight) >> lpStuff->prtResFac));



		/* Give the paper size in millimeters (25.4 mm/inch)
		 */
		DBGenable(("   sizeof LPDEVICE structure %d\n",
			((GDIINFO far *)lpDevice)->dpDEVICEsize));

			
		((GDIINFO far *)lpDevice)->dpHorzSize =
			(short)ldiv(labdivc((long)pf.xImage,(long)254,(long)HDPI),(long)10);

		((GDIINFO far *)lpDevice)->dpVertSize =
			(short)ldiv(labdivc((long)pf.yImage,(long)254,(long)VDPI),(long)10);

		/*Give the paper size in device units ie. dots
		 */
		((GDIINFO far *)lpDevice)->dpHorzRes = pf.xImage;			     
		((GDIINFO far *)lpDevice)->dpVertRes = pf.yImage;

		/* DBGenable(("dpxImage is %d, dpyImage %d\n", pf.xImage, pf.yImage));
		*/

		DBGenable(("Enable(): EXIT, returning sizeof GDIINFO\n"));

		return sizeof (GDIINFO);
		}
#ifdef DBGprtcapsflag
	DBGenable(("Enable(): prtCaps(%d)...\n", (WORD)lpStuff->prtCaps));
	if (lpStuff->prtCaps & HPJET)
		DBMSG(("   HPJET       printer has capabilities of a laserjet\n"));
	if (lpStuff->prtCaps & HPPLUS)
		DBMSG(("   HPPLUS      printer has capabilities of a laserjet plus\n"));
	if (lpStuff->prtCaps & HP500)
		DBMSG(("   HP500       printer has capabilities of a laserjet 500\n"));
	if (lpStuff->prtCaps & LOTRAY)
		DBMSG(("   LOTRAY      lower tray is handled\n"));
	if (lpStuff->prtCaps & NOSOFT)
		DBMSG(("   NOSOFT      printer does *not* support downloadable fonts\n"));
	if (lpStuff->prtCaps & NOMAN)
		DBMSG(("   NOMAN       manual feed is *not* supported\n"));
	if (lpStuff->prtCaps & NOBITSTRIP)
		DBMSG(("   NOBITSTRIP  printer cannot support internal bit stripping\n"));
	if (lpStuff->prtCaps & PAPERB5)
		DBMSG(("   PAPERB5     printer can handle B5 paper\n"));
	if (lpStuff->prtCaps & HPEMUL)
		DBMSG(("   HPEMUL      printer emulates an hplaserjet\n"));
	if (lpStuff->prtCaps & PAPEREXEC)
		DBMSG(("   PAPEREXEC   printer can handle Exec paper\n"));
	if (lpStuff->prtCaps & PAPERA3)
		DBMSG(("   PAPERA3     printer can handle A3 paper\n"));
	if (lpStuff->prtCaps & PAPERLEDGER)
		DBMSG(("   PAPERLEDGER printer can handle ledger paper\n"));
	if (lpStuff->prtCaps & PRINTDUPLEX)
		DBMSG(("   PRINTDUPLEX printer can print duplex\n"));
	if (lpStuff->prtCaps & AUTOSELECT)
		DBMSG(("   AUTOSELECT  printer selects paper bin based on paper size (auto select)\n"));
	if (lpStuff->prtCaps & BOTHORIENT)
		DBMSG(("   BOTHORIENT  printer can print fonts in any orientation\n"));
	if (lpStuff->prtCaps & NEWPAPER)
		DBMSG(("   NEWPAPER    printer uses new paper select strings\n"));
#endif	

	/*	fill in LPDEVICE structure
	 */
	DBGenable(("   Initializing LPDEVICE\n"));
	lmemset((LPSTR)lpDevice, 0, sizeof (DEVICEHDR));
	
	lmemcpy((LPSTR)&lpDevice->epPF, (LPSTR)&pf, sizeof(PAPERFORMAT));


	if (lpStuff->dm.dmOrientation == DMORIENT_LANDSCAPE)
		{
		lpDevice->epType = (short)DEV_LAND;
		lpDevice->empty_raster_row = 0;
		lpDevice->graphics = 0;
		lpDevice->epBmpHdr.bmWidth = pf.BandWidth;
		lpDevice->epBmpHdr.bmHeight = pf.BandHeight >> lpStuff->prtResFac;
		lpDevice->epBmpHdr.bmWidthBytes = (pf.BandWidth) / 8;
		lpDevice->epBmpHdr.bmWidthPlanes =
			(pf.BandWidth) / 8 * (pf.BandHeight >> lpStuff->prtResFac);
		}
	else
		{
		lpDevice->epType = (short)DEV_PORT;
		lpDevice->empty_raster_row = 0;
		lpDevice->text_baseline = 0;
		lpDevice->graphics = 0;
	 	lpDevice->index = 0;
	 	lpDevice->max_point_size = 0;				    
		lpDevice->look_ahead = 0;
		lpDevice->start_queue = 0;
		lpDevice->epBmpHdr.bmWidth = pf.BandWidth >> lpStuff->prtResFac;
		lpDevice->epBmpHdr.bmHeight = pf.BandHeight;
		lpDevice->epBmpHdr.bmWidthBytes =
			(pf.BandWidth >> lpStuff->prtResFac) / 8;
		lpDevice->epBmpHdr.bmWidthPlanes =
			(pf.BandWidth >> lpStuff->prtResFac) / 8 * (pf.BandHeight);
		}

	/* Initialize Priority Queues for text printing */
	if (!(style & InfoContext))  
		{
		DBGenable(("	!(style & InfoContext)\n"));
		if (lpDevice->epType == (short)DEV_PORT)
			{			
			if ((heapinit(lpDevice)))			       
				{      
				if (!(lpDevice->epYPQ = CreatePQ(PQ_SIZE)))
					{
					DBGenable(("	Priority Queue creation failed.\n"));
					GlobalFree(lpDevice->epHeap);

		DBGenable(("Enable(): EXIT, returning FALSE, !(style & InfoContext)\n"));

					return FALSE;
					}
				else  DBGenable(("	CreatePQ successful\n"));
				}
			else	 
				{
				DBGenable(("Enable(): EXIT, returning FALSE, HeapInit failed\n"));
				return FALSE;		     
				}			
			}			
		else DBGenable(("	epType != DEV_PORT\n"));
		}

	lpDevice->prtIndex = lpStuff->prtIndex;			
	lpDevice->epBmpHdr.bmPlanes = 1;
	lpDevice->epBmpHdr.bmBitsPixel = 1;
	lpDevice->epScaleFac = lpStuff->prtResFac;
#ifdef LASERJET
	/*convert KB to bytes*/
	lpDevice->epAvailMem = lmul((long)lpStuff->availmem, ((long)1 << 10));
	lpDevice->epFreeMem = lpDevice->epAvailMem;
	lpDevice->epDuplex = lpStuff->duplex;
#endif
	lpDevice->epCopies = lpStuff->dm.dmCopies;
	lpDevice->epTray = lpStuff->dm.dmDefaultSource;
	lpDevice->epPaper = lpStuff->dm.dmPaperSize;
	lpDevice->epMaxPgSoft = lpStuff->maxPgSoft;
	lpDevice->epMaxSoft = lpStuff->maxSoft;
	lpDevice->epCaps = lpStuff->prtCaps;
	lpDevice->epTxWhite = lpStuff->txwhite;
	lpDevice->epOptions = lpStuff->options;
	lpDevice->epJust = fromdrawmode;

	lstrcpy(lpDevice->epBug, (LPSTR)BUG_PROTECTION);

	if (lpOutputFile)
		{
		lstrncpy(lpDevice->epPort, lpOutputFile, NAME_LEN);
		lpDevice->epPort[NAME_LEN-1] = '\0';
		}
	else
		LoadString(hLibInst, NULL_PORT, (LPSTR)lpDevice->epPort,
			NAME_LEN);

	lstrncpy(lpDevice->epDevice, lpDeviceType, NAME_LEN);
	lpDevice->epDevice[NAME_LEN-1] = '\0';

	lpDevice->epLPFntSum = 0L;
	lpDevice->epHWidths = 0;

	if (lpDevice->epHFntSum =
		GetFontSummary(lpOutputFile, lpDeviceType, lpStuff, hLibInst))
		{
		DBGenable(("Enable(): EXIT, returning TRUE, Enabled\n"));
		return TRUE;
		}
	else
		{
		DBGenable(("Enable(): EXIT, returning FALSE, NOT Enabled\n"));
		return FALSE;
		}	
	}


/*
 *  PCL_Disable
 *
 *  Disable entry point to lock/unlock data segment.
 */

int FAR PASCAL
PCL_Disable(lpDevice)
LPDEVICE lpDevice;
{
    int rc;

    LockSegment(-1);

    rc = Disable(lpDevice);

    UnlockSegment(-1);

    return rc;
}


/*	Disable												   
 */
far PASCAL Disable(lpDevice)
	LPDEVICE lpDevice;
	{

	DBGdisable(("Disable(reset.c): ENTER\n"));
	DBGentry(("Disable(%lp)\n", lpDevice));
						
	if (lstrcmpi(lpDevice->epBug, (LPSTR)BUG_PROTECTION))
		{
		DBGdisable(("Disable(): EXIT, bad pointer to lpDevice\n"));
		return TRUE;
		}

	if (lpDevice->epHWidths)
		{
		GlobalFree(lpDevice->epHWidths);
		lpDevice->epHWidths = 0;
		}

	if (lpDevice->epType == (short)DEV_PORT)
		{
		DeletePQ(lpDevice->epYPQ);
		DBGdisable(("Priority Queue deleted.\n"));
		GlobalFree(lpDevice->epHeap);
		}

	FreeFontSummary(lpDevice);

	DBGdisable(("Disable(): EXIT, returning TRUE\n"));

	return TRUE;
	}


/*	GetGdiInfo
 *
 *	Get the default GDIINFO structure.
 */
void PASCAL GetGdiInfo(lpdp, orient, prtCaps)
	GDIINFO FAR *lpdp;
	short orient;
	short prtCaps;
	{

	DBGgetgdiinfo(("GetGdiInfo(reset.c): ENTER\n"));

	lmemcpy((LPSTR)lpdp, (LPSTR) &GDIdefault, sizeof (GDIINFO));

	if (orient == DMORIENT_LANDSCAPE)
		{
		/*	reverse necessary horizontal and vertical fields
		 */
		PTTYPE far *iptr;
		short temp, index;

		if (HDPI != VDPI)
			{
			/*	exchange x and y values
			 */
			temp = lpdp->dpAspectX;
			lpdp->dpAspectX = lpdp->dpAspectY;
			lpdp->dpAspectY = temp;
			}

		/*	exchange x and y settings for page measurement values
		 *	invert 1 <--> 2, 3 <--> 4 for landscape
		 */

		/*	exchange x and y values
		 */
		for (iptr = &(lpdp->dpMLoWin), index = 0;
			index < 10;
			iptr++, index++)
			{
			if (iptr->ycoord >= 0)
				{
				temp = iptr->ycoord;
				iptr->ycoord = iptr->xcoord;
				iptr->xcoord = temp;
				}
			else
				{
				temp = -iptr->ycoord;
				iptr->ycoord = -iptr->xcoord;
				iptr->xcoord = temp;
				}
			}
		}

	/*	We can do strike-out if the printer is anything other
	 *	than a normal laserjet.
	 */
	if (!(prtCaps & HPJET))
		lpdp->dpText |= TC_SO_ABLE;

	DBGgetgdiinfo(("GetGdiInfo(): EXIT\n"));

	}

static int heapinit(lpDevice)
	LPDEVICE lpDevice;
	{
	DBGheap(("In HeapInit\n"));
    if (!(lpDevice->epHeap = GlobalAlloc(GMEM_MOVEABLE, (long)INIT_BUF)))
		{
		DBGheap(("	returning FALSE\n"));
                return FALSE;
		}
    lpDevice->epHPsize = INIT_BUF;
    lpDevice->epHPptr = 0;
	DBGheap(("	returning TRUE\n"));
        return TRUE;
}

#ifdef DBGdumpenvflag
LOCAL void DBGdumpEnvironment(lpStuff)
	LPDJDEVMODE lpStuff;
	{
	DBMSG(("lpStuff->dm.dmDeviceName  = <%ls>\n", (LPSTR)lpStuff->dm.dmDeviceName));
	DBMSG(("lpStuff->dm.dmSpecVersion = %4xh\n", lpStuff->dm.dmSpecVersion));
	DBMSG(("lpStuff->romcount         = %d\n", lpStuff->romcount));
	}
#endif

// WEP() -- called when module is loaded or unloaded.
//
// this one does nothing...

void FAR PASCAL WEP(fExit)
int fExit;
{

	DBGwep(("WEP(reset.c): ENTER\n"));
	DBGwep(("WEP(): EXIT\n"));
}	// WEP()



