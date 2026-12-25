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

#include	<stdlib.h>
#include	<stdio.h>
#include	<io.h>
#include	<sys\types.h>
#include	<sys\stat.h>
#include	"spart.h"

/*
 * Messages in spoemmes.asm
 */
extern char SECONDPART[];
extern char UNUSEDPART[];
/*
 * Global Data
 */
extern char PartSpecFile[];
extern PFileForm PartSpecFileCont;
extern FILE *pfile;

char   DrvNum13Set = 0;
unsigned char DrvNumINT13Array[26];
unsigned long HidSecINT13Array[26];
unsigned int TotHfile = 0;

#if 0

	// not needed.  this version of spart does not support OEM partitions

/*
 *  ClearOEMPart - Clear off OEM partition
 *
 *	ENTRY: None
 *
 *	NOTES: Looks for a currently defined OEM partition and deletes it.
 *
 *	RETURNS:
 *	    TRUE if a partition was found and deleted
 *	    FALSE if no partition was found
 *
 */
int ClearOEMPart(void)
{
    INT13DrvParms ThisDrvPms;
    int i,j;
    unsigned int DrvNum13;
    unsigned char PartSecBuf[512];
    HFPartition  *pOEMp;
    PartitionRec *pOEMpr;

    if(!DrvNum13Set) {
	return(0);
    }
    if(TotHfile == 0)
	return(0);

    for (i=0;i<26;i++) {

	DrvNum13 = (unsigned int)DrvNumINT13Array[i];
	if ((DrvNum13 != 0x00FF)&&(GetINT13Parms(DrvNum13,&ThisDrvPms) != -1)) {
	    if (GetPartition(DrvNum13,PartSecBuf)) {
		pOEMp = (HFPartition  *)PartSecBuf;
		pOEMpr = &(pOEMp->Partition1);
		if (pOEMp->PSig == 0xAA55) {
		    for (j=0;j<4;j++) {
			if (pOEMpr->SysInd == 0x21) {
			    pOEMpr->SysInd = 0;
			    pOEMpr->BootInd = 0;
			    pOEMpr->StartHd = 0;
			    pOEMpr->StartSct = 0;
			    pOEMpr->StartCln = 0;
			    pOEMpr->EndHd = 0;
			    pOEMpr->EndSct = 0;
			    pOEMpr->EndCln = 0;
			    pOEMpr->StartRelSect = 0;
			    pOEMpr->PartSize = 0;
			    SetPartition(DrvNum13,PartSecBuf);
			    return(1);
			}
			pOEMpr++;
		    }
		}
	    }
	}
    }
    return(0);
}




int SetSpartFrPar(unsigned int DrvNum13,PFileOEMForm *pOEMpt,
		  PartitionRec *pOEMpr,INT13DrvParms *p13Dparms)
{
    pOEMpt->PVersion = OEMCURVERSION;
    pOEMpt->PType = OEMINT13TYPE;
    pOEMpt->INT13DrvNum = DrvNum13;
    pOEMpt->HeadNumStart = pOEMpr->StartHd;
    pOEMpt->HeadNumEnd = pOEMpr->EndHd;
    pOEMpt->StartCyln = (unsigned int)pOEMpr->StartCln | (((unsigned int)pOEMpr->StartSct << 2)&0x0300);
    pOEMpt->EndCyln = (unsigned int)pOEMpr->EndCln | (((unsigned int)pOEMpr->EndSct << 2)&0x0300);
    pOEMpt->NumHeads = p13Dparms->MaxHead+1;
    pOEMpt->SecPerTrk = p13Dparms->MaxSec;
    PartSpecFileCont.DOSEndOffset = PartSpecFileCont.DOSStartOffset = 0L;
    return(1);
}

#endif


/*
 *  SearchOEMPart - Search for a partition on disks
 *
 *	ENTRY: Pointer to 26 element array of "valid" drives to look on.
 *
 *	NOTES:
 *	    This routine can remove some drives from consideration by placing
 *	      a 0 in the DrvArray at the appropriate spot. This prevents
 *	      code that follows this when no OEM partition is found from
 *	      considering drives which the OEM thinks it shouldn't.
 *
 *	    This routine can ADD some drives from consideration by placing
 *	      a 1 in the DrvArray at the appropriate spot. THIS IS NOT
 *	      RECOMMENDED!!!! These drives have a 0 because they are either
 *	      invalid, network, or removeable.
 *
 *	RETURNS:
 *	    TRUE if partition found; PartSpecFileCont filed in with info
 *	    FALSE if no partition found
 *
 *
 ****** NOTE:	This has been trimmed down so that it only builds the
 *	drive array for int 13 drives.  it does not support real disk
 *	partitions
 */
int SearchOEMPart(char *DrvArray)
{
  INT13DrvParms ThisDrvPms;
  unsigned char LastHead;
  unsigned int LastCyln;
  unsigned int TmpCyln;
  unsigned int DrvNum13;
  unsigned long SizePart;
  int i,j;
  char firstDOSPart;
  unsigned char PartSecBuf[512];
  HFPartition  *pOEMp;
  PartitionRec *pOEMpr;
  PFileOEMForm *pOEMpt;
  char buf[200];

//  pOEMpt = (PFileOEMForm *)PartSpecFileCont.OEMField;

  if (!DrvNum13Set) {
      if ((TotHfile = GetINT13Parms(0x80,&ThisDrvPms)) == -1)
	  return(0);
      SetINT13DriveArray(TotHfile,DrvArray,DrvNumINT13Array,HidSecINT13Array);
      DrvNum13Set++;
  }

  for (i = 0; i < 26;i++) {

    if (*DrvArray) {

      DrvNum13 = (unsigned int)DrvNumINT13Array[i];

      if ((TotHfile == 0) || (DrvNum13 == 0x00FF))
	*DrvArray = 0;

#if 0
      // disable this so that we don't use actual disk partitions for
      // spart partitions.

      else {
	if (GetINT13Parms(DrvNum13,&ThisDrvPms) != -1) {
	  if (GetPartition(DrvNum13,PartSecBuf)) {
	    pOEMp = (HFPartition  *)PartSecBuf;
	    pOEMpr = &(pOEMp->Partition1);
	    if (pOEMp->PSig == 0xAA55) {
	      firstDOSPart = 0;
	      for (j=0;j<4;j++) {
		if ((pOEMpr->SysInd == 1)||(pOEMpr->SysInd == 4)) {
		  if (firstDOSPart) {
		    if (pOEMpr->BootInd == 0) {

		      wsprintf(buf, SECONDPART, (char)i+'A');
		      if (MessageBox(NULL, buf, szSpart, MB_YESNO | MB_SYSTEMMODAL) == IDYES) {
			pOEMpr->SysInd = 0x21;
			SetPartition(DrvNum13,PartSecBuf);
			SetSpartFrPar(DrvNum13,pOEMpt,pOEMpr,&ThisDrvPms);
			return(1);
		      }

		    }
		  } else {
		    firstDOSPart++;
		  }
		}
		pOEMpr++;
	      }
	      pOEMpr = &(pOEMp->Partition1);
	      LastHead = 0;
	      LastCyln = 0;
	      for (j=0;j<4;j++) {
		if (pOEMpr->SysInd != 0) {
		  TmpCyln = (unsigned int)pOEMpr->EndCln | (((unsigned int)pOEMpr->EndSct << 2)&0x0300);
		  if (TmpCyln >= LastCyln) {
		      LastCyln = TmpCyln;
		      LastHead = (unsigned char)pOEMpr->EndHd;
		  }
		}
		pOEMpr++;
	      }
	      LastHead++;
	      if (LastHead > (unsigned char)ThisDrvPms.MaxHead) {
		LastHead = 0;
		LastCyln++;
	      }
	      if (LastCyln < ThisDrvPms.MaxCyln) {

		SizePart = (long)((long)(ThisDrvPms.MaxCyln-LastCyln+1)*(long)(ThisDrvPms.MaxHead+1)*(long)ThisDrvPms.MaxSec)-(long)(LastHead*ThisDrvPms.MaxSec);

		if ((SizePart >= OEMPARTMIN)&&((pOEMpr=ShufflePart(pOEMp))
		    !=(PartitionRec *)-1)) {
		  PRINTF(UNUSEDPART,(char)i+'A');
		  pOEMpr->SysInd = 0x21;
		  pOEMpr->BootInd = 0;
		  pOEMpr->StartHd = LastHead;
		  pOEMpr->StartSct = (unsigned char)((LastCyln>>2)&0x00C0)| 1;
		  pOEMpr->StartCln = (unsigned char)LastCyln;
		  pOEMpr->EndHd = (unsigned char)ThisDrvPms.MaxHead;
		  pOEMpr->EndSct = (unsigned char)((ThisDrvPms.MaxCyln>>2)&0x00C0)| ThisDrvPms.MaxSec;
		  pOEMpr->EndCln = (unsigned char)ThisDrvPms.MaxCyln;
		  pOEMpr->StartRelSect = (long)((long)LastCyln*(long)(ThisDrvPms.MaxHead+1)*(long)ThisDrvPms.MaxSec)+(long)(LastHead*ThisDrvPms.MaxSec);
		  pOEMpr->PartSize = SizePart;
		  SetPartition(DrvNum13,PartSecBuf);
		  SetSpartFrPar(DrvNum13,pOEMpt,pOEMpr,&ThisDrvPms);
		  return(1);
		}
	      }
	    }
	  }
	}
      }
#endif

    }
    DrvArray++;
  }
  return(0);
}

/*
 *  SetOEMDOSPart - Set OEM dependant part of PartSpecFileCont for DOS partition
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
 *	RETURNS:
 *	    TRUE if partition info set in PartSpecFileCont
 *	    FALSE if error (no message printed)
 *
 */
int SetOEMDOSPart(unsigned int DrvNum, DParms *DrvParms,
		  unsigned int *FirstClus, unsigned int *ClusCnt,
		  unsigned long FirstDataSec, unsigned int MaxPartClus)
{
    INT13DrvParms ThisDrvPms;
    unsigned int DrvNum13;
    unsigned long HiddenSecs;
    unsigned long startFreeblkSec;
    unsigned long endFreeblkSec;
    unsigned long SectAdjust;
    unsigned int ClusAdjust;
    PFileOEMForm *pOEMpt;

    /* on IBM PC we only care about drives that we recognize as fixed disks */
    if (DrvParms->BytesPerSect != 512)
	return(0);
    if (!DrvNum13Set)
	return(0);
    DrvNum13 = (unsigned int)DrvNumINT13Array[DrvNum];
    if (DrvNum13 == 0x00FF)
	return(0);
    if (GetINT13Parms(DrvNum13,&ThisDrvPms) == -1)
	return(0);

    pOEMpt = (PFileOEMForm *)PartSpecFileCont.OEMField;

    pOEMpt->PVersion = OEMCURVERSION;
    pOEMpt->PType = OEMINT13TYPE;

    HiddenSecs = HidSecINT13Array[DrvNum];

    startFreeblkSec = FirstDataSec +
		      (((unsigned long)(*FirstClus)-2)*
		      (unsigned long)DrvParms->SectPerClus) +
		      HiddenSecs;

    endFreeblkSec = startFreeblkSec + ((unsigned long)(*ClusCnt) *
			(unsigned long)DrvParms->SectPerClus);
    if (startFreeblkSec % (unsigned long)ThisDrvPms.MaxSec) {
	SectAdjust = (unsigned long)ThisDrvPms.MaxSec -
		     (startFreeblkSec % (unsigned long)ThisDrvPms.MaxSec);
	ClusAdjust = (unsigned int)SectAdjust / DrvParms->SectPerClus;
	startFreeblkSec += SectAdjust;
	*FirstClus += ClusAdjust;
	*ClusCnt   -= ClusAdjust;
	PartSpecFileCont.DOSStartOffset = (SectAdjust %
				 (unsigned long)DrvParms->SectPerClus)*
				 (unsigned long)DrvParms->BytesPerSect;
    } else {
	PartSpecFileCont.DOSStartOffset = 0L;
    }
    pOEMpt->INT13DrvNum = DrvNum13;
    pOEMpt->StartCyln = (unsigned int)((startFreeblkSec /
					(unsigned long)ThisDrvPms.MaxSec) /
				       (unsigned long)(ThisDrvPms.MaxHead+1));
    pOEMpt->HeadNumStart = (unsigned int)((startFreeblkSec /
					(unsigned long)ThisDrvPms.MaxSec) %
					(unsigned long)(ThisDrvPms.MaxHead+1));
    if ((SectAdjust = endFreeblkSec % (unsigned long)ThisDrvPms.MaxSec)) {
	ClusAdjust = (unsigned int)(SectAdjust /
				    (unsigned long)DrvParms->SectPerClus);
	endFreeblkSec -= SectAdjust;
	*ClusCnt  -= ClusAdjust;
    }
    if (*ClusCnt > MaxPartClus) {
	endFreeblkSec = startFreeblkSec + ((unsigned long)(MaxPartClus) *
			    (unsigned long)DrvParms->SectPerClus);

	if ((SectAdjust = endFreeblkSec % (unsigned long)ThisDrvPms.MaxSec)) {
	    ClusAdjust = (unsigned int)(SectAdjust /
					(unsigned long)DrvParms->SectPerClus);
	    endFreeblkSec -= SectAdjust;
	    MaxPartClus  -= ClusAdjust;
	}
	if (PartSpecFileCont.DOSStartOffset)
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
    if (pOEMpt->EndCyln > (pOEMpt->StartCyln + 1))
	SectAdjust += ((unsigned long)pOEMpt->EndCyln -
		       (unsigned long)(pOEMpt->StartCyln + 1)) *
		       (unsigned long)(ThisDrvPms.MaxHead + 1);
    /*	SectAdjust is now total # of tracks in useable partition */
    SectAdjust *= (unsigned long)pOEMpt->SecPerTrk;
    SectAdjust *= (unsigned long)DrvParms->BytesPerSect;
    /*	SectAdjust is now total # of bytes in useable partition */
    PartSpecFileCont.DOSEndOffset = SectAdjust - (unsigned long)DrvParms->BytesPerSect +
			   PartSpecFileCont.DOSStartOffset;
    /* back one sector to point at last sector */

    if (pOEMpt->EndCyln <= pOEMpt->StartCyln)
	return(0);
    return(1);
}
