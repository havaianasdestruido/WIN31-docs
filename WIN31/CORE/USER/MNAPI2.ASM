;****************************************************************************
;*									    *
;*  WINMENU5.ASM -							    *
;*									    *
;*	Menu Support Routines						    *
;*									    *
;****************************************************************************

NOTEXT = 1
include user.inc
include usermenu.inc

ExternFP <LookupMenuItem>
ExternFP <TextFree>
ExternFP <LocalFree>
ExternFP <DestroyMenu>
ExternFP <lstrlen>
ExternFP <lstrcpy>

ExternW <oemInfo>
ExternW <cxSysFontChar>
ExternW <hMenuHeap>
ExternW <hMenuStringHeap>

ExternA <__WinFlags>

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE

assumes cs,%SEGNAME
assumes ds,DATA

sBegin	%SEGNAME

;=========================================================================
;
; Set up menu DS
;
LabelFP <PUBLIC, SetMenuDS>
	mov	ds,hMenuHeap
	retf

;=========================================================================
;
; Set up menu string DS
;
LabelFP <PUBLIC, SetMenuStringDS>
	mov	ds,hMenuStringHeap
	retf

;=========================================================================
;
; BOOL API IsMenu(HMENU hMenu) - returns TRUE if hMenu is a valid menu
;
cProc	IsMenu,<PUBLIC,FAR,PASCAL,EXPORTED>
cBegin	nogen
	pop	ax
	pop	dx
	pop	bx	    ; bx = hMenu
	push	dx
	push	ax

        xor     ax,ax       ; assume FALSE

beg_fault_trap  IsMenuTrap
        or      bx,bx       ; Reject NULL quickly.
        jz      ismexit

	mov	cx,_DATA
	mov	es,cx
assumes es,DATA
        mov     es,es:hMenuHeap
assumes es,NOTHING
        cmp     es:[bx].mnSignature,SIG_MENU
        jnz     ismexit
	inc	ax
ismexit:
end_fault_trap
	retf
cEnd	nogen

IsMenuTrap:
        fault_fix_stack
        jmp     short ismexit

;*--------------------------------------------------------------------------*
;*									    *
;*  GetMenuState() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; if (pItem = LookupMenuItem(hMenu, id, flags) == NULL)
;     return(-1);
;
; if (!(pItem.flags & MF_POPUP))
;     return(pItem.flags);
;
; return(AH = pItem.CItems, AL = pItem.flags);
;

cProc	IGetMenuState, <FAR, PUBLIC, LOADDS>
ParmW	hMenu
ParmW	id
ParmW	flags
LocalW	pMenuItemIsOn
cBegin
	    ; LookupMenuItem(pMenu, id, flags, &pMenuItemIsOn);
	    push    hMenu
	    push    id
	    push    flags
            lea     ax,pMenuItemIsOn
	    push    ss
            push    ax
	    call    LookupMenuItem
	    or	    ax,ax	    ; If not found, return error
	    jnz     gms100
gmserr:
	    dec     ax		    ; Return -1
	    jmp     short gmsexit

gms100:
	    xmov    bx,ax	    ; BX = pItem

            mov     ds,hMenuHeap
	    mov     ax,word ptr [bx].itmFlags
	    test    ax,MF_POPUP     ; Is this a popup menu item?
	    jz	    gmsexit	    ; Nope, exit

	    ; BX = pItem->pMenu;
	    mov     bx,[bx].itmCmdMenu
	    mov     ah,byte ptr [bx].mnCItems
gmsexit:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  EnableMenuItem() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Enable item specified by cmd.

LabelFP <PUBLIC, IEnableMenuItem>
	    mov     cl,(MF_DISABLED or MF_GRAYED)
	    EatTwoBytes
	    errn$ ICheckMenuItem

;*--------------------------------------------------------------------------*
;*									    *
;*  CheckMenuItem() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Checks item specified by cmd.
;
LabelFP <PUBLIC, ICheckMenuItem>
	    mov     cl,MF_CHECKED
	    errn$ MenuItemState

;*--------------------------------------------------------------------------*
;*									    *
;*  MenuItemState() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Common code for CheckMenuItem and EnableMenuItem.

cProc	MenuItemState, <PUBLIC, FAR,LOADDS>,<DS>
ParmW	hMenu
ParmW	cmd
ParmW	flags
LocalW	pMenuItemIsOn
cBegin
	    push    cx			    ; Preserve CX

	    ; LookupMenuItem(hMenu, cmd, flags);
	    push    hMenu
	    push    cmd
	    push    flags
            lea     ax,pMenuItemIsOn
	    push    ss
            push    ax
	    call    LookupMenuItem

	    pop     cx			    ; Restore CX

	    or	    ax,ax		    ; NULL return?
	    jz	    CMIErr		    ; Yup, exit with NULL
	    xmov    ax,bx		    ; BX = pItem

            mov     ds,hMenuHeap

	    xor     ax,ax
	    mov     al,byte ptr [bx].itmFlags	    ; Get orig state
	    and     al,cl		    ; Isolate sig bits
	    push    ax			    ; Push for return later

	    xor     ax,flags
	    and     al,cl
	    xor     byte ptr [bx].itmFlags,al

	    pop     ax			    ; Return old state
	    jmps    CMIExit
CMIErr:     dec     ax			    ; Return -1
CMIExit:

cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetSubMenu() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Gets an inner level hMenu given hMenu and an index (iPos is zero based).

cProc	IGetSubMenu, <FAR, PUBLIC, LOADDS>
ParmW	hMenu
ParmW	iPos
LocalW	hSubMenu
cBegin

	    mov     ds,hMenuHeap

	    mov     bx,hMenu		; BX = pMenu

	    ; Is iPos >= pMenu->Citems?
	    mov     ax,iPos
	    cmp     ax,[bx].mnCItems
	    jae     gsmerr		; Yup, return NULL

	    ; Get the item's index.
	    mov     cx,size ITEM	; bx = pItem
	    mul     cx
	    mov     bx,[bx].mnRgItems
	    add     bx,ax

	    ; Is this item a popup menu?
	    mov     ax,[bx].itmCmdMenu
	    test    [bx].itmFlags,MF_POPUP
	    jnz     gsmexit		; Yep: return it.
gsmerr:
	    xor     ax,ax		; return NULL
gsmexit:
cEnd

sEnd %SEGNAME

end
