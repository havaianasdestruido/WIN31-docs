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

#define OEM_INFO_MAX		128
#define WFP_MAX 		128
#define FREEMIN 		1024L*1024L*2L
#define TMPMINSIZE		1024L*512L
#define PARTMIN 		1024L*1024L
#define PARTMINMARGINAL 	1024L*1024L*8L
#define INIT_OVER_COMMIT	4

/*
 * Start at cluster 4 to avoid any problems with
 * DOS 4 doing a SYS command and moving the clusters
 * around.
 */
#define START_CLUST		4

/*
 * MAX number of tasks we allow to be running without whining.
 */
#define MAX_TASKS   2  /* Shell and control panel. */

/*
 * This is the aproximate size of the WIN386 fixed kernel
 */
#define WIN386VMMSIZE		200

#define DOSPARTFILENM	"X:\\386SPART.PAR"
#define TMPPARTFILENM	"X:\\WIN386.SWP"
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
    unsigned char PFileName[WFP_MAX];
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
 * Routines in spoemc.c
 */
extern int near 	    SearchOEMPart(void);
extern int near 	    SetOEMDOSPart(PFileForm far *,unsigned int,
					  DParms far *,unsigned int far *,
					  unsigned int far *,unsigned long,
					  unsigned int);
/*
 * Assembler routines in sp.asm
 */
extern void near	    FlushDOS(void);
extern char near	    IsPartDrv(int,int);
extern void near	    GetVolumeLabel(int,char far *);
extern int near 	    GetDrvParms(int,DParms far *);
extern unsigned long near   GetDiskFreeBytes(int);
extern unsigned long near   ReadFAT(int,unsigned char huge *, DParms far *);
extern unsigned int near    CheckW386(void);
extern int near 	    WriteFAT(int,unsigned char huge *,DParms far *);
extern int near 	    FixPartFile(unsigned int,char far *,DParms far *,
					unsigned int, unsigned long);
extern int near 	    GetPartFileClus(unsigned int,char far *,
					    DParms far *,unsigned int far *);

extern unsigned long near   SetMaxMMGRBytes(void);
extern int near 	    SetAttrib(unsigned char far *,unsigned int);
extern unsigned int near    GetAttrib(unsigned char far *);
extern int near 	    unlink(unsigned char far *);
extern int near 	    commit(int);
extern int near 	    GetPageFileInfo(unsigned char far *,
					    unsigned char far *,
					    unsigned long far *,
					    unsigned long far *,
					    int far *,int far *,int far *,
					    int far *,int far *);
extern unsigned long near   GetPageFileCurTmpSz(void);
extern void near	    ChangePageFileInfo(void);
#ifndef WINAPP
extern	void near InitDOSSpart(void);
#endif


/*
 * Assembler routines in spoem.asm
 */
extern unsigned int near    GetINT13Parms(unsigned int,INT13DrvParms far *);
extern void near	    SetINT13DriveArray(unsigned int,char far *,
					       unsigned char far *,
					       unsigned long far *);
extern int near 	    LockMeDown(unsigned int);
extern void near	    UnLockMeDown(unsigned int);

/*
 * Assembler routines in partchk.asm
 */
extern int near 	    AnyRiskyPartitions(void);

#if defined(WINAPP) && defined(DEBUG)
extern void far cdecl DebugF(char *, ...);
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif

