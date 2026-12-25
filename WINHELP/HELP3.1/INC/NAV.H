#define RAWHIDE
/*****************************************************************************
*
*  NAV.H
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent:  Exports functionality from NAV
*
******************************************************************************
*
*  Testing Notes
*
******************************************************************************
*
*  Current Owner:
*
******************************************************************************
*
*  Released by Development:     (date)
*
******************************************************************************
*
*  Revision History:
*
*  07/11/90  RobertBu  prototype for function FShowTitles() added.
*  07/19/90  RobertBu  Added prototypes for FShowBrowseButtons(),
*            Index(), Search(), Back(), Next(), and Prev().
*  07/22/90  RobertBu  Added FPopupCtx(), FJumpId(), and FPopupId()
*  07/23/90  RobertBu  Added FPopupHash() and FJumpHash().  Added
*            wBTN_IFJUMP and wBTN_IFPOPUP for interfile jumps and popups.
*  08/10/90  RobertBu  Added prototype for GetDETypeHde()
*  10/19/90  LeoN      HdeCreate no longer takes an hwnd, add SetHdeHwnd
*  10/25/90  LeoN      JumpButton takes a QV
*  10/28/90  JohnSc    Removed wBTN_*: use #defines from objects.h instead;
*                      cleaned up some macros
*  11/04/90  RobertBu  Added prototypes for macro binding functions for
*                      menu functionality.
*  11/04/90  Tomsn     Use new VA address type (enabling zeck compression)
*  12/08/90  RobertBu  Added/changed prototypes for dealing with help-on files
*  12/11/90  RobertBu  GhGetHoh() -> FGetHohQch()
*  12/18/90  RobertBu  Added prototypes for functions to implement the Mark
*                      macros and the conditional macros.
*  01/04/90  LeoN      Added FIsNSRHde
*  90/01/10  kevynct   Added Jump Descriptor
*  02/04/91  Maha      changed ints to INT
*  05/16/91  LeoN      HELP31 #1063: Add FmGetHde
*  05/20/91  LeoN      Add DiscardDLLList
*  08/08/91  LeoN      Add HelpOnTop()
* 17-Dec-1991 RussPJ   3.1 #1285 - Added FRaiseMacroFlag(), etc.
*
*****************************************************************************/

/*****************************************************************************
*
*                               Defines
*
*****************************************************************************/

/*     CONSTANTS    */

#define iINDEX 0L
#define nilCTX 0L

                                        /* Possible vals for SCRLAMT        */
#define SCROLL_PAGEUP       1
#define SCROLL_PAGEDN       2
#define SCROLL_LINEUP       3
#define SCROLL_LINEDN       4
#define SCROLL_HOME         5
#define SCROLL_END          6

/* Possible values for SCRLDIR (Scroll direction).  Also specifies
   which scroll bar is referred to in some Navigator calls. */
#define SCROLL_HORZ   1                 /* Bit flags                        */
#define SCROLL_VERT   2

                                        /* Constants for MouseInFrame()     */
#define NAV_MOUSEMOVED  0
#define NAV_MOUSEDOWN   1
#define NAV_MOUSEUP     2

#define NAV_UNINITIALIZED  1            /* Internal to nav package          */
#define NAV_NEXTABLE       2
#define NAV_PREVABLE       4
#define NAV_BACKABLE       8            /* If backtracking is possible      */
#define NAV_FORWARDABLE   16            /* If not viewing the index         */
#define NAV_INDEX         32
#define NAV_UDH           64
#define NAV_SEARCHABLE   128            /* Are there any keywords?          */


#define NAV_TOPICFLAGS (NAV_NEXTABLE|NAV_PREVABLE|NAV_BACKABLE|NAV_FORWARDABLE \
      |NAV_INDEX|NAV_UDH|NAV_SEARCHABLE)

#define NAV_ALLFLAGS (NAV_TOPICFLAGS)

/*
  The value of bAnnoHotspot must differ from all valid hotspot types
  in objects.h because it is passed to JumpButton() as a parameter.
*/
#define bAnnoHotspot  0xB0


/* Messages to pass to NAV (via WNavMsgHde) */
#define NAV_NEXTHS    0          /* Move highlight to next hot spot  */
#define NAV_PREVHS    1          /* Move highlight to prev hot spot  */
#define NAV_HITHS     2          /* "Hit" highlighted hot spot       */
#define NAV_TOTALHILITEON  3     /* Turn on all screen hotspots if off */
#define NAV_TOTALHILITEOFF 4     /* Turn off all screen hotspots if on */

/* Return values for passing message to NAV (via WNavMsgHde) */
#define wNavFailure           0
#define wNavSuccess           1
#define wNavNoHotspotsExist   2
#define wNavNoMoreHotspots    3

/* Maximum macro length continues to be 255 in the help compiler.
 * In the runtime, it can run up to 512 to handle longer macros
 * from API messages.
 */
#ifdef OS2
#define cchMAXBINDING   255             /* Maximum size of a macro string   */
#else
#define cchMAXBINDING   512             /* Maximum size of a macro string   */
#endif


/* Match manager navigation commands */
#define wNavSrchInit          1
#define wNavSrchFini          2
#define wNavSrchCurrTopic     3
#define wNavSrchFirstTopic    4
#define wNavSrchLastTopic     5
#define wNavSrchPrevTopic     6
#define wNavSrchNextTopic     7
#define wNavSrchPrevMatch     8
#define wNavSrchNextMatch     9
#define wNavSrchQuerySearchable 10
#define wNavSrchQueryHasMatches 11
#define wNavSrchHiliteOn      12
#define wNavSrchHiliteOff     13

#define VaFirstQde(qde) ((qde)->deType == deNSR ? \
  ((qde)->top.mtop.vaNSR) : ((qde)->top.mtop.vaSR))

#define VaMarkTopQde(qde)   VaLayoutBoundsQde(qde, fTrue)
#define VaMarkBottomQde(qde) VaLayoutBoundsQde(qde, fFalse)

#define DwFirstSeqTopic(qde) ((DWORD)13)   /* HACK!! This is sizeof(MBHD) */
#define DwNextSeqTopic(qde)  ((qde)->top.mtop.vaNextSeqTopic.dword)

#define FIsNoteHde(  hde )  ( deNote  == GetDETypeHde( hde ) )
#define FIsTopicHde( hde )  ( deTopic == GetDETypeHde( hde ) )
#define FIsPrintHde( hde )  ( dePrint == GetDETypeHde( hde ) )
#define FIsCopyHde(  hde )  ( deCopy  == GetDETypeHde( hde ) )
#define FIsNSRHde(   hde )  ( deNSR   == GetDETypeHde( hde ) )

#define JumpQLA(hde, qla)   JumpGeneric((hde), fFalse, (qla), qNil)
#define JumpTLP(hde, tlp)   JumpGeneric((hde), fTrue, qNil, &(tlp))

#define JumpNextTopic(hde)  \
  do { LA  la; INT ito; \
  (FNextTopicHde(hde, fTrue, &ito, &la)) ? \
    TopicGoto(fGOTO_ITO, &ito) : TopicGoto(fGOTO_LA, &la); \
  } while ( 0 )
#define JumpPrevTopic(hde)  \
  do { LA  la; INT ito; \
  (FNextTopicHde(hde, fFalse, &ito, &la)) ? \
    TopicGoto(fGOTO_ITO, &ito) : TopicGoto(fGOTO_LA, &la); \
  } while ( 0 )

#define GetTLPNSRStartHde(hde, qtlp)    FGetTLPStartInfo(hde, qtlp, fTrue)
#define GetTLPTopicStartHde(hde, qtlp)  FGetTLPStartInfo(hde, qtlp, fFalse)

#define FTopicHasNSR(hde)  FGetTLPStartInfo(hde, qNil, fTrue)
#define FTopicHasSR(hde)   FGetTLPStartInfo(hde, qNil, fFalse)

/* Jump Descriptors: These are used for the MSG_JUMP* msgs */
typedef union jd
  {
  WORD     word;
  struct jd_bitfields
    {
    unsigned fNote:1;     /* SET for note, CLEAR for jumps */
    unsigned fFromNSR:1;  /* SET for NSR, CLEAR for SR */
    } bf;
  } JD, FAR *QJD;

/*****************************************************************************
*
*                               Prototypes
*
*****************************************************************************/

#ifdef RAWHIDE
BOOL   FAR PASCAL FRawhideSearchableHde(HDE);
BOOL   FAR PASCAL FSearchSetEmptyHde(HDE);
RC     FAR PASCAL RcProcessNavSrchCmd(HDE, WORD, QLA);
RC     FAR PASCAL RcCallSearch(HDE, HWND);
RC     FAR PASCAL RcResetCurrMatchFile(HDE);
#endif

VOID   FAR PASCAL BacktrackHde( HDE, BOOL );
ULONG  FAR PASCAL CbTopicQde(QDE);
VOID   FAR PASCAL CloseNav( VOID );
VOID   FAR PASCAL DestroyHde( HDE );
BOOL   FAR PASCAL FDisplayAnnoHde(HDE);
WORD   FAR PASCAL Execute(QCH);
BOOL   FAR PASCAL FActivateHelp(HDE, BOOL);
BOOL   FAR PASCAL FGetStateHde( HDE, QSTATE, QSTATE );
BOOL   FAR PASCAL FInitNav( VOID );
BOOL   FAR PASCAL FJumpContext(QCH, ULONG);
BOOL   FAR PASCAL FPopupCtx(QCH, ULONG);
BOOL   FAR PASCAL FJumpId(QCH, QCH);
BOOL   FAR PASCAL FPopupId(QCH, QCH);
BOOL   FAR PASCAL FJumpHash(QCH, ULONG);
BOOL   FAR PASCAL FPopupHash(QCH, ULONG);
BOOL   FAR PASCAL FGetHohQch(HDE, QCH, WORD);
BOOL   FAR PASCAL FJumpIndex(QCH);
BOOL   FAR PASCAL FJumpHOH(VOID);
BOOL   FAR PASCAL FSameFile(HDE, FM);
BOOL   FAR PASCAL FShowKey(QCH, QCH);
BOOL   FAR PASCAL FShowTitles(HDE);
BOOL   FAR PASCAL FShowBrowseButtons(HDE);
BOOL   FAR PASCAL FSetIndex(QCH, ULONG);
BOOL   FAR PASCAL FWinHelp(QCH, WORD, DWORD);
BOOL   FAR PASCAL FScrollHde( HDE, SCRLAMT, SCRLDIR, WORD );
VOID   FAR PASCAL GetCurrentTitleHde( HDE, QCH, INT );
VOID   FAR PASCAL GetCurrentTitleQde(QDE, QCH, INT);
HDE    FAR PASCAL HdeCreate(FM, HDE, short);
UWORD  FAR PASCAL IGetScrollQde(QDE, SCRLDIR);
VOID   FAR PASCAL JumpButton (QV, WORD, WORD);
VOID   FAR PASCAL JumpGeneric(HDE, BOOL, QLA, QTLP);
VOID   FAR PASCAL JumpCtx(HDE, CTX);
VOID   FAR PASCAL JumpITO(HDE, LONG);
VOID   FAR PASCAL JumpHash(HDE, LONG);
VOID   FAR PASCAL JumpSS(HDE, GH);
VOID   FAR PASCAL MoveToThumbHde(HDE, UWORD, SCRLDIR);
VOID   FAR PASCAL MouseInFrame( HDE, QPT, INT );
WORD   FAR PASCAL WNavMsgHde(HDE, WORD);
VOID   FAR PASCAL GetRectSizeHde(HDE, QRCT);
INT    FAR PASCAL DyGetLayoutHeightHde(HDE);
BOOL   FAR PASCAL FNextTopicHde(HDE, BOOL, QI, QLA);
BOOL   FAR PASCAL FGetTLPStartInfo(HDE, QTLP, BOOL);
POINT  FAR PASCAL PtGetLayoutSizeHde(HDE);
RCT    FAR PASCAL RctLastHotspotHde(HDE);
VOID   FAR PASCAL RefreshHde( HDE, QRCT );
VOID   FAR PASCAL SetHdeHwnd (HDE, HWND);
VOID   FAR PASCAL SetHdeCoBack (HDE, DWORD);
VOID   FAR PASCAL SetIndex(HDE, CTX);
VOID   FAR PASCAL SetSizeHdeQrct( HDE, QRCT, BOOL );
VOID   FAR PASCAL SetScrollHdeUw( HDE, UWORD, SCRLDIR );
VOID   FAR PASCAL SetScrollQde(QDE, UWORD, SCRLDIR);
VOID   FAR PASCAL SetHds( HDE, HDS );
TLP    FAR PASCAL TLPCurrentHde(HDE);
VOID   FAR PASCAL Index(VOID);
VOID   FAR PASCAL Search(VOID);
VOID   FAR PASCAL Back(VOID);
VOID   FAR PASCAL History(VOID);
VOID   FAR PASCAL Prev(VOID);
VOID   FAR PASCAL Next(VOID);
VOID   FAR PASCAL Action(WORD);
VOID   FAR PASCAL FileOpen(VOID);
VOID   FAR PASCAL Print(VOID);
VOID   FAR PASCAL PrinterSetup(VOID);
VOID   FAR PASCAL Exit(VOID);
VOID   FAR PASCAL Annotate(VOID);
VOID   FAR PASCAL Copy(VOID);
VOID   FAR PASCAL CopySpecial(VOID);
VOID   FAR PASCAL BookmarkDefine(VOID);
VOID   FAR PASCAL BookmarkMore(VOID);
VOID   FAR PASCAL HelpOn(VOID);
VOID   FAR PASCAL HelpOnTop(VOID);
VOID   FAR PASCAL About(VOID);
VOID   FAR PASCAL Command(WORD);
VOID   FAR PASCAL BrowseButtons(VOID);
WORD   FAR PASCAL GetDETypeHde(HDE);
VA     FAR PASCAL VaLayoutBoundsQde(QDE, BOOL);
VOID   FAR PASCAL SetHelpOn(SZ);
STATE  FAR PASCAL StateGetHde(HDE);
VOID   FAR PASCAL ConfigMacrosHde(HDE);
VOID   FAR PASCAL SaveMark(QCH);
VOID   FAR PASCAL GotoMark(QCH);
BOOL   FAR PASCAL FMark(QCH);
VOID   FAR PASCAL DeleteMark(QCH);
VOID   FAR PASCAL IfThen(BOOL, QCH);
VOID   FAR PASCAL IfThenElse(BOOL, QCH, QCH);
BOOL   FAR PASCAL FNot(BOOL);
FM     FAR PASCAL FmGetHde(HDE);
VOID   FAR PASCAL DiscardDLLList(VOID);
BOOL   FAR PASCAL FRaiseMacroFlag( void );
void   FAR PASCAL ClearMacroFlag( void );
BOOL   FAR PASCAL FTestMacroFlag( void );
