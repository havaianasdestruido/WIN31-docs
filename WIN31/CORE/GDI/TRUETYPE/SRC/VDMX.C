/******************************Module*Header*******************************\
* Module Name: vdmx.c
*
* Created: 03-Oct-1991 10:58:34
* Author: Jean-francois Peyroux [jeanp]
*
*	  Microsoft Confidential
*
*         Copyright (c) Microsoft Corporation 1989, 1991
*
*         All Rights Reserved
*
* Copyright (c) 1991 Microsoft Corporation
*
*
\**************************************************************************/

#include "os2.h"
#include  "..\fd_lib\os_spe.h"
#include "pmifi.h"

#define  UNNAMED_UNION
#include "fixmath.h"
#include "FSCdefs.h"
#include "fd_royal.h"
#include "sfnt.h"

typedef struct
{
  BYTE    bCharSet;       /* Character set (0=all glyphs, 1=Windows ANSI subset */
  BYTE    xRatio;         /* Value to use for x-Ratio */
  BYTE    yStartRatio;    /* Starting y-Ratio value */
  BYTE    yEndRatio;      /* Ending y-Ratio value */
}  RATIOS;

typedef struct
{
  USHORT  version;        /* Version number for table (starts at 0) */
  USHORT  numRecs;        /* Number of VDMX groups present */
  USHORT  numRatios;      /* Number of aspect ratio groupings */
} VDMX_HDR;

typedef struct
{
  USHORT  yPelHeight;     /* yPelHeight (PPEM in Y) to which values apply */
  short   yMax;           /* yMax (in pels) for this yPelHeight */
  short   yMin;           /* yMin (in pels) for this yPelHeight */
} VTABLE;

typedef struct
{
  USHORT  recs;           /* Number of height records in this group. */
  BYTE    startsz;        /* Starting yPelHeight */
  BYTE    endsz;          /* Ending yPelHeight */
} VDMX;

PRIVATE void ReleaseSFNT3(voidPtr p);
#ifdef	IN_ASM
extern long PASCAL SearchVtable(USHORT, int, VTABLE FAR *);
#endif	/* IN_ASM */

/******************************Public Routine*******************************
 * long FDENTRY Em2FontHeight(HFF hff, short ResX, short ResY, int EM)
 *
 * Description:
 *
 * Calls:
 *	SfntReadFragmentFar
 *	FSWAPL, SWAPW
 *
 * History:
 *	15 Nov 1991	-by-	Raymond E. Endres	[rayen]
 * Added aspect ratio option and optimized the function.
 *	3  Oct 1991	-by-	Jean-francois Peyroux	[jeanp]
 * Wrote it.
 **************************************************************************/

long FDENTRY Em2FontHeight (HFF hff, short ResX, short ResY, int EM)
{
  PFONT	    pfnt = MAKE_PFONT(hff);	/* needed for SfntReadFragmentFar call */
  PSZ	    pchFile;			/* return of SfntReadFragmentFar call */
  USHORT    numRatios;			/* VDMX_HDR.numRatios */
  USHORT    numVtable;			/* VDMX.recs, not VDMX_HDR.numRecs */

  RATIOS    FAR *pRatios;
  VDMX      FAR *pVdmx;
  VTABLE    FAR *pVtable;
  long      lRet, lRet2;
  unsigned  i;	
  BYTE      Abs_EM;

if (EM < 255 && EM >-255) {		/* assume EM > 255 scales linearly */

if (pfnt->uVdmxSize) {		    	/* make sure table is there */
					/* load the whole VDMX table */
	pchFile = (PSZ) SfntReadFragmentFar(CLIENTID(pfnt),
				pfnt->ulVdmxPos, (ULONG)pfnt->uVdmxSize);
	if (pchFile == NULL) 
		return 0;

	numRatios = SWAPW(((VDMX_HDR FAR *) pchFile)->numRatios);
	pRatios = (RATIOS FAR *) &((VDMX_HDR FAR *) pchFile)[1];

	for(i=0; i<numRatios; i++) {
		if (pRatios[i].bCharSet == 1) {			/* must be Windows ANSI subset */
			if (pRatios[i].xRatio == 0) break;	/* auto match if 0 */
			else {					/* is it within aspect ratios */
				lRet = ResY * pRatios[i].xRatio;
				lRet2= ResX * pRatios[i].yStartRatio;
				if (lRet >= lRet2) {
					lRet2 = ResX * pRatios[i].yEndRatio;
					if (lRet <= lRet2) break;
	}	}	}	}

if (i<numRatios) {			/* found an aspect ratio match */

	pVdmx = (VDMX FAR *) (pchFile + SWAPW(((USHORT FAR *) &pRatios[numRatios])[i]));
	Abs_EM = (BYTE) (EM >=0 ? EM : - EM);

if (EM > 0 || Abs_EM >= pVdmx->startsz && Abs_EM <= pVdmx->endsz) {	/* is there a Vtable for this EM */

	pVtable = (VTABLE FAR *) &pVdmx[1];
	numVtable = SWAPW(pVdmx->recs);

#ifdef	IN_ASM
	lRet2 = SearchVtable(numVtable, EM, pVtable);
	ReleaseSFNT3(pchFile);
	return lRet2;	
#else
if (EM > 0) {		/* return the original yPelHeight */
	for (i = 0; i < numVtable; i++) {
		if (SWAPW(pVtable[i].yMax) - SWAPW(pVtable[i].yMin) == EM) {
			lRet2 = ((long) (SWAPW(pVtable[i].yMax)) << 16) + SWAPW(pVtable[i].yPelHeight);
			break;
		}
		else if (SWAPW(pVtable[i].yMax) - SWAPW(pVtable[i].yMin) > EM) {
			i = numVtable;
			break;
		}
			
	}
}
else {			/* return the actual height */
	for (i = 0; i < numVtable; i++) {
		if (SWAPW(pVtable[i].yPelHeight) == -EM) {
			lRet2 = ((long) (SWAPW(pVtable[i].yMax)) << 16) - SWAPW(pVtable[i].yMin);
			break;
		}
		else if (SWAPW(pVtable[i].yPelHeight) > -EM) {
			i = numVtable;
			break;
		}
	}
}
if (i < numVtable) {
	ReleaseSFNT3(pchFile);
	return lRet2;
}
#endif	/* IN_ASM */

}
}
ReleaseSFNT3(pchFile);
}
}

return 0;

}



/******************************************************************
 * ReleaseSFNT3 is copied from fd_fnt.c and fd_hfc.c to avoid
 * a far call.
 ******************************************************************/

PRIVATE void ReleaseSFNT3 (voidPtr p)
{
#ifndef M_I386
    // Check if the memory gets allocated
  if ((_segment) p == _segname("_DATA"))
    fs_free (MEM_A (p));
  else
#endif
    FdUnlockSeg (SELECTOROF (p));
}

