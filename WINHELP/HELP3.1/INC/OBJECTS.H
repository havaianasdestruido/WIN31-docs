/*-------------------------------------------------------------------------
| Objects.h                                                               |
| Copyright (C) 1989 Microsoft Corporation                                |
|                                                                         |
| mattb 4/19/89                                                           |
|-------------------------------------------------------------------------|
| This file contains definitions associated with the layout objects used  |
| in help.                                                                |
-------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------
| Objects fall in two ranges:  Uncounted objects and counted objects.     |
| For uncounted objects, the count of object regions is contained in a    |
| fixed array, or calculated on the fly.  (see frconv.c)                  |
-------------------------------------------------------------------------*/
#define bTypeParaGroup  1     /* Object type indicating paragraph group */
#define bTypeTopic      2     /* Object type indicating topic break */
#define bTypeBitmap     3     /* Bitmap */
#define bTypeSbys       4     /* Side-by-side paragraphs */
#define bTypeWindow     5     /* Windows */
#define bTypeMarker     6     /* Generic inter-layout marker */
#define MAX_UNCOUNTED_OBJ_TYPE 16   /* Unused numbers are reserved for future
                                       use.  While uncounted objects can
                                       actually go up to 31, going past 15 will
                                       break the file format.                 */

#define bTypeParaGroupCounted  32   /* Object type indicating paragraph group */
#define bTypeTopicCounted      33   /* Object type indicating topic break */
#define bTypeBitmapCounted     34   /* Bitmap */
#define bTypeSbysCounted       35   /* Side-by-side paragraphs */
#define bTypeWindowCounted     36   /* Windows */
#define MAX_OBJ_TYPE           36


#define bMagicMBHD  0x11
#define bMagicMFCP  0x22
#define bMagicMOBJ  0x33
#define bMagicMTOP  0x44
#define bMagicMOPG  0x55
#define bMagicMBMR  0x66
#define bMagicMBHS  0x77
#define bMagicMSBS  0x88
#define bMagicMCOL  0x99

#define cxTabsMax       32        /* Maximum number of tabs in MOPG */

#define cbBLOCK_SIZE 4096         /* Size of the block in the topic   */
                                  /*   file.                          */
#define cbBLOCK_SIZE_30 2048      /* block size for a help 3.0 topic  */

#define cbMAX_BLOCK_SIZE (1<<14)  // max size of 2k block after decompress
#define shrFclToBlknum   11       // offset to blknum transform, used in hc

#define bHotspotInvisible   0
#define bHotspotVisible     1


/* MBHD- Memory resident block header structure */
typedef struct mbhd
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  VA vaFCPPrev;
  VA vaFCPNext;
  VA vaFCPTopic;
  } MBHD, FAR *QMBHD;


/* MFCP- Memory resident FCP header structure */
typedef struct mfcp
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  long lcbSizeCompressed;   /* Size of whole FC when compressed */
  long lcbSizeText;         /* Size of uncompressed text (not FC) */
  VA vaPrevFc;              /* File address to previous FC */
  VA vaNextFc;              /* File address to next FC */
  ULONG ichText;            /* Memory image offset to text */
  } MFCP, FAR *QMFCP;


/* MOBJ- Memory resident generic object header */
typedef struct mobj
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  BYTE bType;
  LONG lcbSize;
  WORD wObjInfo;
  } MOBJ, FAR *QMOBJ;


/* MTOP- Memory resident topic object structure */
  typedef struct mtopent
    {
#ifdef MAGIC
    BYTE bMagic;
#endif /* MAGIC */
    union
      {
      ITO ito;                      /* for Help 3.0 files                 */
      ADDR addr;                    /* Physical address                   */
      } prev;
    union
      {
      ITO ito;                      /* for Help 3.0 files                 */
      ADDR addr;                    /* Physical address                   */
      } next;

    LONG lTopicNo;

    VA  vaNSR;          // non scrollable region, if any, vaNil if none.
    VA  vaSR;           // scrollable region, if any, vaNil if none.
    VA  vaNextSeqTopic; // next sequential topic, for scrollbar calc.
                        // For Help 3.0 files this will not be correct in
                        // the case that there is padding between the MTOP
                        // and the end of a block.

    } MTOP, FAR *QMTOP;


/* MFTP- Disk resident topic object structure */
  typedef struct mftpent
    {
    unsigned fMoreFlags:1;
    unsigned fNextPrev:1;
    unsigned fTopicNo:1;
    unsigned fHasNSR:1;
    unsigned fHasSR:1;            // actually, all 3.5 guys have this.
    unsigned fHasNextSeqTopic:1;  // actually, all 3.5 guys have this.
    unsigned fUnused:10;
    } MFTP, FAR * QMFTP;


#ifdef DEADCODE
  typedef struct mtopent
    {
  #ifdef MAGIC
    BYTE bMagic;
  #endif /* MAGIC */
    long lichPrevTopic;
    long lichNextTopic;
    BYTE cbSize;
    char rgchName[64];
    } MTOP, FAR *QMTOP;
#endif

/* MPFG- Disk resident paragraph flag information */
/* REVIEW: we want a union here */
typedef struct mpfg
  {
  unsigned fStyle:1;
  struct
    {
    unsigned fMoreFlags:1;
    unsigned fSpaceOver:1;
    unsigned fSpaceUnder:1;
    unsigned fLineSpacing:1;
    unsigned fLeftIndent:1;
    unsigned fRightIndent:1;
    unsigned fFirstIndent:1;
    unsigned fTabSpacing:1;
    unsigned fBoxed:1;
    unsigned fTabs:1;
    unsigned wJustify:2;
    unsigned fSingleLine:1;
    unsigned wUnused:2;
    } rgf;
  } MPFG, FAR *QMPFG;


/* MBOX- Memory/disk resident paragraph frame record */
typedef struct mbox
  {
  unsigned fFullBox:1;
  unsigned fTopLine:1;
  unsigned fLeftLine:1;
  unsigned fBottomLine:1;
  unsigned fRightLine:1;
  unsigned wLineType:3;
  BYTE bUnused;
  } MBOX, FAR *QMBOX;


/* TAB: Tab data structure */
typedef struct tab
  {
  INT x;
  INT wType;
  } TAB, FAR *QTAB;


/* MOPG- Memory resident paragraph group object structure */
typedef struct mopg
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  long libText;
  INT fStyle;
  INT wStyle;
  INT fMoreFlags;
  INT fBoxed;
  INT wJustify;
  INT fSingleLine;
  INT wUnused;
  long lMoreFlags;
  INT ySpaceOver;
  INT ySpaceUnder;
  INT yLineSpacing;
  INT xLeftIndent;
  INT xRightIndent;
  INT xFirstIndent;
  INT xTabSpacing;
  MBOX mbox;
  INT cTabs;
  TAB rgtab[cxTabsMax];
  } MOPG, FAR *QMOPG;


/* MBMR- Memory/disk resident bitmap record (layout component) */
typedef struct mbmr
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  BYTE bVersion;
  INT dxSize;
  INT dySize;
  INT wColor;
  INT cHotspots;
  LONG lcbData;
  } MBMR, FAR *QMBMR;


/* MBHS- Memory / disk resident bitmap hotspot record */
typedef struct mbhs
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  BYTE bType;
  BYTE bAttributes;
  BYTE bFutureRegionType;
  INT xPos;
  INT yPos;
  INT dxSize;
  INT dySize;
  long lBinding;
  } MBHS, FAR *QMBHS;


/* MSBS- Memory/disk resident side by side paragraph group object structure */
typedef struct msbs
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  BYTE bcCol;
  BYTE fAbsolute;
  } MSBS, FAR *QMSBS;


/* MCOL- Memory/disk resident column structure */
typedef struct mcol
  {
#ifdef MAGIC
  BYTE bMagic;
#endif /* MAGIC */
  unsigned xWidthColumn;
  unsigned xWidthSpace;
  } MCOL, FAR *QMCOL;

/* MWIN- Memory/disk resident embedded window object structure */
typedef struct mwin
  {
// Magic byte omitted
  WORD  wStyle;
  INT  dx;
  INT  dy;
  char szData[1];
  } MWIN, FAR *QMWIN;


#define chCommand       0x00  /* Indicates a parallel command in text */

#define bWordFormat     0x80  /* Followed by 16 bit text format number */
#define bNewLine        0x81  /* Newline */
#define bNewPara        0x82  /* New paragraph */
#define bTab            0x83  /* Left-aligned tab */
//#define bSoundHotspot   0x84  /* Sound hotspot (followed by sz) */
#define bBlankLine      0x85  /* Followed by 16 bit skip count */
#define bInlineObject   0x86  /* Followed by inline layout object */
#define bWrapObjLeft    0x87  /* Left- aligned wrapping object */
#define bWrapObjRight   0x88  /* Right-aligned wrapping object */
#define bEndHotspot     0x89  /* End of a hotspot */
/*
 * A "coldspot" is understood by the runtime but not added
 * to the hotspot list, since it is not a hotspot.  This is used
 * to create searchable regions in metafiles and bitmaps.  Coldspots are
 * always invisible, and currently not inserted into the command table.
 */
#define bColdspot       0x8A


/*
  Hotspot Commands

  Hotspot commands have first nibble of E or C.

  E - normal hotspot
  C - macro

  Bits in the second nibble have the following meaning:

      (set)     (clear)
  8 - long      short
  4 - invisible visible
  2 - ITO       HASH
  1 - jump      note

  Long hotspots are followed by a word count prefixed block of binding
  data.  The count does not include the command byte or the count word.

  Short hotspots are followed by four bytes of binding data.

  ** Note that some of the combinations of bits are meaningless.
*/

#define fHSMask           0xD0
#define fHS               0xC0
#define fHSNorm           0x20
#define fHSLong           0x08
#define fHSInv            0x04
#define fHSHash           0x02
#define fHSJump           0x01

#define FHotspot(          b ) (((b) &  fHSMask         ) ==  fHS         )
#define FNormalHotspot(    b ) (((b) & (fHSMask|fHSNorm)) == (fHS|fHSNorm))
#define FLongHotspot(      b ) (((b) & (fHSMask|fHSLong)) == (fHS|fHSLong))
#define FInvisibleHotspot( b ) (((b) & (fHSMask|fHSInv )) == (fHS|fHSInv ))
#define FHashHotspot(      b ) (((b) & (fHSMask|fHSNorm|fHSHash)) == (fHS|fHSNorm|fHSHash))
#define FJumpHotspot(      b ) (((b) & (fHSMask|fHSNorm|fHSJump)) == (fHS|fHSNorm|fHSJump))

#define FMacroHotspot(     b ) (((b) & (fHSMask|fHSNorm)) == fHS)
#define FShortHotspot(     b ) (((b) & (fHSMask|fHSLong)) == fHS)
#define FVisibleHotspot(   b ) (((b) & (fHSMask|fHSInv )) == fHS)
#define FItoHotspot(       b ) (((b) & (fHSMask|fHSNorm|fHSHash)) == (fHS|fHSNorm))
#define FNoteHotspot(      b ) (((b) & (fHSMask|fHSNorm|fHSJump)) == (fHS|fHSNorm))

#define bLongMacro        (fHS        |fHSLong                       )
//
//
//
#define bLongMacroInv     (fHS        |fHSLong|fHSInv                )
//
//
//
#define bShortItoNote     (fHS|fHSNorm                               )
#define bShortItoJump     (fHS|fHSNorm                       |fHSJump)
#define bShortHashNote    (fHS|fHSNorm               |fHSHash        )
#define bShortHashJump    (fHS|fHSNorm               |fHSHash|fHSJump)
//                        (fHS|fHSNorm        |fHSInv                )
//                        (fHS|fHSNorm        |fHSInv        |fHSJump)
#define bShortInvHashJump (fHS|fHSNorm        |fHSInv|fHSHash|fHSJump)
#define bShortInvHashNote (fHS|fHSNorm        |fHSInv|fHSHash        )
//                        (fHS|fHSNorm|fHSLong                       )
//                        (fHS|fHSNorm|fHSLong               |fHSJump)
#define bLongHashNote     (fHS|fHSNorm|fHSLong       |fHSHash        )
#define bLongHashJump     (fHS|fHSNorm|fHSLong       |fHSHash|fHSJump)
//                        (fHS|fHSNorm|fHSLong|fHSInv                )
//                        (fHS|fHSNorm|fHSLong|fHSInv        |fHSJump)
#define bLongInvHashNote  (fHS|fHSNorm|fHSLong|fHSInv|fHSHash        )
#define bLongInvHashJump  (fHS|fHSNorm|fHSLong|fHSInv|fHSHash|fHSJump)

#define bEnd            0xFF  /* End of text */


/* Paragraph justification properties */
#define wJustifyMost    2
#define wJustifyLeft    0
#define wJustifyRight   1
#define wJustifyCenter  2

/* Paragraph box line types */
#define wBoxLineMost    4
#define wBoxLineNormal  0
#define wBoxLineThick   1
#define wBoxLineDouble  2
#define wBoxLineShadow  3
#define wBoxLineDotted  4

/* Tab types */
#define wTabTypeMost    3
#define wTabTypeLeft    0
#define wTabTypeRight   1
#define wTabTypeCenter  2
#define wTabTypeDecimal 3

/* Used for various things */
#define ldibNil         -1

/* End of a side by side paragraph list */
#define cColumnMax      32
#define iColumnNil      -1
