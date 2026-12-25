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

ifndef PMODE
ExternFP <PSGetTextExtent>
ExternFP <GlobalLock>
ExternFP <GlobalUnlock>
else
ExternFP <GetTextExtent>
endif
ExternFP <FindCharPosition>
ExternFP <GetScreenDC>
ExternFP <ReleaseDC>
ExternFP <lstrlen>
ExternFP <lstrcpy>

ExternA  <__WinFlags>

ExternW <hWinAtom>  /* Global atom manager handle */

ExternW <oemInfoMono>
ExternW <cxSysFontChar>
ExternW <hMenuHeap>
ExternW <hMenuStringHeap>

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE

assumes cs,%SEGNAME
assumes ds,DATA

sBegin	%SEGNAME

;*--------------------------------------------------------------------------*
;*									    *
;*  LookupMenuItem() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Searches the given menu (and any associated pull-downs) for the menu item
; which either has the command 'cmd' or is at position 'cmd' depending upon
; how 'flags' is set.
;
cProc LookupMenuItem, <FAR,PUBLIC,LOADDS>,<si,di>
ParmW pmenu
ParmW cmd
ParmW flags
ParmD ppMenuFound	; stack relative pointer
cBegin
	mov	ds,hMenuHeap

	mov	si,pmenu	    ; if pmenu == NULL
	or	si,si		    ;	return NULL
	jz	lmierr

	mov	di,cmd		    ; if cmd == 0ffffh
	cmp	di,0ffffh	    ;	return NULL
	jz	lmierr

	mov	cx,[si].mnCItems    ; cx = pmenu->cItems
	jcxz	lmierr		    ; if no items, exit.

	test	flags,MF_BYPOSITION ; If not MF_BYPOSITION, search for cmd
	jz	lmi400

	cmp	cx,di		    ; error if index >= cItems
	jbe	lmierr

	mov	ax,size ITEM
	mul	di
	add	ax,[si].mnRgItems
	xmov	ax,di		    ; di = pmenu->rgItems[ax]
	jmps	lmi800		    ; and go finish up.

lmi400:
	mov	ax,size ITEM
	mul	cx
	add	ax,[si].mnRgItems
	xmov	ax,di		    ; di = pointer to last item in menu

	mov	ax,cmd		    ; load up registers for fast compares
	mov	dx,[si].mnRgItems
lmiloop:
	sub	di,size ITEM

	test	[di].itmFlags,MF_POPUP
	jnz	lmi600		    ; a popup: recurse on the submenu

	cmp	ax,[di].itmCmdMenu  ; do the commands match?
	jz	lmi800		    ; yes: return it
lminext:
	cmp	di,dx
	jnz	lmiloop
lmierr:
	xor	si,si		    ; return NULL
	xor	di,di
	jmps	lmi800
lmi600:
	push	[di].itmCmdMenu     ; pmenu
	push	cmd		    ; cmd
	push	0		    ; flags = 0
	push	ss		    ; &pp
	push	off_ppmenuFound
	call	LookupMenuItem
	or	ax,ax		    ; did we find something?
	jnz	lmiexit 	    ; yes: return it.

	mov	ax,cmd		    ; reload registers before continuing...
	mov	dx,[si].mnRgItems
	jmps	lminext
lmi800:
	mov	bx,off_ppmenuFound  ; *ppmenuFound = pmenu
	mov	ss:[bx],si
	xmov	ax,di		    ; return pitem
lmiexit:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  RecalcTabStrings() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc RecalcTabStrings, <FAR, PUBLIC,LOADDS>,<si,di>
ParmW pMenu
ParmW iBeg
ParmW iEnd
ParmW xTab
ParmW hCount

LocalW i
LocalW tp
LocalW adx
LocalW maxWidth
LocalW hdc
LocalD lpString;
LocalW oemCheckWidth
LocalW dxSpc

cBegin
	    mov     maxWidth,0
            mov     ax,oemInfoMono.oembmCheck.oemWidth
            mov     oemCheckWidth,ax

	    ; xTab += hCount;
	    mov     ax,hCount
	    add     xTab,ax

	    mov     si,pMenu		    ; SI = pMenu

	    ; hdc = GetScreenDC();
	    call    GetScreenDC
	    mov     hdc,ax

	    ; dxSpc = cxSysFontChar;
	    mov     ax,cxSysFontChar
	    mov     dxSpc,ax

            mov     es,hMenuStringHeap	    ; es = menustringheap
            mov     ds,hMenuHeap

             
RTScalc:
	    ; if ((iBeg > pMenu->cItems) || (iBeg > iEnd))
	    ;	  return(maxWidth);
	    mov     ax,[si].mnCItems
	    cmp     iBeg,ax
	    jge     rtsReturn3
	    cmp     iEnd,ax
	    jg	    rtsReturn3
            jmp     short foo1
rtsReturn3:
            jmp     rtsReturn

foo1:
	    ; Find the index of iBeg.
	    mov     ax,iBeg
	    call    index1

	    ; i = iBeg;
	    mov     ax,iBeg
	    mov     i,ax

rtsforstart1:
	    mov     adx,0

	    ; pItem->dxTab = xTab;
	    mov     ax,xTab
	    mov     [di].itmDxTab,ax

	    ; Is this item a bitmap or an ownerdrawitem?
	    test    [di].itmFlags,MF_BITMAP OR MF_OWNERDRAW
	    jnz     rtsad		    ; Yup, skip

	    mov     bx,[di].itmHItem	    ; BX = Item's handle
	    or	    bx,bx
	    jz	    rtsad		    ; Skip if it's NULL

	    push    bx			    ; Preserve BX

	    ; tp = FindCharPosition(hItem->name, TAB);
            mov     ax,[di].itmHItem
            mov     dx,es


rtsfindchar:
            mov     word ptr lpString,ax
            mov     word ptr lpString+2,dx

            push    es			    ; Save string heap

            push    dx
            push    ax

	    push    TAB
	    call    FindCharPosition
	    mov     tp,ax

	    pop     es			    ; Restore string heap

	    pop     bx			    ; Restore BX

	    ; Are there any tabs?
	    cmp     ax,[di].len
	    je	    rtsad		    ; Nope, skip

            push    es			    ; Save string heap

	    ; adx = dxSpc + PSGetTextExtent(hdc, (hItem->name + tp + 1),
	    ;					 (hItem->len - tp - 1));
	    push    hdc
;	    lea     ax,[bx].strname
            mov     ax, word ptr lpString
	    add     ax,tp
	    inc     ax
            push    word ptr lpString+2
;	    push    ds
	    push    ax
	    mov     ax,[di].len
	    sub     ax,tp
	    dec     ax
	    push    ax
	    call    GetTextExtent

	    add     ax,dxSpc
	    mov     adx,ax

            pop     es			    ; Restore string heap

rtsad:
	    ; adx += xTab;
	    mov     ax,xTab
	    add     adx,ax

	    ; if (adx > maxWidth)
	    ;	  maxWidth = adx;
	    mov     ax,adx
	    cmp     ax,maxWidth
	    jbe     rtsae
	    mov     maxWidth,ax

rtsae:
	    ; Move on to next item.
	    add     di,size ITEM
	    inc     i

rtsfortest1:
	    ; Are we past iEnd?
	    mov     ax,iEnd
	    cmp     i,ax
	    jge     foo3		; Yup, exit
	    jmp     rtsforstart1	; Nope, continue loopy type stuff
rtsReturn2: jmps    rtsReturn

foo3:
	    ; maxWidth += oemWidth;
;	    mov     ax,oemInfoMono.oembmCheck.oemWidth
	    mov     ax,oemCheckWidth
	    add     maxWidth,ax

	    ; Get the index of the first item.
	    mov     ax,iBeg
	    call    index1

	    ; CX = maxWidth - hCount;
	    mov     cx,maxWidth
	    sub     cx,hCount

	    ; i = iBeg;
	    mov     ax,iBeg
	    mov     i,ax
	    jmps    rtsfortest2

	    ; Store CX in each item.
rtsforstart2:
	    ; pItem->cxItem = CX
	    mov     [di].itmCxItem,cx
	    add     di,size ITEM
	    inc     i

rtsfortest2:
	    ; Loop until (i > iEnd).
	    mov     ax,i
	    cmp     ax,iEnd
	    jb	    rtsforstart2

rtsReturn:
            push    0		;HWND
	    push    hdc
	    call    ReleaseDC  ;Call releasedc instead of internalreleasedc
                               ;since ds may not be correct

rtsEnd:
	    mov     ax,maxWidth 		; Return maxWidth
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  index1() -								    *
;*									    *
;*--------------------------------------------------------------------------*

; For menuItem indexing.  Takes itemNumber in AX and returns pItem in DI.

LabelNP <PUBLIC, index1>
        mov     cx,size ITEM
        mul     cx
	mov	di,[si].mnRgItems
        add     di,ax
	ret

sEnd %SEGNAME

end
