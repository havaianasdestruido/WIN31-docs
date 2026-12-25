/*
 * Structure of the OEM part of spart.par file
 */

/****
* #define OEM_INFO_MAX 128
* #define WFP_MAX      128
* #define FREEMIN      1024L*1024L*2L
* #define PARTMIN      1024L*1024L
*
* typedef struct {
*	  char PFileName[WFP_MAX];
*	  unsigned char OEMField[OEM_INFO_MAX];
* } PFileForm;
****/

/*
 * WARNING WARNING DANGER DANGER!!!!!!!!!!!!!!!!!!!!!!!
 *
 *	THIS FILE MUST AGREE WITH SPOEM.INC WHICH IS IN THE
 *	PAGESWAP PROJECT OF WIN386. DO NOT CHANGE ONE WITHOUT
 *	CHANGING THE OTHER!!!!!!
 *
 */

#define OEMPARTMIN	(PARTMIN)/512L
#define OEMCURVERSION	0x0300
#define OEMINT13TYPE	1

typedef struct {
	unsigned int  PVersion; 	/* Version of OEM part */
	unsigned int  PType;		/* Type of OEM part */
					/*    1 == INT 13 drive type */
	unsigned int  StartCyln;	/* The first partition cylinder */
	unsigned int  EndCyln;		/* The last partition cylinder */
	unsigned int  HeadNumStart;	/* Heads >= this on StartCyln are in partition */
	unsigned int  HeadNumEnd;	/* Heads <= this on EndCyln are in partition */
	unsigned int  INT13DrvNum;	/* INT 13 DL value of drive */
	unsigned int  NumHeads; 	/* total # heads */
	unsigned int  SecPerTrk;	/* sec/trk */
} PFileOEMForm;

typedef struct {
	unsigned int MaxHead;		/* Max useable head # */
	unsigned int MaxSec;		/* sec/trk */
	unsigned int MaxCyln;		/* # Cylinders */
} INT13DrvParms;

typedef struct {
	unsigned char JmpInstr[3];
	unsigned char OEMNameVer[8];
	unsigned int  Bpersec;
	unsigned char Secpalloc;
	unsigned int  Reserved;
	unsigned char NumFAT;
	unsigned int  NumRoot;
	unsigned int  Tsec;
	unsigned char Media;
	unsigned int  SecpFAT;
	unsigned int  SecpTrack;
	unsigned int  Nheads;
	unsigned int  Hidden;
} BootSector;

typedef struct {
	unsigned char JmpInstrBig[3];
	unsigned char OEMNameVerBig[8];
	unsigned int  BpersecBig;
	unsigned char SecpallocBig;
	unsigned int  ReservedBig;
	unsigned char NumFATBig;
	unsigned int  NumRootBig;
	unsigned int  TsecOld;		/* this is 0 indicating BIG */
	unsigned char MediaBig;
	unsigned int  SecpFATBig;
	unsigned int  SecpTrackBig;
	unsigned int  NheadsBig;
	unsigned long HiddenBig;
	unsigned long TsecBig;
} BootSectorBig;

typedef struct {
	unsigned char BootInd;
	unsigned char StartHd;
	unsigned char StartSct;
	unsigned char StartCln;
	unsigned char SysInd;
	unsigned char EndHd;
	unsigned char EndSct;
	unsigned char EndCln;
	unsigned long StartRelSect;
	unsigned long PartSize;
} PartitionRec;

typedef struct {
	unsigned char BootPad[446];
	PartitionRec Partition1;
	PartitionRec Partition2;
	PartitionRec Partition3;
	PartitionRec Partition4;
	unsigned int PSig;
} HFPartition;
