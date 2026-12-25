/**[f******************************************************************
 * paperfmt.h - 
 *
 * Copyright (C) 1988 Aldus Corporation.  All rights reserved.
 * Company confidential.
 *
 **f]*****************************************************************/

/*	The PAPERFORMATs are stored in a binary file that the driver
 *	accesses from the resources (HPPCL.RC).  It consists of a header
 *	that points to an array of lists and an array of paper formats.
 *	A list contains indexes to the paper types supported by one
 *	printer.  Each paper format contains the dimensions of the page
 *	and the selection string.
 *
 *	The printer strings in the resource file contain the index into
 *	the array of lists for each printer.
 */
#define PAPERID_LETTER	0x0001
#define PAPERID_LEGAL	0x0002
#define PAPERID_EXEC		0x0004
#define PAPERID_LEDGER	0x0008
#define PAPERID_A3		0x0010
#define PAPERID_A4		0x0020
#define PAPERID_B5		0x0040

#define MAXPAPERFORMAT	7

/*	This struct is duplicated in device.i */
typedef struct {
	short xPhys;				/* physical paper width */
	short yPhys;				/* physical paper height */
	short xImage;				/* image area width */
	short yImage;				/* image area height */
	short xPrintingOffset;	/* printing offset in x direction */
	short yPrintingOffset;	/* printing offset in y direction */
	BYTE select[16];			/* paper select string */
	} PAPERFORMAT;

typedef struct {
	short id;					/* paper type (letter, legal, etc) */
	short indPortPaperFormat;
	short indLandPaperFormat;
	} PAPERLISTITEM;

typedef struct {
	short len;					/* number of entries in the list */
	PAPERLISTITEM p[MAXPAPERFORMAT];
	} PAPERLIST;

typedef struct {
	short numLists;			/* number of paper list structs */
	short numFormats;			/* number of paper format structs */
	DWORD offsLists;			/* offset to array of lists */
	DWORD offsFormats;		/* offset to array of paper formats */
	} PAPERHEAD;


/*	ONLY MAKERES.C should define this symbol.
 */
#ifdef PAPER_DATA

/*	PAPERLIST
 *
 *	Each entry in this list contains the paper ids and offsets into
 *	the array of PAPERFORMATs for the corresponding portrait and
 *	landscape paper formats.
 *
 *	NOTE:  If you add an entry to the paper list, you must change the
 *	constant MAX_PAPERLIST in resource.h to reflect the number of
 *	entries.
 */
PAPERLIST PaperList[5] = {

/*	0 Standard LaserJet, LaserJet+, LaserJet 500+, Apricot, Epson,
 *	Kyocera, NEC, Okidata, QuadLaser, Tandy LP-1000, Tegra Genesis
 */
		{ 4,	PAPERID_LETTER,  0,  4,
				PAPERID_LEGAL,   1,  5,
				PAPERID_A4,      2,  6,
				PAPERID_B5,      3,  7  },

/*	1 LaserJet Series II, LaserJet IID
 */
		{ 4,	PAPERID_LETTER,  8, 12,
				PAPERID_LEGAL,   9, 13,
				PAPERID_EXEC,   10, 14,
				PAPERID_A4,     11, 15  },

/*	2 LaserJet 2000
 */
		{ 6,	PAPERID_LETTER, 16, 22,
				PAPERID_LEGAL,  17, 23,
				PAPERID_EXEC,   18, 24,
				PAPERID_LEDGER, 19, 25,
				PAPERID_A3,     20, 26,
				PAPERID_A4,     21, 27  },

/*	3 Toshiba PageLaser12
 */
		{ 5,	PAPERID_LETTER,  8, 12,
				PAPERID_LEGAL,   9, 13,
				PAPERID_EXEC,   10, 14,
				PAPERID_A4,     11, 15,
				PAPERID_B5,      3,  7  },

/*	4 Wang LDP8
 */
		{ 4,	PAPERID_LETTER,  8, 12,
				PAPERID_LEGAL,   9, 13,
				PAPERID_A3,     20, 26,
				PAPERID_A4,     11, 15  }
		};


/*	PAPER SIZES
 *
 *	xPhys, yPhys, xImage, yImage, xPrintingOffset,
 *	yPrintingOffset, select (string)
 */
PAPERFORMAT PaperFormat[28] = {

/*	LaserJet, LaserJet+, and compatibles.
 */
/*  0 P LETTER */  { 2550, 3300, 2400, 3150, 40, 64, "\033&l0o66p4d1e42F" },
/*  1 P LEGAL */   { 2550, 4200, 2400, 4030, 40, 64, "\033&l0o84p4d1e54F" },
/*  2 P A4 */      { 2480, 3508, 2325, 3337, 40, 64, "\033&l0o70p4d1e45F" },
/*  3 P B5 */      { 2151, 3036, 2000, 2850, 40, 64, "\033&l0o60p4d1e38F" },
/*  4 L LETTER */  { 3300, 2550, 3150, 2400, 93, 40, "\033&l66p1o1E"      },
/*  5 L LEGAL */   { 4200, 2550, 4080, 2400, 93, 40, "\033&l84p1o1E"      },
/*  6 L A4 */      { 3508, 2480, 3356, 2343, 93, 40, "\033&l70p1o1E"      },
/*  7 L B5 */      { 3036, 2151, 2850, 2000, 56, 40, "\033&l60p1o1E"      },

/*	LaserJet Series II, LaserJet IID, and compatibles.
 */
/*  8 P LETTER */  { 2550, 3300, 2400, 3160, 56, 75, "\033&l0o2a4d1e42F"  },
/*  9 P LEGAL */   { 2550, 4200, 2400, 4060, 56, 75, "\033&l0o3a4d1e54F"  },
/* 10 P EXEC */    { 2175, 3150, 2025, 3010, 66, 75, "\033&l0o1a4d1e40F"  },
/* 11 P A4 */      { 2480, 3508, 2340, 3375, 56, 75, "\033&l0o26a4d1e45F" },
/* 12 L LETTER */  { 3300, 2550, 3180, 2400, 56, 56, "\033&l1o2a1e48F"    },
/* 13 L LEGAL */   { 4200, 2550, 4080, 2400, 56, 56, "\033&l1o3a1e48F"    },
/* 14 L EXEC */    { 3150, 2175, 3030, 2025, 56, 56, "\033&l1o1a1e40F"    },
/* 15 L A4 */      { 3508, 2480, 3385, 2343, 56, 56, "\033&l1o26a1e46F"   },

/*	LaserJet 2000
 */
/* 16 P LETTER */  { 2550, 3300, 2435, 3206, 75, 38, "\033&l0o2a1e64F"    },
/* 17 P LEGAL */   { 2550, 4200, 2435, 4100, 75, 56, "\033&l0o3a1e82F"    },
/* 18 P EXEC */    { 2175, 3150, 2040, 3050, 75, 56, "\033&l0o1a1e61F"    },
/* 19 P LEDGER */  { 3300, 5100, 3168, 5000, 75, 56, "\033&l0o6a1e100F"   },
/* 20 P A3 */      { 3509, 4961, 3385, 4855, 75, 56, "\033&l0o27a1e97F"   },
/* 21 P A4 */      { 2480, 3508, 2340, 3410, 75, 38, "\033&l0o26a1e68F"   },
/* 22 L LETTER */  { 3300, 2550, 3180, 2456, 75, 56, "\033&l1o2a1e49F"    },
/* 23 L LEGAL */   { 4200, 2550, 4080, 2450, 56, 56, "\033&l1o3a1e49F"    },
/* 24 L EXEC */    { 3150, 2175, 3037, 2065, 56, 38, "\033&l1o1a1e41F"    },
/* 25 L LEDGER */  { 5100, 3300, 4980, 3150, 75, 56, "\033&l1o6a1e70F"    },
/* 26 L A3 */      { 4961, 3509, 4837, 3412, 56, 56, "\033&l1o27a1e68F"   },
/* 27 L A4 */      { 3508, 2480, 3375, 2381, 70, 47, "\033&l1o26a1e47F"   }
		};
#endif


#if 0
/*  8 P LETTER */  { 2550, 3300, 2400, 3140, 56,100, "\033&l0o2a2e62F"    },
/*  9 P LEGAL */   { 2550, 4200, 2400, 4040, 56,100, "\033&l0o3a2e80F"    },
/* 10 P EXEC */    { 2175, 3150, 2025, 2990, 56,100, "\033&l0o1a2e59F"    },
/* 11 P A4 */      { 2480, 3508, 2339, 3356, 56,100, "\033&l0o26a2e67F"   },
#endif
#if 0
/*	Portrait
 */
/*  0 LETTER */	{ 2550, 3300, 2368, 3072, 59,  89,  "\033&l0o2E" },
/*  1 LETTER */	{ 2550, 3300, 2368, 3072, 59,  89,  "\033&l2a0o2E" },
/*  2 LEGAL */		{ 2550, 4200, 2368, 4096, 22,  143, "\033&l84p0o3E" },
/*  3 LEGAL */		{ 2550, 4200, 2368, 4096, 50,  133, "\033&l3a0o3E"},
/*  4 EXEC */		{ 2175, 3150, 2048, 2816, 63,  167, "\033&l1a0o3E" },
/*  5 LEDGER */	{ 3300, 5100, 3264, 4864, 18,  118, "\033&l6a0o3E" },
/*  6 A3 */			{ 3509, 4961, 3456, 4864, 26,  48,  "\033&l27a0o3E" },
/*  7 A4 */			{ 2480, 3508, 2304, 3328, 54,  90,  "\033&l70p0o2E" },
/*  8 A4 */			{ 2480, 3508, 2304, 3328, 54,  90,  "\033&l26a0o2E" },
/*  9 B5 */			{ 2080, 2953, 2048, 2816, 16,  68,  "\033&l60p0o2E" },

/*	Landscape
 */
/* 10 LETTER */	{ 3300, 2550, 3072, 2368, 58,  59,  "\033&l1o1E" },
/* 11 LETTER */	{ 3300, 2550, 3072, 2368, 58,  59,  "\033&l2a1o1E" },
/* 12 LEGAL */		{ 4200, 2550, 4096, 2368, 59,  50,  "\033&l84p1o1E" },
/* 13 LEGAL */		{ 4200, 2550, 4096, 2368, 78,  59,  "\033&l3a1o1E" },
/* 14 EXEC */		{ 3150, 2175, 2816, 2048, 167, 63,  "\033&l1a1o2E" },
/* 15 LEDGER */	{ 5100, 3300, 4864, 3264, 118, 18,  "\033&l6a1o2E" },
/* 16 A3 */			{ 4961, 3509, 4864, 3456, 48,  26,  "\033&l27a1o2E" },
/* 17 A4 */			{ 3508, 2480, 3328, 2304, 62,  35,  "\033&l70p1o1E" },
/* 18 A4 */			{ 3508, 2480, 3328, 2304, 62,  54,  "\033&l26a1o1E" },
/* 19 B5 */			{ 2953, 2080, 2816, 2048, 68,  16,  "\033&l60p1o1E" }
#endif
