/**************************************************************************
 *  SOL.H
 *
 *      Main include file for solitaire
 *
 **************************************************************************/

#ifdef WIN
#include <windows.h>
#endif
#include <memory.h>

/* ----- General equates ----- */
#define fTrue           1
#define fFalse          0
#define cdNil           0x3c
#define cIDFACEDOWN     (IDFACEDOWNLAST-IDFACEDOWNFIRST+1)
#define icolNil         -1
#define icrdNil         0x1fff
#define icrdEmpty       0x1ffe
#define icrdToEnd       0x1ffd
#define ccrdToEnd       -2
#define icrdEnd         0x1ffc
#define bitFZip         0x2000
#define icrdMask        0x1fff
#define CLOADMAX        5
#define FACEUP          0
#define FACEDOWN        1
#define HILITE          2
#define GHOST           3
#define REMOVE          4
#define INVISIBLEGHOST  5
#define DECKX           6
#define DECKO           7
#define icrdUndoMax     52
#define drwInit         1
#define drwDrawCard     2
#define drwClose        3
#define BFT_BITMAP      0x4d42   /* 'BM' */
#define icrdDeckMax     52
#define icrdDiscardMax  (icrdDeckMax-(1+2+3+4+5+6+7))
#define icrdFoundMax    13
#define icrdTabMax      19
#ifdef DEBUG
#define szVer           "Version 3.1i"
#else
#define szVer           "Version 3.1"
#endif

/* ----- Command IDs ----- */
#define IDACLUBS        1
#define ID2CLUBS        2
#define ID3CLUBS        3
#define ID4CLUBS        4
#define ID5CLUBS        5
#define ID6CLUBS        6
#define ID7CLUBS        7
#define ID8CLUBS        8
#define ID9CLUBS        9
#define IDTCLUBS        10
#define IDJCLUBS        11
#define IDQCLUBS        12
#define IDKCLUBS        13
#define IDADIAMONDS     14
#define ID2DIAMONDS     15
#define ID3DIAMONDS     16
#define ID4DIAMONDS     17
#define ID5DIAMONDS     18
#define ID6DIAMONDS     19
#define ID7DIAMONDS     20
#define ID8DIAMONDS     21
#define ID9DIAMONDS     22
#define IDTDIAMONDS     23
#define IDJDIAMONDS     24
#define IDQDIAMONDS     25
#define IDKDIAMONDS     26
#define IDAHEARTS       27
#define ID2HEARTS       28
#define ID3HEARTS       29
#define ID4HEARTS       30
#define ID5HEARTS       31
#define ID6HEARTS       32
#define ID7HEARTS       33
#define ID8HEARTS       34
#define ID9HEARTS       35
#define IDTHEARTS       36
#define IDJHEARTS       37
#define IDQHEARTS       38
#define IDKHEARTS       39
#define IDASPADES       40
#define ID2SPADES       41
#define ID3SPADES       42
#define ID4SPADES       43
#define ID5SPADES       44
#define ID6SPADES       45
#define ID7SPADES       46
#define ID8SPADES       47
#define ID9SPADES       48
#define IDTSPADES       49
#define IDJSPADES       50
#define IDQSPADES       51
#define IDKSPADES       52
#define IDGHOST         53
#define IDFACEDOWN1     54
#define IDFACEDOWN2     55
#define IDFACEDOWN3     56
#define IDFACEDOWN4     57
#define IDFACEDOWN5     58
#define IDFACEDOWN6     59
#define IDFACEDOWN7     60
#define IDFACEDOWN8     61
#define IDFACEDOWN9     62
#define IDFACEDOWN10    63
#define IDFACEDOWN11    64
#define IDFACEDOWN12    65
#define IDFACEDOWNFIRST IDFACEDOWN1
#define IDFACEDOWNLAST  IDFACEDOWN12
#define IDX             67
#define IDO             68
#define IDMAX           IDDECK

/* ----- Internal ID's for animation ----- */
#define IDASLIME1       678
#define IDASLIME2       679
#define IDAKASTL1       680
#define IDAFLIPE1       681
#define IDAFLIPE2       682
#define IDABROBOT1      683
#define IDABROBOT2      684
#define IDFRAME         999     /* Red non-face card frame */

/* ----- WriteIniFlags flags ----- */
#define wifOpts         0x01
#define wifBitmap       0x02
#define wifBack         0x04
#define wifAll          wifOpts|wifBitmap|wifBack

/* ----- Suit and card indices.  Orders of BOTH are important ----- */
#define suClub              0
#define suDiamond           1
#define suHeart             2
#define suSpade             3
#define suMax               4
#define suFirst             suClub
#define raAce               0
#define raDeuce             1
#define raTres              2
#define raFour              3
#define raFive              4
#define raSix               5
#define raSeven             6
#define raEight             7
#define raNine              8
#define raTen               9
#define raJack              10
#define raQueen             11
#define raKing              12
#define raMax               13
#define raNil               15
#define raFirst             raAce

/* ----- COL msgs ----- */
#define msgcNil             0         
#define msgcInit            1         
#define msgcEnd             2         
#define msgcClearCol        3      
#define msgcNumCards        4     
#define msgcHit             5         
#define msgcSel             6         
#define msgcEndSel          7     
#define msgcFlip            8         
#define msgcInvert          9     
#define msgcMouseUp         10    
#define msgcDblClk          11    
#define msgcRemove          12    
#define msgcInsert          13    
#define msgcMove            14        
#define msgcCopy            15        
#define msgcValidMove       16  
#define msgcValidMovePt     17  
#define msgcRender          18    
#define msgcPaint           19        
#define msgcDrawOutline     20  
#define msgcComputeCrdPos   21
#define msgcDragInvert      22  
#define msgcGetPtInCrd      23  
#define msgcValidKbdColSel  24
#define msgcValidKbdCrdSel  25
#define msgcShuffle         26
#define msgcAnimate         27
#define msgcZip             28
#define msggInit            0       
#define msggEnd             1
#define msggKeyHit          2   
#define msggMouseDown       3
#define msggMouseUp         4   
#define msggMouseMove       5
#define msggMouseDblClk     6
#define msggPaint           7       
#define msggDeal            8       
#define msggUndo            9       
#define msggSaveUndo        10  
#define msggKillUndo        11  
#define msggIsWinner        12  
#define msggWinner          13  
#define msggScore           14      
#define msggChangeScore     15
#define msggDrawStatus      16
#define msggTimer           17

#ifdef DEBUG
#define msggForceWin        18  
#endif

/* ------ Strings ------ */
#define OBJSTRINGSMAX 64

#define idsNil              0x1fff
#define idsAppIniKey         99
#define idsAppName          100
#define idsScore            101
#define idsTime             102
#define idsCardDraw         103
#define idsDealAgain        104
#define idsHelpFile         105
#define idsEndWinner        106
#define idsBonus            107
#define idsExtraInfo        108


/* ----- INI strings ----- */
#define idsBack             200
#define idsOpts             201
#define idsBitmap           202
/* DON'T internationalize iCurrency, sCurrency and intl */
#define idsiCurrency        203
#define idssCurrency        204
#define idsIntl             205

/* ----- Error strings ----- */
#define idsOOM              300
#define idsNoHelp           301
#define idsNoBitmap         302
#define idsNoFullDrag       303

/* ----- Status line strings ----- */
#define idsInitiate         1000
#define idsUndo             1001
#define idsBacks            1002
#define idsOptions          1003
#define idsExit             1004

/* ----- Debug ----- */
#ifdef DEBUG
#define idsGameNo           1005
#define idsCardMacs         1006
#define idsForceWin         1007
#define idsAssertFail       1008
#define idsMarquee          1009
#define idsScreenShots      1010
#endif

/* ----- Help menu ----- */
/* WARNING: do not change these ORG's */
#define idsHelpIndex        -1
#define idsHelpSearch       33
#define idsHelpUsing        -4
#define idsAbout            2000

/* ----- Menu ID ----- */
#define idmSol              1

/* ------ Dialog Boxes ----- */
#define iddAbout            100
#define iddBacks            101
#define iddGameNo           102
#define iddOptions          103
#define ideGameNoEdit       200

/* ----- Options ----- */
#define ideDrawOne          300
#define ideDrawThree        301
#define ideScoreStandard    302
#define ideScoreVegas       303
#define ideScoreNone        304
#define ideTimedGame        305
#define ideStatusBar        306
#define ideOutlineDrag      307
#define ideKeepScore        308
#define ideBitmap           309
#define idsStatLast         idsAbout
#define smdStandard         ideScoreStandard
#define smdVegas            ideScoreVegas
#define smdNone             ideScoreNone

/* ----- None of the rest of this need be seen by RC ----- */
#ifndef RC_INVOKED

/* ----- Change score notification codes ----- */
/* (instance specific codes should be positive) */
#define csNil               -1  /* No score change */
#define csAbs               -2  /* Change score to an absolute # */
#define csDel               -3  /* Change score by an absolute # */
#define csDelPos            -4  /* " But don't let it get negative */

/* ----- Column classes ----- */
#define tclsDeck            1
#define tclsDiscard         2
#define tclsFound           3
#define tclsTab             4


/* ----- Indexes of columns ----- */
#define icolDeck            0
#define icolDiscard         1
#define icolFoundFirst      2
#define ccolFound           4
#define icolTabFirst        6
#define ccolTab             7

/* ----- Change Score notification codes ----- */
/* WARNING: order is assumed by mpscdsco* in klond.c */
#define csKlondTime         0       /* Decrement score with time */
#define csKlondDeckFlip     1       /* Deck gone thru 1 or 3 times */
#define csKlondFound        2       /* New card on foundation */
#define csKlondTab          3       /* Card from Deck to tab */
#define csKlondTabFlip      4       /* Exposure of new foundation card */
#define csKlondFoundTab     5       /* Card from foundation to tab (- pts) */
#define csKlondDeal         6       /* Cost of a deal */
#define csKlondWin          7       /* Win bonus */
#define csKlondMax          csKlondWin + 1

/* ----- Global variable aliases ----- */
#define dxCrd       delCrd.dx
#define dyCrd       delCrd.dy
#define dxScreen    delScreen.dx
#define dyScreen    delScreen.dy

/* ----- Function aliases ----- */
#define bltb(pb1, pb2, cb) memcpy(pb2, pb1, cb)

/* ----- Macros ----- */
#define AssertHdcCur() Assert(hdcCur != NULL)
#define SuFromCd(cd) ((cd) & 0x03)
#define RaFromCd(cd) ((cd) >> 2)
#define Cd(ra, su) (((ra) << 2)| (su))
#define FSelOfGm(pgm) ((pgm)->icolSel != icolNil)
#define FHilightOfGm(pgm) ((pgm)->icolHilight != icolNil)
#define DyBmp(bmp) ((int) bmp.biHeight)
#define DxBmp(bmp) ((int) bmp.biWidth)
#define CplnBmp(bmp) 1
#define OfsBits(bgnd) (bgnd.dwOfsBits)
#define CbLine(bgnd) (bgnd.cbLine)
#define FUseBitmapBgnd() (bgnd.fUseBitmap)
#define ISDIB(bft) ((bft) == BFT_BITMAP)
#define WIDTHBYTES(i)   ((i + 31) / 32 * 4)      /* DWORD aligned */
#ifdef DEBUG
#define VSZASSERT static char *vszAssert = __FILE__;
#define Assert(f) { if (!(f)) { AssertFailed(vszAssert, __LINE__); } } 
#define SideAssert(f) { if (!(f)) { AssertFailed(vszAssert, __LINE__); } } 
#else
#define Assert(f)
#define SideAssert(f) (f)
#define VSZASSERT
#endif

/* ----- Types and structures ----- */
typedef int X;
typedef int Y;
typedef int DX;
typedef int DY;
typedef int RA;             /* Rank */
typedef int SU;             /* Suit */
typedef int CD;             /* Card */
typedef int SCO;            /* Score */
typedef int SMD;            /* Score mode */

typedef BITMAPINFOHEADER BMP;
typedef BITMAPFILEHEADER BMPHDR;

typedef struct _pt
{
    X x;
    Y y;
} PT;

typedef struct _del
{
    DX dx;
    DY dy;
} DEL;

typedef struct _rc          /* Rectangle structure */
{
    X xLeft;
    Y yTop;
    X xRight;
    Y yBot;
} RC;

typedef union
{
    struct _ini
    {
        unsigned fStatusBar   : 1;
        unsigned fTimedGame   : 1;
        unsigned fOutlineDrag : 1;
        unsigned fDrawThree   : 1;
        unsigned fSMD         : 2;
        unsigned fKeepScore   : 1;
        unsigned unused       : 8;
    } grbit;
    unsigned w;
} INI;

typedef struct _crd
{
    unsigned cd  : 15;          /* Card # (1..52) */
    unsigned fUp : 1;           /* Is this card up/down */
    PT pt;                      /* Upper-left corner of card */
} CRD;

typedef struct _colcls          /* Column class */
{
    int tcls;                   /* Class type */
    int (FAR *lpfnColProc)();
    int ccolDep;                /* # of dependent columns */
    DX dxUp;                    /* Up card offsets */
    DY dyUp;
    DX dxDn;                    /* Down card offsets */
    DY dyDn;
    int dcrdUp;                 /* Up # of cards between ofsetting  */
    int dcrdDn;                 /* Down # of cards between ofsetting */
} COLCLS;

typedef struct _move            /* Setup only while dragging */
{
    int icrdSel;                /* Current card sel */
    int ccrdSel;                /* # of cards selected */
    DEL delHit;                 /* Negative of offset from card mouse hit */
    BOOL fHdc;                  /* TRUE if hdc's are allocated  */
    DY dyCol;                   /* Height of col BUG: only drags vert cols */
    HDC hdcScreen;
    HDC hdcCol;                 /* The column */
    HBITMAP hbmColOld;          /* Original hbm in hdcCol */
    HDC hdcScreenSave;          /* Save buffer for screen */
    HBITMAP hbmScreenSaveOld;   /* Original hbm in hdcScreenSave */
    HDC hdcT;
    HBITMAP hbmT;
    int izip;
} MOVE;

typedef struct _col
{
    COLCLS *pcolcls;            /* Class of this instance */
    int (FAR *lpfnColProc)();   /* Duplicate of fn in colcls struct */
    RC rc;                      /* Bounding rectangle of this col */
    MOVE *pmove;                /* Move info, only valid while dragging */
    int icrdMac;
    int icrdMax;
    CRD rgcrd[1];
} COL;

typedef struct _udr             /* Undo record */
{
    BOOL fAvail;
    int sco;
    int irep;                   /* # of times thru the deck */
    int icol1;
    int icol2;
    COL *rgpcol[2];
} UDR;

typedef struct _gm              /* Game structure */
{
    int (FAR *lpfnGmProc)();    /* Our gameproc */
    UDR udr;                    /* Undo record */
    BOOL fDealt;                /* TRUE if cards have been dealt */
    BOOL fInput;                /* TRUE if input recieved after dealing */
    BOOL fWon;                  /* TRUE if game is won */
    int sco;
    int iqsecScore;             /* # of quarter seconds since first input */
    int dqsecScore;             /* # of quarter seconds betweeen dec score */
    int ccrdDeal;               /* # of cards to deal from deck */
    int irep;                   /* # of times thru the deck */
    PT ptMousePrev;             /* Cache of previous mouse position */
    BOOL fButtonDown;           /* TRUE if mouse button down or kbd sel */
    int icolKbd;                /* Current cursor position via kbd */
    int icrdKbd;
    int icolSel;                /* Current selection */
    int icolHilight;            /* Column currently hilighted (dragging) */
    DY   dyDragMax;             /* Maximum height of column (dragging) */
    int icolMac;
    int icolMax;
    COL *rgpcol[1];
} GM;

typedef struct _cddr            /* Card Draw structure */
{
    HDC hdc;
    int x;
    int y;
    int cd;
    int mode;
    DWORD rgbBgnd;
} CDDR;

typedef struct _bgnd
{
    PT ptOrg;
    OFSTRUCT of;
    BMP bm;
    BYTE rgRGB[64];             /* Bug: wont work with >16 color bmps */
    int cbLine;
    long dwOfsBits;
    BOOL fUseBitmap;
    DY dyBand;
    int ibndMac;
    HANDLE *rghbnd;
} BGND;

/* ----- Function prototypes ----- */

    COLCLS *PcolclsCreate(
        int tcls,
        int (FAR *lpfnColProc)(),
        DX dxUp,
        DY dyUp,
        DX dxDn,
        DY dyDn, 
        int dcrdUp,
        int dcrdDn);

    COL *PcolCreate(
        COLCLS *pcolcls,
        X xLeft,
        Y yTop,
        X xRight,
        Y yBot,
        int icrdMax);

    void SwapCards(
        CRD *pcrd1,
        CRD *pcrd2);

    BOOL FCrdRectIsect(
        CRD *pcrd,
        RC *prc);

    BOOL FRectIsect(
        RC *prc1,
        RC *prc2);

    BOOL FPtInCrd(
        CRD *pcrd,
        PT pt);

    void DrawCard(
        CRD *pcrd);

    void DrawCardPt(
        CRD *pcrd,
        PT *ppt);

    void DrawBackground(
        X xLeft,
        Y yTop,
        X xRight,
        Y yBot);

    void DrawBackExcl(
        COL *pcol,
        PT *ppt);

    void EraseScreen(void);

    void OOM();

    HDC HdcSet(
        HDC hdc,
        X xOrg,
        Y yOrg);

    BOOL FGetHdc(void);

    void ReleaseHdc(void);

    void *PAlloc(
        int cb);

    void FreeP();

    int CchString();

    char *PszCopy(
        char *pszFrom,
        char *rgchTo);

    int CchSzLen(
        char *sz);

    int CchLpszLen(
        char far *lpsz);

    int CchDecodeInt(
        char *rgch,
        int w);

    void Error(
        char *sz);

    void ErrorIds(
        int ids);

    int WMin(
        int w1,
        int w2);

    int WMax(
        int w1,
        int w2);

    int WParseLpch(
        char far **plpch);

    BOOL FInRange(
        int w,
        int wFirst,
        int wLast);

    int PegRange(
        int w,
        int wFirst,
        int wLast);

    void NYI(void);

    int CchString(
        char *sz,
        int ids);

    void InvertRc(
        RC *prc);

    void OffsetPt(
        PT *ppt,
        DEL *pdel,
        PT *pptDest);

    BOOL FRectAllVisible(
        HDC hdc,
        RC *prc);

#ifdef DEBUG
    void AssertFailed(
        char *szFile,
        int li);
#endif

    BOOL FWriteIniString(
        int idsTopic,
        int idsItem,
        char *szValue);

    BOOL FWriteIniInt(
        int idsTopic,
        int idsItem,
        int w);

    BOOL FGetIniString(
        int idsTopic,
        int idsItem,
        char *sz,
        char *szDefault,
        int cchMax);

    int GetIniInt(
        int idsTopic,
        int idsItem,
        int wDefault);

    void CrdRcFromPt(
        PT *ppt,
        RC *prc);

#ifdef DEBUG
    int SendColMsg(
        COL *pcol,
        int msgc,
        int wp1,
        int wp2);
#else
#define SendColMsg(pcol, msgc, wp1, wp2) \
    (*((pcol)->lpfnColProc))((pcol), (msgc), (wp1), (wp2))  
#endif

    int DefColProc(
        COL *pcol,
        int msgc,
        int wp1,
        int wp2);

    BOOL FInitUndo(
        UDR *pudr);

    void FreeUndo(
        UDR *pudr);

    void FreeGm(
        GM *pgm);

    BOOL FInitGm(void);

    BOOL FSetDrag(BOOL fOutline);

#ifdef DEBUG
    int SendGmMsg(
        GM *pgm,
        int msgg,
        int wp1,
        int wp2);
#else
#define SendGmMsg(pgm, msgg, wp1, wp2) \
    (*((pgm)->lpfnGmProc))((pgm), (msgg), (wp1), (wp2))
#endif  

    int DefGmProc(
        GM *pgm,
        int msgg,
        int wp1,
        int wp2);

    BOOL FInitBgnd(
        char *szFile);

    BOOL FDestroyBgnd(void);

    BOOL FGetBgndFile(
        char *sz);

    void DrawBgnd(
        X xLeft,
        Y yTop,
        X xRight,
        Y yBot);

    void SetBgndOrg(void);

    WORD DibNumColors(
        VOID FAR * pv);

    BOOL FRegisterStat(
        BOOL fFirstInst);

    BOOL FCreateStat(void);

    BOOL FDestroyStat(void);

    void StatRender(void);

    void StatUpdate(void);

    void StatMove(void);

    void StatString(
        int ids);

    void StatStringSz(
        char *sz);

    BOOL PositionCols(void);

/* ----- Global variables ----- */
    extern HDC hdcCur;
    extern X xOrgCur;
    extern Y yOrgCur;
    extern DEL delCrd;
    extern int xCardMargin;
    extern DEL delScreen;
    extern PT ptNil;
    extern BOOL fHalfCards;
    extern HDC hdcCur;
    extern X xOrgCur;
    extern Y yOrgCur;
    extern LONG rgbTable;
    extern HWND hwndApp;
    extern HANDLE hinstApp;
    extern BGND bgnd;
    extern HBRUSH hbrTable;
    extern BOOL fBW;
    extern DX dxMScreen;
    extern DY dyMScreen;
    extern int modeFaceDown;
    extern int igmCur;
    extern int wmCardDraw;
    extern GM *pgmCur;
    extern int ccrdDeal;
    extern BOOL fDecrementirep;

#endif /* #ifdef RC_INVOKED */

