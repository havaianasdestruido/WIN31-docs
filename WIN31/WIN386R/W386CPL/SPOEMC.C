/*
 *  SPOEM -- OEM specific C code
 *
 *     THIS MODULE SUPPORTS IBM AND 100% COMPATIBLE CLONE FIXED DISKS
 *
 * MODIFICATION HISTORY
 *
 *	.01	12/8/86 ARR  Initial cut
 *
 *
 */

#include "winenv.h"

#include  "spart.h"

/* Global Data
 *
 * WARNING WARNING DANGER DANGER!!!!!!! DO NOT DEFINE DATA IN HERE!!!!!
 *					       ======
 *	This is compiled -AL. The C compiler has VERY strange ideas
 *	about where DATA goes in a large model program! Define all data
 *	in the DATA segment in SP.ASM!
 */
extern BYTE  near DrvNum13Set;
extern BYTE  near DrvNumINT13Array[26];
extern ULONG near HidSecINT13Array[26];
extern WORD  near TotHfile;
extern unsigned char near PrmDriveArray[26];


/*
 *  SearchOEMPart - Search for a partition on disks
 *
 *	ENTRY: None
 *
 *	NOTES:
 *	    This routine can remove some drives from consideration by placing
 *	      a 0 in the PrmDriveArray at the appropriate spot.
 *
 *	    This routine can ADD some drives from consideration by placing
 *	      a 1 in the PrmDriveArray at the appropriate spot. THIS IS NOT
 *	      RECOMMENDED!!!! These drives have a 0 because they are either
 *	      invalid, network, or removeable.
 *
 *	    All this routine currently does is validate drives "int 13"ness.
 *
 *	RETURNS:
 *
 *	    Count of non-zero entries in PrmDriveArray. Thus if this routine
 *	    returns 0, there are no valid INT 13 drives.
 *
 */
int near SearchOEMPart(void)
{
    INT13DrvParms ThisDrvPms;
    unsigned int DrvNum13;
    int i;
    int valid = 0;

    if(!DrvNum13Set) {
	if ((TotHfile = GetINT13Parms(0x80,&ThisDrvPms)) == -1)
	    return(0);
	FlushDOS();		      // get caches, etc, out of the way...
	SetINT13DriveArray(TotHfile,PrmDriveArray,DrvNumINT13Array,HidSecINT13Array);
	DrvNum13Set++;
    }

    for(i = 0; i < 26;i++) {
	if(PrmDriveArray[i]) {
	    DrvNum13 = (unsigned int)DrvNumINT13Array[i];
	    if ((TotHfile == 0) || (DrvNum13 == 0x00FF))
		PrmDriveArray[i] = 0;
	    else
		valid++;
	}
    }
    return(valid);
}

/*
 *  SetOEMDOSPart - Set OEM dependant part of PFileContPtr for DOS partition
 *
 *	ENTRY:
 *	       DOS Drive number (A = 0)
 *	       Pointer to Drive Parms
 *	       Pointer to First Cluster # of free block
 *	       Pointer to Number of Clusters in free block
 *	       Sector number of first data sector of drive
 *	       Max clusters for partition
 *		The caller does not want to do the limiting of the size of
 *		the partition because he does not know what alignment
 *		adjustments may need to be made. The correct proceedure is:
 *
 *		    Align First Cluster
 *		    Align End Cluster
 *		    Compute new count of clusters
 *		    if (new count > Max)
 *			compute new end using max
 *			round up end to meet alignment
 *			Compute new count of clusters
 *
 *	NOTES:
 *	       If the starting sector number is changed to get track and/or
 *	       Cylinder alignment, FirstClus and ClusCnt must be changed.
 *	       FirstClus MAY ONLY BE INCREASED!!!!!!!
 *	       ClusCnt MAY ONLY BE DECREASED!!!!!!!
 *	       Be sure to maintain Cluster alignment!!!!!!!
 *
 *	RETURNS:
 *	    TRUE if partition info set in PFileContPtr
 *	    FALSE if error (no message printed)
 *
 */
int near SetOEMDOSPart(PFileForm far *PFileContPtr, unsigned int DrvNum,
		       DParms far *DrvParms,
		       unsigned int far *FirstClus, unsigned int far *ClusCnt,
		       unsigned long FirstDataSec, unsigned int MaxPartClus)
{
    INT13DrvParms ThisDrvPms;
    unsigned int DrvNum13;
    unsigned long HiddenSecs;
    unsigned long startFreeblkSec;
    unsigned long endFreeblkSec;
    unsigned long SectAdjust;
    unsigned int ClusAdjust;
    PFileOEMForm far *pOEMpt;

    /* we only care about drives that we recognize as INT 13 fixed disks
     * all int 13 drives are 512 bytes per sector.
     */
    if(DrvParms->BytesPerSect != 512)
	return(0);
    if(!DrvNum13Set)
	return(0);
    DrvNum13 = (unsigned int)DrvNumINT13Array[DrvNum];
    if(DrvNum13 == 0x00FF)
	return(0);
    if(GetINT13Parms(DrvNum13,&ThisDrvPms) == -1)
	return(0);

    pOEMpt = (PFileOEMForm far *)PFileContPtr->OEMField;

    pOEMpt->PVersion = OEMCURVERSION;
    pOEMpt->PType = OEMINT13TYPE;

    HiddenSecs = HidSecINT13Array[DrvNum];

    startFreeblkSec = FirstDataSec +
		      (((unsigned long)(*FirstClus)-2)*
		      (unsigned long)DrvParms->SectPerClus) +
		      HiddenSecs;

    endFreeblkSec = startFreeblkSec + ((unsigned long)(*ClusCnt) *
			(unsigned long)DrvParms->SectPerClus);
    if(startFreeblkSec % (unsigned long)ThisDrvPms.MaxSec) {
	SectAdjust = (unsigned long)ThisDrvPms.MaxSec -
		     (startFreeblkSec % (unsigned long)ThisDrvPms.MaxSec);
	ClusAdjust = (unsigned int)SectAdjust / DrvParms->SectPerClus;
	startFreeblkSec += SectAdjust;
	*FirstClus += ClusAdjust;
	*ClusCnt   -= ClusAdjust;
	PFileContPtr->DOSStartOffset = (SectAdjust %
				 (unsigned long)DrvParms->SectPerClus)*
				 (unsigned long)DrvParms->BytesPerSect;
	DBG(("SetOEMDOSPart: Increase FirstClus by %d clusters\r\n",ClusAdjust));
    } else {
	PFileContPtr->DOSStartOffset = 0L;
    }
    pOEMpt->INT13DrvNum = DrvNum13;
    pOEMpt->StartCyln = (unsigned int)((startFreeblkSec /
					(unsigned long)ThisDrvPms.MaxSec) /
				       (unsigned long)(ThisDrvPms.MaxHead+1));
    pOEMpt->HeadNumStart = (unsigned int)((startFreeblkSec /
					(unsigned long)ThisDrvPms.MaxSec) %
					(unsigned long)(ThisDrvPms.MaxHead+1));
    if((SectAdjust = endFreeblkSec % (unsigned long)ThisDrvPms.MaxSec)) {
	ClusAdjust = (unsigned int)(SectAdjust /
				    (unsigned long)DrvParms->SectPerClus);
	endFreeblkSec -= SectAdjust;
	*ClusCnt  -= ClusAdjust;
	DBG(("SetOEMDOSPart: Decrease ClusCnt by %d clusters\r\n",ClusAdjust));
    }
    if(*ClusCnt > MaxPartClus) {
	DBG(("SetOEMDOSPart: ClusCnt > MaxPartClus\r\n"));
	endFreeblkSec = startFreeblkSec + ((unsigned long)(MaxPartClus) *
			    (unsigned long)DrvParms->SectPerClus);

	if((SectAdjust = endFreeblkSec % (unsigned long)ThisDrvPms.MaxSec)) {
	    ClusAdjust = (unsigned int)(SectAdjust /
					(unsigned long)DrvParms->SectPerClus);
	    endFreeblkSec -= SectAdjust;
	    MaxPartClus  -= ClusAdjust;
	}
	if(PFileContPtr->DOSStartOffset)
	    MaxPartClus++;
	*ClusCnt = MaxPartClus;
    }
    endFreeblkSec--;
    pOEMpt->EndCyln = (unsigned int)((endFreeblkSec /
				      (unsigned long)ThisDrvPms.MaxSec) /
				      (unsigned long)(ThisDrvPms.MaxHead+1));
    pOEMpt->HeadNumEnd = (unsigned int)((endFreeblkSec /
				      (unsigned long)ThisDrvPms.MaxSec) %
				      (unsigned long)(ThisDrvPms.MaxHead+1));
    pOEMpt->NumHeads = ThisDrvPms.MaxHead + 1;
    pOEMpt->SecPerTrk = ThisDrvPms.MaxSec;

    SectAdjust = (unsigned long)((ThisDrvPms.MaxHead + 1 - pOEMpt->HeadNumStart) +
		 (pOEMpt->HeadNumEnd + 1)); /* #tracks start Cyln + #tracks end cyln */
    if(pOEMpt->EndCyln > (pOEMpt->StartCyln + 1))
	SectAdjust += ((unsigned long)pOEMpt->EndCyln -
		       (unsigned long)(pOEMpt->StartCyln + 1)) *
		       (unsigned long)(ThisDrvPms.MaxHead + 1);
    /*	SectAdjust is now total # of tracks in useable partition */
    SectAdjust *= (unsigned long)pOEMpt->SecPerTrk;
    SectAdjust *= (unsigned long)DrvParms->BytesPerSect;
    /*	SectAdjust is now total # of bytes in useable partition */
    PFileContPtr->DOSEndOffset = SectAdjust - (unsigned long)DrvParms->BytesPerSect +
			   PFileContPtr->DOSStartOffset;
    /* back one sector to point at last sector */

    if(pOEMpt->EndCyln <= pOEMpt->StartCyln)
	return(0);
    return(1);
}
