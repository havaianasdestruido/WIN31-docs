;****************************************************************************
;*									    *
;*  MNDSTRY.ASM -							    *
;*									    *
;*	Menu Destruction Routines				            *
;*									    *
;****************************************************************************

NOTEXT = 1
include user.inc
include usermenu.inc

ExternW  <hMenuHeap>

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE

assumes cs,%SEGNAME
assumes ds,DATA

sBegin	%SEGNAME


;*--------------------------------------------------------------------------*
;*									    *
;*  GetMenuItemID() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Gets the item ID of an item in a pop-up menu.  The item
; specified must NOT have a pop-up associated with it.
; be the handle of a pop-up menu. (iPos is zero based).
;
; This function returns -1 if a NULL menu hadle is passed or if
; the item specified is a pop-up. (0 is not returned because
; it might be a valid ID).  The function GetSubMenu() must be used
; to get the menu handle of a pop-up.

cProc IGetMenuItemID, <FAR, PUBLIC, LOADDS>,<si,di>
ParmW hMenu
ParmW iPos
cBegin
; si = pMenu
; di = pItem
	    mov     si,hMenu		; SI = pmenu
	    mov     ds,hMenuHeap	;use menu heap

gminoheap:
	    ; Is iPos > pMenu->cItems?
	    mov     ax,iPos
	    cmp     ax,[si].mnCItems
	    jae     gmierr		; Yup, return -1

	    mov     di,size ITEM	; DI = pitem
	    mul     di
	    mov     di,[si].mnRgItems
	    add     di,ax

	    mov     ax,[di].itmCmdMenu	; ax = cmd ID or hMenu

	    test    [di].itmFlags,MF_POPUP  ; menu or ID?
	    jz	    gmiexit		; ID: return it.
gmierr:
	    mov     ax,-1		; return -1.
gmiexit:
cEnd

sEnd %SEGNAME

end
