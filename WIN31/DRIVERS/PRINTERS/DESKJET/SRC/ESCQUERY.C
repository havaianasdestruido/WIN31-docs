/*
 *      File:   escquery.c
 *
 * $Revision:   1.1  $
 *
 *     $Date:   31 Aug 1989 13:56:12  $
 *
 *   $Author:   robinm  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/escquery.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/escquery.c_v  $
 * 
 *    Rev 1.1   31 Aug 1989 13:56:12   robinm
 * 
 * 	Added SETABORTPROC as a supported escape QUERYESCSUPPORT
 * 
 *    Rev 1.0   07 Aug 1989 14:25:10   robinm
 * Initial revision.
 */

/***************************************************************************\
 *							Include  Files
\***************************************************************************/

#include "generic.h"
#include "resource.h"
#include "extescs.h"

/***************************************************************************\
 *							Forward Procedures
\***************************************************************************/

int FAR PASCAL Control		(LPDEVICE, short, LPSTR, LPPOINT);
int far PASCAL Control_II	(LPDEVICE, short, LPSTR, LPPOINT);


/***************************************************************************\
 *								  Code
\***************************************************************************/

/****************************************************************************\
 *
 *  name:			PCL_Control
 *
 *	description:	Control entry point to lock/unlock the data segment.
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
PCL_Control(LPDEVICE lpDevice, short function, LPSTR lpInData,
    LPPOINT lpOutData) {

    int rc;

    LockSegment(-1);

    rc = Control(lpDevice,function,lpInData,lpOutData);

    UnlockSegment(-1);

    return rc;
}

/****************************************************************************\
 *
 *  name:			Control
 *
 *	description:	
 *
 *		Windows Escape() function QUERYESCSUPPORT.  The function is organized
 *		so the bulk of the work is done in control.c, this file supports only
 *		QUERYESCSUPPORT and some small speedups.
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

int far PASCAL Control(lpDevice, function, lpInData, lpOutData)
    LPDEVICE lpDevice;
    short function;
    LPSTR lpInData;
    LPPOINT lpOutData;
    {
    if (function == QUERYESCSUPPORT)
	{
	short i = *(short far *)lpInData;

	DBMSG(("QUERYESCSUPPORT(%d)\n", i));

	switch (i)
		{
		case NEWFRAME:
		case ABORTDOC:
		case NEXTBAND:
		case STARTDOC:
		case ENDDOC:
	    case SETABORTPROC:
	    case QUERYESCSUPPORT:
		case DRAFTMODE:
		case GETPHYSPAGESIZE:
		case GETPRINTINGOFFSET:
		case GETSCALINGFACTOR:
		case BANDINFO:
		case DEVICEDATA:
		case SETALLJUSTVALUES:
		case GETSETPAPERBINS:
		case ENUMPAPERBINS:
	    case GETTECHNOLOGY:
			return TRUE;
#ifdef LASERJET
		case GETEXTENDEDTEXTMETRICS:
		case SETCOPYCOUNT:
		case GETPAIRKERNTABLE:
		case GETTRACKKERNTABLE:
		case GETSETPRINTORIENT:
			return TRUE;
		case DRAWPATTERNRECT:
			if (lpDevice->epCaps & HPJET)
				return FALSE;		/* Printer cannot do rules */
			else
				return TRUE;
		case ENABLEDUPLEX:
			if (lpDevice->epCaps & PRINTDUPLEX)
				return TRUE;		/* Printer can print duplex */
			else
				return FALSE;
#endif
 		default:
 			return FALSE;
 		}	/* end of switch */
	}
    else
	{
#ifdef LASERJET
	if (function == GETEXTENDEDTEXTMETRICS)
	    {
	    /*  Speedup for GETEXTENTEDTEXTMETRICS, if the font is
             *  from the resources (resident or cartridge font), then
             *  we know there are no extended text metrics.
             */
	    LPFONTINFO lpFont = ((LPEXTTEXTDATA)lpInData)->lpFont;

	    DBMSG(("Control(): quick GETEXTTEXTMETRICS\n"));

	    if (((LPPRDFONTINFO)lpFont)->isextpfm == FALSE)
		return FALSE;
	    }
#endif
	return (Control_II(lpDevice,function,lpInData,lpOutData));
	}
}



