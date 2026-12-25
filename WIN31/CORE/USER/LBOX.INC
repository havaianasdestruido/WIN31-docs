;****************************************************************************
;*									    *
;*  LBOX.INC -								    *
;*									    *
;*	List Box Structures and Defines 				    *
;*									    *
;****************************************************************************

include combcom.inc

DLGCODE 	    equ 01

SINGLESEL	equ	0
MULTIPLESEL	equ	1
EXTENDEDSEL	equ	2

LBIV	struc
    hwndParent	    dw 0
    hwndCtl	    dw 0
    iTop	    dw 0
    iSel	    dw 0
    iSelBase	    dw 0
    cItemFullMax    dw 0
    cMac	    dw 0
    cMax	    dw 0
    rgpch	    dw 0
    hStrings	    dw 0
    cchStrings	    dw 0
    ichAlloc	    dw 0
    cxChar	    dw 0
    cyChar	    dw 0
    cxColumn        dw 0
    itemsPerColumn  dw 0
    numberOfColumns dw 0
    ptPrevx	    dw 0
    ptPrevy	    dw 0
    OwnerDraw       dw 0
    fUpdateFlags    dw 0 ; Bitfields used in c struct
    wMultiple	    dw 0
    fFlags1         dw 0 ; Bitfields used in c struct
    iLastSelection  dw 0
    iMouseDown      dw 0
    iLastMouseMove  dw 0
    iTabPixelPositions dw 0
    hFont           dw 0
    xOrigin         dw 0
    maxWidth        dw 0
    wFileDetails    dw 0   
    pcbox           dw 0
LBIV	ends

LB_ADDSTRING	       equ  1+WM_USER
LB_INSERTSTRING        equ  2+WM_USER
LB_DELETESTRING        equ  3+WM_USER
LB_RESETCONTENT        equ  5+WM_USER
LB_SETSEL	       equ  6+WM_USER
LB_SETCURSEL	       equ  7+WM_USER
LB_GETSEL	       equ  8+WM_USER
LB_GETCURSEL	       equ  9+WM_USER
LB_GETTEXT	       equ 10+WM_USER
LB_GETTEXTLEN	       equ 11+WM_USER
LB_GETCOUNT	       equ 12+WM_USER
LB_SELECTSTRING        equ 13+WM_USER
LB_DIR		       equ 14+WM_USER
LB_GETTOPINDEX	       equ 15+WM_USER
LB_FINDSTRING	       equ 16+WM_USER
LB_GETSELCOUNT	       equ 17+WM_USER
LB_GETSELITEMS	       equ 18+WM_USER
LB_SETTABSTOPS         equ 19+WM_USER
LB_GETHORIZONTALEXTENT equ 20+WM_USER
LB_SETHORIZONTALEXTENT equ 21+WM_USER
LB_SETCOLUMNWIDTH      equ 22+WM_USER
LB_ADDFILE	       equ 23+WM_USER
LB_SETTOPINDEX	       equ 24+WM_USER
LB_GETITEMRECT	       equ 25+WM_USER
LB_GETITEMDATA         equ 26+WM_USER
LB_SETITEMDATA         equ 27+WM_USER
LB_SELITEMRANGE        equ 28+WM_USER
LB_SETANCHORINDEX      equ 29+WM_USER
LB_GETANCHORINDEX      equ 30+WM_USER
LB_SETCARETINDEX       equ 31+WM_USER
LB_GETCARETINDEX       equ 32+WM_USER
LB_SETITEMHEIGHT       equ 33+WM_USER
LB_GETITEMHEIGHT       equ 34+WM_USER
LB_FINDSTRINGEXACT     equ 35+WM_USER
LBCB_CARETON           equ 36+WM_USER
LBCB_CARETOFF          equ 37+WM_USER
LB_MSGMAX	       equ 38+WM_USER

; Listbox Notification Codes
LBN_ERRSPACE      =  (-2)
LBN_SELCHANGE     =  1
LBN_DBLCLK        =  2
LBN_SELCANCEL     =  3
LBN_SETFOCUS      =  4
LBN_KILLFOCUS     =  5

LB_ERR		    equ -1
PREFIX		    equ 1

;   Scroll Commands
;
SB_HORZ          = 0
SB_VERT          = 1

SB_LINEUP        = 0
SB_LINEDOWN      = 1
SB_PAGEUP        = 2
SB_PAGEDOWN      = 3
SB_THUMBPOSITION = 4
SB_THUMBTRACK    = 5
SB_TOP           = 6
SB_BOTTOM        = 7
SB_ENDSCROLL     = 8


SM_CXBORDER	    equ 5
SM_CYBORDER	    equ 6


HILITEONLY	    equ 1
SELONLY		    equ 2
