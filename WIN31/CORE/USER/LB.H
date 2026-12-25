/****************************************************************************/
/*									    */
/*  LB.H - Private include file for listboxes.                              */
/*									    */
/****************************************************************************/
#include "combcom.h"

/*
 * Number of list box items we allocated whenever we grow the list box
 * structures.
 */
#define CITEMSALLOC	32

/* Return Values */
#define EQ        0
#define PREFIX    1
#define LT        2
#define GT        3

#define mod(a,b) (a - a/b*b)

#define		SINGLESEL	0
#define		MULTIPLESEL	1
#define		EXTENDEDSEL	2

/************************************************************************/
/*	WARNING:							*/
/*	Any change done in LBIV here must be done in LBOX.INC file also.*/
/************************************************************************/
/* List Box Instance Variables */
typedef struct tagLBIV
{
    HWND    hwndParent;     /* parent window                        */
    HWND    hwndCtl;        /* lbox ctl window                      */
    int     iTop;           /* index of top item displayed          */
    int     iSel;           /* index of current item selected       */
    int     iSelBase;       /* base sel for multiple selections     */
    int     cItemFullMax;   /* cnt of Fully Visible items. For fixed height
                               LBs, contains CItemInWindow(plb, FALSE).  For
                               var height LBs, contains # of items from bottom
                               of list up that fully fit in LB window */
    int     cMac;           /* cnt of items in listbox              */
    int     cMax;           /* cnt of total # items allocated for rgpch. 
                               Not all are necessarly in use    */
    HANDLE  rgpch;          /* handle to array of string offsets    */
    HANDLE  hStrings;       /* string storage handle                */
    WORD    cchStrings;     /* Size in bytes of hStrings            */
    WORD    ichAlloc;       /* Pointer to end of hStrings (end of last valid 
                               string) */
    int     cxChar;         /* Width of a character            */
    int     cyChar;         /* height of line                       */
    int     cxColumn;       /* width of a column in multicolumn listboxes */
    int     itemsPerColumn; /* for multicolumn listboxes */
    int     numberOfColumns;/* for multicolumn listboxes */
    POINT   ptPrev;         /* coord of last tracked mouse pt. used for auto
                               scrolling the listbox during timer's */
    int     OwnerDraw;      /* Owner draw styles. Non-zero if ownerdraw. */
    WORD    fRedraw:1;      /* if TRUE then do repaints These BOOLS are used
                               in the asm code so they aren't bitfields. Once
                               listboxes stop changing, they can be made bit
                               fields. */
    WORD    fDeferUpdate:1; /* */
    WORD    wMultiple;      /* if SINGLESEL allows a single item to be selected.
                            ** if MULTIPLESEL allows simple toggle multi selection.
                            ** if EXTENDEDSEL allows extended multi selection;
                            */
    WORD    fSort:1;        /* if TRUE the sort list                */
    WORD    fNotify:1;      /* if TRUE then Notify parent           */
    WORD    fMouseDown:1;   /* if TRUE then process mouse moves/mouseup */
    WORD    fCaret:1;       /* flashing caret allowed               */
    WORD    fDoubleClick:1; /* mouse down in double click           */
    WORD    fCaretOn:1;     /* if TRUE then caret is on             */
    WORD    fAddSelMode:1;  /* if TRUE, then it is in ADD selection mode */
    WORD    fHasStrings:1;  /* True if the listbox has a string associated
                            ** with each item else it has an app suppled LONG
                            ** value and is ownerdraw 
                            */
    WORD    fNewItemState:1;/* select/deselect mode? for multiselection lb */
    WORD    fUseTabStops:1; /* True if the non-ownerdraw listbox should handle
                            ** tabstops 
                            */
    WORD    fMultiColumn:1; /* True if this is a multicolumn listbox */
    WORD    fNoIntegralHeight:1;    /* True if we don't want to size the listbox
                                    ** an integral lineheight 
                                    */
    WORD    fWantKeyboardInput:1;   /* True if we should pass on WM_KEY & CHAR
                                    ** so that the app can go to special items
                                    ** with them. 
                                    */
    WORD    fDoScrollBarsExist:1;   /* True if either or both of the 
                                    ** HORZ and VERT scroll bar Styles exist
                                    ** when the listbox was created.
                                    */
    WORD    fWin2App:1;             /* Is this for a win2 app? The lb1.asm file
                                    ** depends on this being at bit #14.
                                    */
    WORD    fAutoEnableDisableScrollBars:1; /* True if the listbox should 
                                            ** automatically Enable/disable 
                                            ** it's scroll bars. If false, the
                                            ** scroll bars will be hidden/Shown
                                            ** automatically if they are present.
                                            */
    int     iLastSelection; /* Used for cancelable selection. Last selection
                            ** in listbox for combo box support 
                            */
    int     iMouseDown;     /* For multiselection mouse click & drag extended
                            ** selection. It is the ANCHOR point for range
                            ** selections 
                            */
    int     iLastMouseMove; /* selection of listbox items */
    int NEAR *iTabPixelPositions;   /* List of positions for tabs */
    HANDLE  hFont;          /* User settable font for listboxes */
    int     xOrigin;        /* For horizontal scrolling. The current x origin */
    int     maxWidth;       /* Maximum width of listbox in pixels for 
                               horizontal scrolling purposes */
    WORD    wFileDetails;   /* What details of a file must be shown ? */
    PCBOX   pcbox;          /* Combo box pointer */
  } LBIV;
typedef LBIV *PLBIV;

/*
 *  The various bits of wFileDetails field are used as mentioned below:
 *     	0x0001    Should the file name be in upper case. 
 *	0x0002	  Should the file size be shown. 
 *	0x0004	  Date stamp of the file to be shown ?
 *	0x0008    Time stamp of the file to be shown ?
 *	0x0010	  The dos attributes of the file ?
 *	0x0020    In DlgDirSelect(), along with file name
 *		  all other details also will be returned
 *  LBD_*  macros defined in WINDOWS.H can be used as the masks for these bits
 */

/*
 * rgpch is set up as follows:  First there are cMac 2 byte pointers to the
 * start of the strings in hStrings or if ownerdraw, it is 4 bytes of data
 * supplied by the app and hStrings is not used.  Then if multiselection
 * listboxes, there are cMac 1 byte selection state bytes (one for each item
 * in the list box).  If variable height owner draw, there will be cMac 1 byte
 * height bytes (once again, one for each item in the list box.).
 *
 * CHANGES DONE BY SANKAR:
 *	The selection byte in rgpch is divided into two nibbles. The lower
 * nibble is the selection state (1 => Selected; 0 => de-selected) 
 * and higher nibble is the display state(1 => Hilited and 0 => de-hilited).
 * You must be wondering why on earth we should store this selection state and
 * the display state seperately.Well! The reason is as follows:
 *	While Ctrl+Dragging or Shift+Ctrl+Dragging, the user can adjust the
 * selection before the mouse button is up. If the user enlarges a range and 
 * and before the button is up if he shrinks the range, then the old selection
 * state has to be preserved for the individual items that do not fall in the
 * range finally.
 *      Please note that the display state and the selection state for an item
 * will be the same except when the user is dragging his mouse. When the mouse
 * is dragged, only the display state is updated so that the range is hilited
 * or de-hilited) but the selection state is preserved. Only when the button
 * goes up, for all the individual items in the range, the selection state is
 * made the same as the display state.
 */

typedef struct taglbitemrgpchData
  {
    int   stringoffset;
    DWORD itemData;
  } lbitemrgpchData;
typedef lbitemrgpchData *plbitemrgpchData;
typedef lbitemrgpchData FAR *lplbitemrgpchData;

typedef struct taglbODitemrgpchData
  {
    DWORD itemData;
  } lbODitemrgpchData;
typedef lbODitemrgpchData *plbODitemrgpchData;
typedef lbODitemrgpchData FAR *lplbODitemrgpchData;


/* Owner draw types */
#define OWNERDRAWFIXED 1
#define OWNERDRAWVAR   2

/* Private Allocation Macros */
/* FYI: LBIV = Listbox Instance Variable */
#ifdef DEBUG
#ifdef NO_LOCALOBJ_TAGS
#define AllocPLBIV(wType, cb)       ((PLBIV)LocalAlloc(LPTR, cb))
#else
#define AllocPLBIV(wType, cb)       ((PLBIV)UserLocalAlloc(wType, LPTR, cb))
#endif
#else
#define AllocPLBIV(wType, cb)       ((PLBIV)LocalAlloc(LPTR, cb))
#endif
#define FreePLBIV(pLBIV)     LocalFree((HANDLE)pLBIV)
#define GetPLBIV(hwnd)       ((PLBIV)GetWindowWord(hwnd, 0))
#define SetPLBIV(hwnd,pLBIV) SetWindowWord(hwnd, 0, (WPARAM)pLBIV)


/* Parameter for AlterHilite()   */
#define	HILITEONLY	0x0001
#define	SELONLY		0x0002
#define	HILITEANDSEL	(HILITEONLY + SELONLY)

#define	HILITE     1

#define VERKEY_SLASH  	 0xBF	/* Vertual key for '/' character */
#define VERKEY_BACKSLASH 0xDC	/* Vertual key for '\' character */


/* Function Templates */

/* Near means in LBOX segment */
int   NEAR PASCAL FindString(register PLBIV, LPSTR, int, int, BOOL);
int   FAR  PASCAL LBGetText(register PLBIV, BOOL, int, LPSTR);
int   NEAR PASCAL LastFullVisible(register PLBIV);
LPSTR FAR  PASCAL GetLpszItem(PLBIV, int);
void  NEAR PASCAL LBoxDrawItem(PLBIV, int, HDC, WORD, WORD, LPRECT);
void  NEAR PASCAL LBBlockHilite(PLBIV, int, BOOL);
LONG  FAR  PASCAL LBGetItemData(PLBIV, int);

void  FAR PASCAL  LBShowHideScrollBars(PLBIV);
long  FAR PASCAL  ISelFromPt(PLBIV, POINT);
void  FAR PASCAL  LBoxCtlScroll(PLBIV, int, int);
void  FAR PASCAL  LBoxCtlHScroll(PLBIV, int, int);
int   FAR PASCAL  CItemInWindow(PLBIV, BOOL);
void NEAR PASCAL  ResetWorld(PLBIV, int, int, BOOL);
int   FAR PASCAL  LBoxCtlEnable(PLBIV, WORD);
int   FAR PASCAL  LBoxCtlDelete(PLBIV, WORD);
int   FAR PASCAL  InsertString(PLBIV, LPSTR, int);
int   FAR PASCAL  AddString(PLBIV, LPSTR);
void  FAR PASCAL  LBoxDeleteItem(PLBIV, int);
BOOL NEAR PASCAL  IsSelected(PLBIV, int, WORD);
void NEAR PASCAL  SetSelected(PLBIV, int, BOOL, WORD);
void NEAR PASCAL  InvertLBItem(PLBIV, int, BOOL);
void  FAR PASCAL  NotifyOwner(PLBIV, int);
void  FAR PASCAL  CheckRedraw(register PLBIV, BOOL, int);
int  NEAR PASCAL  LbSetSel(register PLBIV, WORD, int);
int   FAR PASCAL  LbDir(register PLBIV, WORD, LPSTR);
BOOL  FAR PASCAL  LBSetTabStops(register PLBIV, int, LPINT);
void NEAR PASCAL  AlterHilite(register PLBIV, int, int, int, int, BOOL);
void  FAR PASCAL  CaretOn(register PLBIV);
void  FAR PASCAL  CaretOff(register PLBIV);
void  FAR PASCAL  NewITop(register PLBIV, int);
void  FAR PASCAL  InitHStrings(register PLBIV);
void  FAR PASCAL  InsureVisible(register PLBIV, int, BOOL);
BOOL  CALLBACK	 LBGrayPrint(HDC, LPSTR, PLBIV);
void  FAR PASCAL  LBTabTheTextOutForWimps(register PLBIV, HDC, int,int,LPSTR);
void  FAR PASCAL  LBoxDoDeleteItems(register PLBIV);
BOOL  FAR PASCAL  LBResetContent(PLBIV plb);


/* Variable Height OwnerDraw Support Routines */
BOOL  FAR PASCAL LBGetItemRect(register PLBIV, int, LPRECT);
int   FAR PASCAL CItemInWindowVarOwnerDraw(PLBIV, BOOL);
int   FAR PASCAL LBPage(register PLBIV,int, BOOL);
int   FAR PASCAL LBCalcVarITopScrollAmt(register PLBIV, int, int);

/* Multicolumn listbox routines */
void FAR PASCAL LBCalcItemRowsAndColumns(register PLBIV);

/* Both multicol and var height routines. */
BOOL  FAR PASCAL LBGetItemRect(register PLBIV, int, LPRECT);
int   FAR PASCAL LBGetVariableHeightItemHeight(PLBIV, int);
void  FAR PASCAL LBSetVariableHeightItemHeight(PLBIV, int, int);
void  FAR PASCAL LBoxCtlHScrollMultiColumn(PLBIV, int, int);
void  FAR PASCAL LBMultiNewITop(PLBIV, int);
void  FAR PASCAL LBSetCItemFullMax(PLBIV plb);
#ifdef DBCS
#ifdef KOREA
int FAR PASCAL DBCSCombine(HWND,int,BOOL);
#else
int FAR PASCAL DBCSCombine(HWND,int);
#endif
#endif

#define IsLBoxVisible(plb)  (plb->fRedraw && IsVisible(plb->hwndCtl, TRUE))

