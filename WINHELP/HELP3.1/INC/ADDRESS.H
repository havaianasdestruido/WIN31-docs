/*----------------------------------------------------------------------------+
 | Public Logical Address API                                                 |
 +----------------------------------------------------------------------------*/

typedef DWORD     OBJRG;
typedef OBJRG FAR *QOBJRG;
#define objrgNil  (OBJRG) -1

typedef DWORD    COBJRG;
typedef COBJRG FAR *QCOBJRG;
#define cobjrgNil (COBJRG) -1

/* Bitfield sizes for physical addresses */
#define cbitsBlknum              17
#define cbitsObjoff              15

typedef struct pa
  {
  unsigned long objoff:cbitsObjoff;
  unsigned long blknum:cbitsBlknum;
  } PA, FAR * QPA;

#define SetInvalidPA(pa)   {(pa).blknum = (DWORD)(-1); (pa).objoff = (DWORD)(-1);}
#define FIsInvalidPA(pa)   ((pa).blknum == (DWORD)(-1) && (pa).objoff == (DWORD)(-1))
#define OBJRGFromPA(pa, cobjrgP) ((pa).objoff - cobjrgP)
#define FSamePA(pa1, pa2)  (*(DWORD *)&(pa1) == *(DWORD *)&(pa2))

/* Address cookie for modules which store uncompressed LAs */
typedef struct mla
  {
  VA      va;
  OBJRG   objrg;
  } MLA, FAR * QMLA;

/* Macros to manipulate MLAs */
#define VAFromQMLA(qmla) ((qmla)->va)
#define OBJRGFromQMLA(qmla) ((qmla)->objrg)
#define SetVAInQMLA(qmla, x)    {(qmla)->va = (x);}
#define SetOBJRGInQMLA(qmla, x)  {(qmla)->objrg = (x);}
#define SetNilQMLA(qmla)   {(qmla)->va.dword = vaNil; (qmla)->objrg = objrgNil;}
#define FIsNilQMLA(qmla)   ((qmla)->va.dword == vaNil && (qmla)->objrg == objrgNil)
#define LCmpQMLA(qmla1, qmla2) \
                ( (LONG)((qmla1)->va.dword - (qmla2)->va.dword) \
                 ? (LONG)((qmla1)->va.dword - (qmla2)->va.dword) \
                          : (LONG)((qmla1)->objrg - (qmla2)->objrg) )


/* The fields of the MLA are nil if the LA is unresolved. */
typedef struct la
  {
#ifdef DEBUG
  WORD  wMagic;
#endif
  WORD  wVersion;
  BOOL  fSearchMatch;
  PA    pa;
  MLA   mla;
  } LA, FAR *QLA;

#define MakeSearchMatchQLA(qla)  ((qla)->fSearchMatch = fTrue)
#define FSearchMatchQLA(qla)     ((qla)->fSearchMatch)
#define SetQLA( qla, x, y ) { ((qla)->mla.va) = (x); \
 ((qla)->mla.objrg) = (y); }
#define PAFromQLA(qla)   ((qla)->pa)


VA     FAR PASCAL VAFromQLA(QLA, QDE);

// Help 3.0 structure to Help 3.5 structure (using VAs) translation:
VOID FAR PASCAL TranslateMBHD( QV qvDst, QV qvSrc, WORD wVersion );
VOID FAR PASCAL TranslateMFCP( QV qvDst, QV qvSrc, VA va, WORD wVersion );
VOID FAR PASCAL FixUpBlock (QV, QV, WORD);

OBJRG FAR PASCAL OBJRGFromQLA(QLA, QDE);
RC FAR PASCAL RcReadFileQLA(QLA, HF, WORD);
RC FAR PASCAL RcWriteFileQLA(QLA, HF, HF);
INT FAR PASCAL CbReadMemQLA(QLA, QB, WORD);
INT FAR PASCAL CbWriteMemQLA(QLA, QB, QDE);
RC  FAR PASCAL RcCreateQLA(QLA, VA, OBJRG, QDE);

/* REVIEW: The following is NOT an API call and should perhaps
 * be moved from address.c to fcsuppor.c or somesuch
 */
RC FAR PASCAL RcScanBlockVA(GH, ULONG, QV, VA, OBJRG, QUL, WORD);

#define CbSizeQLA(qla)  sizeof(PA)

/* Misc functions */
extern LONG CchLenQch(QCH qch, LONG cch);
extern void TruncateBuffQch( QCH qch );
extern void ResetLayout(QDE qde);
extern BOOL FIsLegalJump(WORD w);
extern void ResetTopicCache(QDE qde, QV qv);
extern void VerifyQLA(QLA qla);
