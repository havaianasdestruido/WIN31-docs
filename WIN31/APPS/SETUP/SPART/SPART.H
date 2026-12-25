/*
 * Structure of the spart.par file
 */

/*
 * WARNING WARNING DANGER DANGER!!!!!!!!!!!!!!!!!!!!!!!
 *
 *	THIS FILE MUST AGREE WITH SPART.INC WHICH IS IN THE
 *	PAGESWAP PROJECT OF WIN386. DO NOT CHANGE ONE WITHOUT
 *	CHANGING THE OTHER!!!
 *
 */

#include "spoem.h"
#include "genioctl.h"

void PRINTF(LPSTR, ...);

extern char szSpart[];


#define OEM_INFO_MAX		128
#define WFP_MAX 		128
#define FREEMIN 		1024L*1024L*2L
#define PARTMIN 		1024L*1024L
#define PARTMINMARGINAL 	1024L*1024L*8L
#define PARTMAX 		1024L*1024L*32L
#define INIT_OVER_COMMIT	4
/*
 * This is the aproximate size of the WIN386 fixed kernel
 */
#define WIN386VMMSIZE		200

#define DOSPARTFILENM	"X:\\386SPART.PAR"
#define DOSPARTDIRNM	"386SPARTPAR"

#define SPARTNAME	"\\spart.par"

#define PARTCURVERSION	0x0300L

typedef struct {
    unsigned long PFileVersion; 	/* Version of partition file */
    /*
     * The following two fields are provided so that the location of the
     *	  swap partition can be verified via reads and writes through DOS.
     *
     *	if PFileForm.PFileName[0] != 0
     *	  DOS Open PFileForm.PFileName
     *	      if open fails, swap partition file is corrupted
     *	  Write Random Pattern Using DOS, 512 bytes at PFileForm.DOSEndOffset
     *	      if write fails or returns differnt count written,
     *		 swap partition file is corrupted
     *	  Write Random Pattern Using DOS, 512 bytes at PFileForm.DOSStartOffset
     *	      if write fails or returns differnt count written,
     *		 swap partition file is corrupted
     *
     *	  Read using direct DISK call (INT 13, etc.) at location that should
     *	      correspond to DOSStartOffset (first sector of partition) based
     *	      on partition info in OEMField.
     *		  Verify that pattern matches. If Not,
     *		  swap partition file is corrupted.
     *
     *	  Read using direct DISK call (INT 13, etc.) at location that should
     *	      correspond to DOSEndOffset (last sector of partition) based
     *	      on partition info in OEMField.
     *		  Verify that pattern matches. If Not,
     *		  Swap partition file is corrupted.
     *
     * NOTE: The pattern needs to be random (use a date/time seed) because
     *	    the contents of the swap partition may be randomly left from the
     *	    the last time the verification of the partition was performed.
     */

    unsigned long DOSStartOffset;	/* if PFileForm.PFileName is not NUL */
					/*  this is the offset in that file */
					/*  of the start sector of the partition */
    unsigned long DOSEndOffset; 	/* if PFileForm.PFileName is not NUL */
					/*  this is the offset in that file */
					/*  of the end sector of the partition */
    char PFileName[WFP_MAX];
    unsigned char OEMField[OEM_INFO_MAX];
} PFileForm;

typedef struct {
	unsigned int  FreeClus;
	unsigned int  TotalClus;
	unsigned int  BytesPerSect;
	unsigned int  SectPerClus;
	unsigned long RootDirSect;
	unsigned int  RootDirSize;
	unsigned long FreeBytes;
	unsigned int  SectPerFat;
} DParms;



/*
 * Routines in spoemc.c or spoem.asm
 */
extern int	ClearOEMPart(void);
extern int	SearchOEMPart(char *);
extern int	SetOEMDOSPart(unsigned int,DParms *,unsigned int *,
			      unsigned int *,unsigned long,unsigned int);

/*
 * Assembler routines in sp.asm
 */
extern char		IsPartDrv(int);
extern int		GetDrvParms(int,DParms far *);
extern unsigned long	ReadFAT(int,unsigned char huge *, DParms far *);
extern unsigned int	CheckW386(void);
extern int		WriteFAT(int,unsigned char huge *,DParms far *);
extern int		FixPartFile(unsigned int, char far *, DParms far *, unsigned int, unsigned long);
extern unsigned long	SetMaxMMGRBytes(void);


/*
 * Assembler routines in spoem.asm
 */
extern unsigned int   GetINT13Parms(unsigned int, INT13DrvParms far *);
extern unsigned int   GetDOSSector(unsigned int,unsigned long,unsigned int,unsigned char far *);
extern unsigned int   GetPartition(unsigned int,unsigned char far *);
extern unsigned int   SetPartition(unsigned int,unsigned char far *);
extern unsigned int   GetIOCTLDrvParms(unsigned int,A_deviceParameters far *);
extern PartitionRec * ShufflePart(HFPartition far *);
extern void	      SetINT13DriveArray(unsigned int,char far *,
					 unsigned char far *,
					 unsigned long far *);

/*
 * Assembler routines in partchk.asm
 */
extern int AnyRiskyPartitions(void);

