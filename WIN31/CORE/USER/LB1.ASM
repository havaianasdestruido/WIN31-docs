;****************************************************************************
;*                                                                          *
;*  LB1.ASM -                                                               *
;*                                                                          *
;*      ListBox Routines                                                    *
;*                                                                          *
;****************************************************************************

; Warning: This listbox code contains some internal messages and styles which
; are defined in combcom.h and in combcom.inc.  They may be redefined
; (or renumbered) as needed to extend the windows API.
; Careful.  This code has tons of extra repaints/redraws due to compatability
; workarounds for apps like excel 2.x etc.
include user.inc
include lbox.inc

ifndef PMODE
externFP    <GlobalLock>
externFP    <GlobalUnlock>
endif
externFP    <GetUpdateRect>
externFP    <GetScrollPos>
externFP    <NotifyOwner>
externFP    <FillWindow>
externFP    <SendMessage>
externFP    <LBShowHideScrollBars>
externFP    <LBResetContent>
externFP    <GetWindowWord>
externFP    <DefWindowProc>
externFP    <GlobalFree>
externFP    <InvalidateRect>
externFP    <IsVisible>
externFP    <LCopyStruct>
externFP    <GetClientRect>
ifdef DISABLE
externFP    <UpdateWindow>
endif
externFP    <BeginPaint>
externFP    <EndPaint>
externFP    <InitHStrings>
externNP    <IsSelected>
externFP    <CaretOn>
externFP    <CaretOff>
externFP    <InsertString>
externNP    <LbSetSel>
externFP    <LBoxCtlEnable>
externFP    <LBoxCtlDelete>
externFP    <AddString>
externFP    <CheckRedraw>
externFP    <LbDir>
externNP    <LBoxGetSelItems>
externFP    <InsureVisible>
externFP    <CreateLBox>
externFP    <DestroyLBox>
externFP    <LBoxDoDeleteItems>
externFP    <LBSetFont>
externFP    <LBSize>
externFP    <LBSetTabStops>
externFP    <LBCalcItemRowsAndColumns>
externFP    <LBoxCtlScroll>
externFP    <LBoxCtlHScroll>
externNP    <LboxSetRedraw>
externFP    <LBInsertFile>
externFP    <NewITop>
externFP    <LBDropObjectHandler>
externFP    <LBGetItemRect>
externNP    <AlterHilite>
externNP    <LBSelRange>
externFP    <LBGetItemData>
externNP    <LBSetItemData>
externFP    <LBGetText>
externNP    <LBSetCurSel>
externFP    <LBGetSetItemHeightHandler>
externNP    <FindString>
externNP    <LBoxCtlKeyInput>
externNP    <lBoxCtlCharInput>
externNP    <LBoxCtlPaint>
externNP    <TrackMouse>
externNP    <CaretCreate>
externNP    <CaretDestroy>
externNP    <SetISelBase>
ifdef KOREA
externFP    <EnableIME>
endif


createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE
sBegin %SEGNAME

assumes CS,_%SEGNAME

; Lookup table and jump table to implement case statement
tblmessage:
	dw  WM_ERASEBKGND
	dw  WM_KEYDOWN
	dw  WM_MOUSEMOVE
	dw  WM_LBUTTONDOWN
	dw  WM_LBUTTONUP
	dw  WM_LBUTTONDBLCLK
ifdef LISTBOXES_CAN_USE_RIGHT_BUTTONS
    dw  WM_RBUTTONDOWN
    dw  WM_RBUTTONUP
    dw  WM_RBUTTONDBLCLK
endif
	dw  WM_SYSTIMER
	dw  WM_CHAR
	dw  WM_PAINT
	dw  WM_DESTROY
	dw  WM_SETFOCUS
	dw  WM_KILLFOCUS
	dw  WM_VSCROLL
        dw  WM_HSCROLL
	dw  WM_GETDLGCODE
	dw  WM_CREATE
	dw  WM_SETREDRAW
	dw  WM_ENABLE
        dw  WM_SETFONT
        dw  WM_GETFONT
        dw  WM_QUERYDROPOBJECT
	dw  WM_DROPOBJECT
	dw  WM_DRAGSELECT
	dw  WM_DRAGMOVE
	dw  WM_DRAGLOOP
	dw  WM_DROPFILES
	dw  LB_ADDSTRING
	dw  LB_INSERTSTRING
	dw  LB_DELETESTRING
	dw  LB_DIR
	dw  LB_SETSEL
	dw  LB_SETCURSEL
	dw  LB_GETSEL
	dw  LB_GETCURSEL
	dw  LB_GETTEXT
	dw  LB_GETTEXTLEN
	dw  LB_GETCOUNT
	dw  LB_SELECTSTRING
        dw  LB_FINDSTRING
	dw  LB_RESETCONTENT
	dw  LB_GETTOPINDEX
        dw  LB_GETSELCOUNT
        dw  LB_GETSELITEMS
        dw  LB_SETTABSTOPS
        dw  LB_GETHORIZONTALEXTENT
        dw  LB_SETHORIZONTALEXTENT
        dw  LB_SETCOLUMNWIDTH
	dw  LB_ADDFILE
        dw  LB_SETTOPINDEX
	dw  WM_SIZE
	dw  LB_GETITEMRECT
        dw  LB_GETITEMDATA
        dw  LB_SETITEMDATA
        dw  LB_SELITEMRANGE
        dw  LB_SETANCHORINDEX
        dw  LB_GETANCHORINDEX
        dw  LB_SETCARETINDEX
        dw  LB_GETCARETINDEX
        dw  LB_SETITEMHEIGHT
        dw  LB_GETITEMHEIGHT
        dw  LB_FINDSTRINGEXACT

; Internal messages for combo box support
        dw  LBCB_CARETON
        dw  LBCB_CARETOFF

; Table must end with a 0
	dw  0

tblmesslast:
tbljmp:
	dw  xlberasebk
	dw  xlbkey
	dw  xlbmouse
	dw  xlbmouse
	dw  xlbmouse
	dw  xlbmouse
ifdef LISTBOXES_CAN_USE_RIGHT_BUTTONS
	dw  xlbmouse
	dw  xlbmouse
	dw  xlbmouse
endif
	dw  xlbtimer
	dw  xlbchar
	dw  xlbpaint
	dw  xlbdestroy
	dw  xlbsetfocus
	dw  xlbkillfocus
	dw  xlbvscroll
        dw  xlbhscroll
	dw  xlbgetdlgcode
	dw  xlbcreate
	dw  xlbsetredraw
	dw  xlbenable
        dw  xlbsetfont
        dw  xlbgetfont
	dw  xlbquerydropobject
	dw  xlbdropobject
	dw  xlbdragselect
	dw  xlbdragmove
	dw  xlbdragloop
	dw  xlbdropfiles
	dw  xlbaddstring
	dw  xlbinsertstring
	dw  xlbdeletestring
	dw  xlbdir
	dw  xlbsetsel
	dw  xlbsetcursel
	dw  xlbgetsel
	dw  xlbgetcursel
	dw  xlbgettext
	dw  xlbgettextlen
	dw  xlbgetcount
	dw  xlbselectstring
	dw  xlbselectstring
	dw  xresetcontent
	dw  xlbgettopindex
        dw  xlbgetselcount
        dw  xlbgetselitems
        dw  xlbsettabstops
        dw  xlbgethorizontalextent
        dw  xlbsethorizontalextent
        dw  xlbsetcolumnwidth
	dw  xlbaddfile
        dw  xlbsettopindex
	dw  xlbsize
	dw  xlbgetitemrect
        dw  xlbgetitemdata
        dw  xlbsetitemdata
        dw  xlbselitemrange
        dw  xlbsetanchorindex
        dw  xlbgetanchorindex
        dw  xlbsetcaretindex
        dw  xlbgetcaretindex
        dw  xlbsetitemheight
        dw  xlbgetitemheight
	dw  xlbfindstringexact

; Internal messages for combo box support
        dw  xlbcbcareton
        dw  xlbcbcaretoff


	dw  xlbdefault
cbtbl	equ tbljmp - tblmessage
cwtbl	equ cbtbl/2


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  LBoxCtlWndProc() -                                                      *
;*                                                                          *
;*--------------------------------------------------------------------------*

; Register Usage:
;     SI      pLBIV
;     DI      hwnd
;     CX      wParam
;     AX      message

cProc LBoxCtlWndProc, <FAR, PUBLIC, LOADDS>, <SI, DI>

parmW hwnd
parmW message
parmW wParam
parmD lParam

LocalV ps, %size PAINTSTRUCT
LocalV rc, %size RECT
LocalW currHorz
LocalW currVert
cBegin
	    ; pLBIV = GetWindowWord(hwnd, 0);
	    push    hwnd
	    push    0
	    call    GetWindowWord
	    mov     si,ax		;si gets pLBIV

	    ; Exit if pLBIV == -1

	    cmp     ax,-1
	    jne	    lbwp3
            jmp    xlbexitcwd


	    ; Do table lookup and jump to implement case statement
lbwp3:
	    mov     ax,message
	    push    cs
	    pop     es
	    mov     di,offset tblmessage
	    mov     cx,cwtbl
	    cld
	    repnz   scasw	    ; Scan for the entry matching 'message'
	    mov     bx,di
	    mov     di,hwnd
	    mov     cx,wParam	    ; CX = wParam
	    push    si		    ; Many cases call a function which needs
	    jmp     cs:[bx+cbtbl-2] ;	pLBIV so push it now.  Cases which
				    ;	don't must POP SI first.
xlbgettopindex:
	    pop     si
	    mov     ax,[si].iTop    ; Return index of top item displayed.
            jmp    xlbexitcwd


xlbsettopindex:
            pop     si
            mov     ax,LB_ERR
            cmp     cx,[si].cMac
            jge     lbexittopindex
            push    si
            push    cx		    ; Move this item to the top of lbox
            call    NewITop
lbexittopindex:
            jmp    xlbexitcwd


xlbsize:
	    pushd   lParam      ; push size
	    call    LBSize
            jmp    xlbexitcwd


xlberasebk:
	    pop     si			    ; get rid of pushed argument.
            push    [si].hwndParent
            push    [si].hwndCtl
            push    cx
            push    CTLCOLOR_LISTBOX
            call    FillWindow
	    mov     ax,1		    ; return TRUE so that no erase 
	                                    ; is done.
            jmp    xlbexitcwd

xresetcontent:
            call    LBResetContent
            jmp     xlbexitcwd

xlbtimer:
	    ; si = plb = first arg to Trackmouse is already on stack
	    push    WM_MOUSEMOVE
	    push    [si].ptPrevy
	    push    [si].ptPrevx
	    jmps    lbm1

xlbmouse:
	    push    ax		; Second arg for TrackMouse
	    pushd   lParam
lbm1:	    call    TrackMouse
            jmp    xlbexitcwd


xlbpaint:
            jcxz    xlbNormalPaint

            ; Do a subclassed paint by using the hdc passed into the wParam
            ; si (pLbiv is already on the stack)
            push    cx  ; push hdc (wParam)
            push    0  ; no erase, the app should know what it is doing
	    lea     ax,ps.PSrcPaint ; rect
	    push    ss
	    push    ax

            push    [si].hwndCtl  ; Get the client rect of the listbox
	    push    ss            ; to pass as the bounds for the painting
	    push    ax
            call    GetClientRect

	    call    LBoxCtlPaint
            jmp    xlbexit


xlbNormalPaint:
	    pop     si
	    push    di		; for end paint
	    push    di
	    lea     di,ps
	    push    ss
	    push    di
	    call    BeginPaint
	    push    si
	    push    ps.PShdc
	    push    ps.PSfErase
	    lea     ax,ps.PSrcPaint
	    push    ss
	    push    ax
	    call    LBoxCtlPaint
	    push    ss
	    push    di
	    call    EndPaint
            jmp    xlbexitcwd

xlbdestroy:
	    push    di	; push hwnd
            push    cx  ; push wParam
            pushd   lParam
            call    DestroyLBox
            jmp    xlbexitcwd


xlbsetfocus:
ifdef KOREA
            xor     ax,ax
            push    [si].hwndCtl    ; EnableIME( hwnd, FALSE )
            push    ax
            call    EnableIME
endif
ifdef DISABLE
            push    [si].hwndCtl
            call    UpdateWindow
endif
	    call    CaretCreate ; si (plb) already on stack
	    push    si
	    call    CaretOn

            push    si
            mov     ax, LBN_SETFOCUS
            jmp     short setkillnotify


xlbkillfocus:
ifdef KOREA
            xor     ax,ax
            push    [si].hwndCtl    ; EnableIME( hwnd, TRUE )
            inc     ax
            push    ax
            call    EnableIME
endif
	    call    CaretOff
	    push    si
	    call    CaretDestroy

            push    si
            mov     ax, LBN_KILLFOCUS


setkillnotify:
            push    ax
            call    NotifyOwner

            jmp    xlbexitcwd


xlbvscroll:
	    push    cx
	    push    off_lParam
	    call    LBoxCtlScroll
            jmp    xlbexitcwd


xlbhscroll:
	    push    cx
	    push    off_lParam
	    call    LBoxCtlHScroll
            jmp    xlbexitcwd


xlbgetdlgcode:
            pop     si			; get rid of plb
	    mov     ax,DLGC_WANTARROWS+DLGC_WANTCHARS
            jmp    xlbexitcwd


xlbcreate:
	    pop     si
	    push    di                  ; push hwnd
            pushd   lParam              ; push lpcreatestruct
	    call    CreateLBox
            jmp    xlbexitcwd


xlbsetredraw:
	    ;;push  si			; LboxSetRedraw(plb, wParam);
	    push    cx
	    call    LboxSetRedraw
	    jmp     xlbexitcwd

xlbenable:
	    push    cx
	    call    LboxCtlEnable
	    jmp     xlbexitcwd


xlbsetfont:
                                ; si = plb already on stack
            push    cx 		; push wParam
            push    off_lParam  ; redraw flag
            call    LBSetFont
            jmp    xlbexitcwd

            
xlbgetfont:
            pop     si
            mov     ax,[si].hFont
            jmp    xlbexitcwd

xlbdragselect:
xlbdragloop:
xlbdragmove:
xlbdropfiles:
            pop     si
            push    [si].hwndParent
            push    ax            ; push message WM_QUERYDROPOBJECT
            push    cx            ; push wParam
            pushd   lParam
            call    SendMessage
            jmp    xlbexit


xlbquerydropobject:
xlbdropobject:
	    pop     si
	    push    [si].hwndParent	; first set up send message parms
	    push    ax
	    push    cx
	    pushd   lParam
	    push    si			; then fix up control data
	    pushd   lParam
	    call    LBDropObjectHandler
	    call    SendMessage 	; then pass message to parent
            jmp    xlbexit

xlbgetitemrect:
	    push    cx		  ; wParam = index of item
	    pushd   lParam	  ; LPRECT destination
	    call    LBGetItemRect
            jmp    xlbexitcwd


xlbgetitemdata:
            push   cx             ; wParam = index of item
            call   LBGetItemData
            jmp    xlbexit

xlbsetitemdata:
            push   cx             ; wParam = index of item
            pushd  lParam
            call   LBSetItemData
            jmp    xlbexit


xlbaddstring:
	    pushd   lParam
	    call    AddString
            jmp     xlbexitcwd


xlbinsertstring:
	    pushd   lParam
	    push    cx
	    call    InsertString
            jmp     xlbexitcwd


xlbdeletestring:
	    push    cx
	    call    LboxCtlDelete
            jmp     xlbexitcwd


xlbdir:     push    cx			; Push wParam
	    pushd   lParam
	    call    LbDir
            jmp     xlbexitcwd


xlbaddfile: pushd   lParam
	    call    LBInsertFile
            jmp     xlbexitcwd


xlbsetsel:
	    push    cx                  ; Push wParam
	    push    off_lParam          ; Push new selection
	    call    LbSetSel
            jmp     xlbexitcwd


xlbsetcursel:
	    push    cx	; arg to SetCurSel

ifdef DISABLE
	    ; If window obscurred, update so invert will work correctly
	    push    word ptr [si].hwndCtl
	    call    UpdateWindow
endif

	    call    LBSetCurSel
lbe1:
            jmp     xlbexitcwd


xlbgetsel:
	    pop     si
	    mov     ax,LB_ERR
	    or	    cx,cx
	    jc	    lbe1
	    cmp     cx,[si].cMac
	    jge	    lbe1
	    push    si
	    push    cx
	    push    SELONLY
	    call    IsSelected
            jmp     xlbexitcwd


xlbgetcursel:
	    pop     si
	    mov     ax,LB_ERR
	    cmp     byte ptr [si].wMultiple, SINGLESEL
	    jz      lbreturnisel
            mov     ax,[si].iSelBase
            jmp     short lbe1
lbreturnisel:
	    mov     ax,[si].iSel
            jmp     xlbexitcwd


xlbselitemrange:
            pop     si
	    mov     ax,LB_ERR
	    cmp     byte ptr [si].wMultiple, SINGLESEL
            jz      lbe1           ; error can't select a range if single sel
            cwd

            push    si
            pushd   lParam
            push    cx
            call    LBSelRange
            jmp     xlbexit

xlbgettextlen:
            push    ax;                     ; Push a TRUE for fLengthOnly
            jmp     short gettextcall
            
xlbgettext:
            push    0                       ; Push a FALSE for fLengthOnly

gettextcall:
	    push    cx			    ; wParam is item number
            pushd   lParam		    ; Buffer to copy item to
	    call    LBGetText
            jmp     xlbexitcwd



xlbgetcount:
	    pop     si
	    mov     ax,[si].cMac
            jmp     xlbexitcwd


xlbselectstring:
            mov     di,ax                   ; save message in di
	    pushd   lParam		    ; FindString(pLBIV, lParam, wParam,
	                		    ;	    PREFIX, TRUE);
	    push    cx
	    push    PREFIX
	    push    TRUE
	    call    FindString
            cmp     di,LB_FINDSTRING
            je      findstringreturn

	    ; Check if FindString failed.
	    ; Fix for Bug #14472 --SANKAR-- 10/1/91 --
	    cmp	    ax, LB_ERR
	    je	    findstringreturn	   ; return error without upsetting
					   ; the present selection
	    push    si
	    push    ax
	    call    LBSetCurSel

findstringreturn:
            jmp     xlbexitcwd


xlbkey:     push    ax               ; plb already on stack
	    push    cx               ; pass keycode
	    call    LBoxCtlKeyInput  ; and work on it
            jmp     xlbexit


xlbchar:                             ; plb already on stack
	    push    cx               ; pass keycode
	    call    LBoxCtlCharInput ; and work on it
            jmp     xlbexit

xlbgetselitems:
            xor     ax,ax     ; get a 0 for false.
xlbgetselcount:
            push    ax        ; ax != 0 = TRUE means we just do a count

getselcall:
	    push    cx
	    pushd   lParam
	    call    LBoxGetSelItems
            jmp     xlbexitcwd


xlbsettabstops:
            push    cx	; wParam count of tabs
            pushd   lParam ; tab stops
            call    LBSetTabStops
            jmp     xlbexitcwd

xlbgethorizontalextent:
            ; Return the max width of the listbox used for horizontal scrolling 
            pop     si  ; get si
            mov     ax, [si].maxWidth;
            jmp     xlbexitcwd

   
xlbsethorizontalextent:
            ; Set the max width of the listbox used for horizontal scrolling 
            pop     si  ; get si
            mov     [si].maxWidth, cx
	    ; When horizontal extent is set, Show/hide the scroll bars.
	    ; Fix for Bug #2477 -- 01/14/91 -- SANKAR --
            jmp     short lbe02


xlbsetcolumnwidth:
            ; Set the width of a column in a multicolumn listbox
            mov     [si].cxColumn, cx
            call    LBCalcItemRowsAndColumns
            test    [si].fUpdateFlags, 1
            jz      lbe02
            push    [si].hwndCtl
            push    TRUE
            call    IsVisible
            jz      lbe02            
            push    [si].hwndCtl
            push    0
            push    0
            push    TRUE
            call    InvalidateRect
lbe02:
            push    si
            call    LBShowHideScrollBars            
            jmp     xlbexitcwd


xlbsetanchorindex:
            pop     si
            mov     [si].iMouseDown, cx
            mov     [si].iLastMouseMove, cx
            jmp     short xlbexitcwd


xlbgetanchorindex:
            pop     si
            mov     ax,[si].iMouseDown
            jmp     short xlbexitcwd


; Set's the iSelBase to the wParam 
; if lParam, then don't scroll if partially visible else scroll into view
; if not fully visible
xlbsetcaretindex:
            pop     si
	    mov     ax,LB_ERR
	    cmp     byte ptr [si].iSel, -1
            jz      sci10	   ; Hack: For combo box support, if current sel is -1, 
	    		           ; and single selection, let this through
	    cmp     byte ptr [si].wMultiple, SINGLESEL
            jz      sci20           ; error can't set index if single sel

            cmp     cx, [si].cMac  ; error if wParam greater than listbox
            jge     sci20
sci10:
            push    si
            push    cx ; push wParam for insure visible
            push    si
            push    cx
            push    off_lParam    
            call    InsureVisible ; InsureVisible(plb, itemNumber, fPartial)
            call    SetISelBase   ; SetISelBase  (plb, itemNumber)
sci20:
            jmp     short xlbexitcwd

xlbgetcaretindex:
            pop     si
            mov     ax,[si].iSelBase
            jmp     short xlbexitcwd


xlbsetitemheight:
xlbgetitemheight:
                    ; si is already on stack
            push    ax  ; push the message
            push    cx  ; push wParam for item id
            push    off_lParam ; push height
            call    LBGetSetItemHeightHandler
            jmp     short xlbexitcwd

xlbfindstringexact:
	    pushd   lParam		    ; FindString(pLBIV, lParam, wParam,
	                		    ;	    0, TRUE);
	    push    cx
            push    0
	    push    TRUE
	    call    FindString
            jmp     short xlbexitcwd

;Internal message for combo box support
xlbcbcareton:
	    call    CaretCreate
            ; Set up the caret in the proper location for drop downs.
            mov     ax,[si].iSel
            mov     [si].iSelBase,ax
	    push    si
	    call    CaretOn
            jmp     short xlbexitcwd

;Internal message for combo box support
xlbcbcaretoff:
	    call    CaretOff
	    push    si
	    call    CaretDestroy
            jmp     short xlbexitcwd


xlbdefault:
	    pop     si
	    push    di
	    push    ax
	    push    cx
	    pushd   lParam
	    call    DefWindowProc
            jmp     short xlbexit

xlbexitcwd:
            cwd
xlbexit:
cEnd LBoxCtlWndProc


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  GetLpszItem() -                                                         *
;*                                                                          *
;*--------------------------------------------------------------------------*

; Returns a far pointer to the string belonging to item i.
cProc GetLpszItem,<PUBLIC, FAR>, <SI>

ParmW   pLBIV
ParmW   i

cBegin
        mov     si,pLBIV

        xor     dx,dx               ; assume range error
        mov     ax,LB_ERR

        mov     cx,i
        cmp     cx,[si].cMac        ; if ((unsigned)i >= pLBIV->cMac)
	jae	gliexit 	    ;	return(LB_ERR) lets' do unsigned right
ifdef PMODE
        mov     dx,[si].rgpch
        xor     ax,ax
else
        push    [si].rgpch          ; get pointer to item index array
        call    GlobalLock
endif
        mov     bx,i                ; calc ptr to item index
        add     bx,bx               ; sizeof (lbitemrgpchData)
        add     bx,bx
        add     bx,i
        add     bx,i

        mov     es,dx
        push    es:[bx]             ; push offset

ifndef PMODE
        push    [si].rgpch          ; unlock the thing again
        call    GlobalUnlock
endif

ifdef  PMODE
	mov	dx,[si].hStrings    ; calc far pointer to string
else
        push    [si].hStrings       ; calc far pointer to string
        call    GlobalLock
endif
        pop     ax                  ; and return it in dx:ax

gliexit:
cEnd

sEnd %SEGNAME

	end

