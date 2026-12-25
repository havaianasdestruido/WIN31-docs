/* menu.h - Header file for menu routines.  
 */

/* Ownerdraw menu structure.  
 */
typedef struct tagOWNERDRAWITEM
  {
    int     width;
    int     height;
    long    itemData;
  } OWNERDRAWITEM;
typedef OWNERDRAWITEM *POWNERDRAWITEM;

#undef UserLocalLock
#undef UserLocalUnlock
#define UserLocalLock(p)    (p)
#define UserLocalUnlock(p)
#undef LocalLock
#undef LocalUnlock
#define LocalLock(p)	    (p)
#define LocalUnlock(p)

/* Menu commands */
#define MENUBIT 	    (0x8000)
#define MENUUP		    (0x8000 | VK_UP)
#define MENUDOWN	    (0x8000 | VK_DOWN)
#define MENULEFT	    (0x8000 | VK_LEFT)
#define MENURIGHT	    (0x8000 | VK_RIGHT)
#define MENUKEYUP	    (0x8000 | VK_MENU)
#define MENUEXECUTE	    CR_CHAR		/* Return character */
#define MENUSYSMENU	    SPACE_CHAR		/* Space character */
#define MENUCHILDSYSMENU    '-' 		/* Hyphen */


/* Menu flags for pItems. */
#define MRGFGRAYED             0x01
#define MRGFDISABLED           0x03
#define MFCHECKED              0x08
#define MRGFBREAK              0x60
#define MFENDMENU              0x80

#define MF_ALLSTATE  0x00FF

/* For pMenu's */
#define MFISPOPUP     0x01
#define MFMULTIROW    0x04

/* Defines for Menu focus */
#define FREEHOLD    0
#define MOUSEHOLD  -1 /* Mouse button held down and dragging */
#define KEYBDHOLD   1

/* NOTE: SMF() can only be used on single bit flags (NOT MRGFDISABLED!). */
#define SetMF(pitem, flag)   ((pitem)->fFlags |=  flag)
#define TestMF(pitem, flag)  ((pitem)->fFlags &   flag)
#define ClearMF(pitem, flag) ((pitem)->fFlags &= ~flag)

/* Special internal codes for menu item bitmaps. So that internally, we can
 * have menu items with bitmaps without having to store a second (or more)
 * copy of the bitmap.  Currently, these are only used for MDI hacks to place
 * restore and close bitmaps into the menu bar.  
 */
#define MENUHBM_CHILDCLOSE   1
#define MENUHBM_RESTORE      2
#define MENUHBM_MINIMIZE     3
#define MENUHBM_MAX          4


/* Forward procedure declarations */
/* Nears in MENUAPI */
LPCSTR	MenuLoadOldWinTemplates(LPCSTR, HMENU FAR *);
LPCSTR	MenuLoadWinTemplates(LPCSTR, HMENU FAR *, WORD);

HANDLE SaveString(LPSTR);
HMENU  LoadMenuIndirectHelper(CONST VOID FAR*, BOOL);


/* Nears in MENUCORE */
void	   MenuDraw(HWND, HDC, HMENU);
PITEM  FAR LookupMenuItem(PMENU, WORD, WORD, PMENU FAR *);
DWORD	   ItemSize(PMENU, HWND, PITEM, BOOL);
void   FAR FreeItem(PITEM, BOOL);
BOOL   FAR DrawMenuItem(HDC, HMENU, PMENU, PITEM, int, int, BOOL);
BOOL   FAR DrawItem(HDC hdc, PMENU pMenu, PITEM pItem, int x, int y);
int    FAR FindNextValidMenuItem(PMENU, int, int, BOOL);
void   FAR RecomputeMenuBarIfNeeded(HWND, HMENU);
void   FAR PositionSysMenu(HWND hwnd, HMENU hSMenu);
int    FAR RecalcTabStrings(PMENU, int, int, int, int);

#define LockMenu(hmenu)     ((PMENU)(hmenu))
#define UnlockMenu(hmenu)

/* NEW MENU STUFF */
typedef struct tagPOPUPMENU
{
  WORD   fInsideMenuLoop:1;  /*	Only valid on root ppopupMenuStruct. 
			      */
  WORD   fIsMenuBar:1;       /*	This is a hacked struct which refers to the
			      * menu bar associated with a app. Only true if
			      * in the root ppopupMenuStruct.  
			      */
  WORD   fHasMenuBar:1;      /*	This popup is part of a series which has a
			      * menu bar (either a sys menu or top level menu
			      * bar)
			      */
  WORD   fIsSystemMenu:1;    /*	The system menu is here.
			      */
  WORD   fDroppedLeft:1;
  WORD   fHierarchyDropped:1;
  WORD   fHierarchyVisible:1;
  WORD   fMouseButtonDown:1;
  WORD   fFirstClick:1;      /*	Keep track if this was the first click on the
			      * top level menu bar item.  If the user down/up
			      * clicks on a top level menu bar item twice, we
			      * want to cancel menu mode.
			      */
  WORD   fTrackPopupMenuInitialMouseClk:1; /* Is the initial mouse click which
					    * summoned the trackpopup menu
                                            * over? 
					    */
  WORD   trackPopupMenuFlags; /* Flags if this is a track popupmenu struct. 
			       */
  HWND   hwndNotify;    /* Window who gets the notification messages. If this
			 * is a window with a menu bar, then this is the same
			 * as hwndPopupMenu.  
			 */
  HWND   hwndPopupMenu; /* The window associated with this ppopupMenu struct.
			 * If this is a top level menubar, then hwndPopupMenu
			 * is the window the menu bar. ie. it isn't really a
			 * popup menu window.  
			 */
  HWND   hwndNextPopup; /* The next popup in the hierarchy. Null if the last
			 * in chain 
			 */
  HWND   hwndPrevPopup; /* The previous popup in the hierarchy. NULL if at top
			 */
  HANDLE hMenu;         /* The hMenu displayed in this window 
			 */
  HANDLE alternateHMenu;/* Alternate hMenu. If the system menu is displayed,
			 * and a menubar menu exists, this will contain the
			 * menubar menu. If menubar menu is displayed, this
			 * will contain the system menu. Use only on top level
			 * ppopupMenu structs so that we can handle windows
			 * with both a system menu and a menu bar menu.  Only
			 * used in the root ppopupMenuStruct.  
			 */
  HWND   hwndActivePopup;
  struct tagPOPUPMENU *rootPopupMenu;
  int	 posSelectedItem;/* Position of the selected item in this menu
			  */
  WORD	 idShowTimer;	 /* Timer id till we make the hierarchical visible.
			  */
  WORD	 idHideTimer;	 /* Timer id till we take away the currently active
			  * popup due to a mouse move. 
			  */
  RECT   trackPopupMenuRc; /* Rectangle for track popup menu. User is allowed
			    * to up/down click within this rect and the popup
                            * remains.
			    */
} POPUPMENU;
typedef POPUPMENU *PPOPUPMENU;


#define MN_SETHMENU              WM_USER + 1
#define MN_GETHMENU              WM_USER + 2
#define MN_SIZEWINDOW            WM_USER + 3
#define MN_OPENHIERARCHY         WM_USER + 4
#define MN_CLOSEHIERARCHY        WM_USER + 5
#define MN_SELECTITEM            WM_USER + 6
#define MN_CANCELMENUS           WM_USER + 7
#define MN_SELECTFIRSTVALIDITEM  WM_USER + 8



#define MN_MSGMAX                     WM_USER + 200
#define MN_GETPPOPUPMENU              MN_MSGMAX+1
#define MN_FINDMENUWINDOWFROMPOINT    MN_MSGMAX+2
#define MN_SHOWPOPUPWINDOW            MN_MSGMAX+3
#define MN_BUTTONDOWN                 MN_MSGMAX+4
#define MN_MOUSEMOVE                  MN_MSGMAX+5
#define MN_BUTTONUP                   MN_MSGMAX+6
#define MN_SETTIMERTOOPENHIERARCHY    MN_MSGMAX+7



extern PPOPUPMENU pGlobalPopupMenu;

PPOPUPMENU AllocPopupMenu(VOID);
VOID FAR FreePopupMenu(PPOPUPMENU ppopupMenu);

PPOPUPMENU FAR GetMenuPPopupMenu(HWND hwnd);
void FAR MenuLoop(PPOPUPMENU ppopupMenu, LONG lParam);
int  FAR MenuComputeHelper(PMENU, HWND, int, int, int, int);
void FAR MenuKeyFilter(PPOPUPMENU ppopupMenu, WORD ch);
WORD FAR MenuInvert(HWND, HMENU, int, HWND, BOOL);
BOOL FAR StartMenuState(PPOPUPMENU ppopupMenu, int mn);

LONG	 MenuFindMenuWindowFromPoint(PPOPUPMENU ppopupMenu,
                                             POINT screenPt);
void FAR MenuCancelMenus(PPOPUPMENU ppopupMenu, WORD cmd, BOOL fSend,
					LONG lParam);
void FAR MenuButtonDownHandler(PPOPUPMENU ppopupMenu, int posItemHit);
WORD FAR MenuSelectItemHandler(PPOPUPMENU ppopupMenu,
                                      int itemPos);
void FAR MenuShowPopupMenuWindow(PPOPUPMENU ppopupMenu);
void FAR MenuMouseMoveHandler(PPOPUPMENU ppopupMenu, POINT screenPt);
void FAR MenuButtonUpHandler(PPOPUPMENU ppopupMenu,int posItemHit, LONG lParam);
BOOL FAR SwitchToAlternateMenu(PPOPUPMENU ppopupMenu);

HWND FAR MenuOpenHierarchyHandler(PPOPUPMENU ppopupMenu);
void FAR MenuCloseHierarchyHandler(PPOPUPMENU ppopupMenu);
void FAR MenuKeyDownHandler(PPOPUPMENU ppopupMenu, WORD key);
void FAR MenuCharHandler(PPOPUPMENU ppopupMenu, WORD character);
int  FAR MKF_FindMenuItemInColumn(PMENU pMenu, int idxB, int dir, BOOL fRoot);
int  FAR MKF_FindMenuChar(PMENU, WORD, int, LPINT);
void	 SendMenuSelect(HWND hwndNotify, HMENU hMenu, int idx);

#define BASEDVAR(segbase, vartype, varoffset) (((_segment)(WORD)segbase):>((vartype _based(void) *)varoffset))

//
// WARNING when using the following macros:
//
// Because the rgItem array parameter is a based pointer to an array
// of BASEDMENU structures, the following construct WILL NOT WORK:
//
//	f = BASEDMENU(pMenu)->rgItems[i].flags;
//
// The problem is that the array reference causes an indirection using
// DS rather than menuBase.  Instead, use the following:
//
// PITEM pItem = &BASEDMENU(pMenu)->rgItems[i];
//	f = pItem->flags;
//
// It turns out that if you intend to access the item more than once,
// this generates smaller and faster code anyhow.
//
#define BASEDITEM(pitemoffset) BASEDVAR(menuBase, ITEM, pitemoffset)
#define BASEDMENU(pmenuoffset) BASEDVAR(menuBase, MENU, pmenuoffset)
