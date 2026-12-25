;****************************************************************************
;*									    *
;*  WINMGR3.ASM -							    *
;*									    *
;*	Moving and Sizing Routines					    *
;*									    *
;****************************************************************************

include user.inc

ExternFP <CopyRect>
ExternFP <IntersectRect>
ExternFP <DrawDragRect>

ExternD <ptMinTrack>
ExternD <ptMaxTrack>
ExternD <rcDrag>
ExternD <rcParent>
ExternW <hwndActive>
ExternW <cmd>

createSeg _%SEGNAME, %SEGNAME, byte, public, CODE

assumes cs,%SEGNAME
assumes ds,DATA

sBegin %SEGNAME

; The following globals are data tables in CS
ExternB rgimpiwx
ExternB rgimpiwy

;*--------------------------------------------------------------------------*
;*									    *
;*  SizeRect() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Match corner or side (defined by cmd) to pt.

cProc SizeRect, <NEAR, PUBLIC>,<si,di>
ParmD pt
LocalV rc, %size RECT
cBegin
	    ; CopyRect(&rc, &rcDrag);
	    lea     ax,rc		; Save rcDrag in rc so we can do
	    push    ss			;   a smart redraw later
	    push    ax
	    lea     ax,rcDrag
	    push    ds
	    push    ax
	    call    CopyRect

	    xor     cx,cx
	    dec     cx			; CX = -1

mrLoopTop:
	    ; Loop twice - once for rgimpwx[], once for rgimpwy[].
	    inc     cx
	    lea     bx,rgimpiwx
	    jcxz    @F
	    lea     bx,rgimpiwy
@@:
; We know what part of the rect we're moving based on what's in cmd. We
; use cmd as an index into rgimpiwx which tells us what part of the rect
; we're dragging.

	    ; Get the approriate array entry.
	    add     bx,cmd
	    mov     al,cs:[bx]		; AX = rgimpiw?[cmd]
	    cbw

	    ; Is it one of the entries we don't map (i.e. -1)?
	    or	    al,al
	    js	    mrLoopBottom	; Yup, loop again

	    mov     bx,cx
	    shl     bx,1
	    mov     di,bx		; DI = Appropriate mouse coord.
	    shl     al,1		; AX = Appropriate drag rect coord.

	    ; Get the appropriate mouse coordinate and map it into the
	    ; appropriate drag rectangle coordinate.
	    xmov    si,ax
	    mov     ax,word ptr [pt+di]
	    mov     [rc+si],ax

	    mov     di,si		; SI is the rect side we're moving.
	    xor     di,4		; DI is the rect side opposite this.

; Now check to see if we're below the min or above the max. Get the width
; of the rect in this direction (either x or y) and see if it's bad. If
; so, map the side we're moving to the min or max.

	    mov     ax,[rc+di]		; Get the rect difference and
	    mov     dx,[rc+si]		;   check it against the max and
	    test    di,4		;   min and parent window widths
	    jnz     mr250		; Make sure it's a signed value!
	    xchg    ax,dx
mr250:
	    sub     ax,dx

	    mov     dx,word ptr [ptMinTrack+bx] ; Check against min
	    cmp     ax,dx
	    jl	    mr300

	    mov     dx,word ptr [ptMaxTrack+bx] ; Check against max
	    cmp     ax,dx
	    jg	    mr300

; Only test for the parent's client boundary if we are a child window...
; Otherwise we are bound to the client of the desktop which causes strange
; drag problems.

	    TSTWF   hwndActive,WFCHILD
	    jz	    mrLoopBottom

	    ; Now see if we're extending beyond our parent's client rect.
	    push    ax			; Preserve the rect difference

	    ; Compute the size the rect can be expanded to in this direction.
	    mov     ax,word ptr [rcParent+si]
	    sub     ax,[rc+di]
	    cwd
	    xor     ax,dx
	    sub     ax,dx		; Get the absolute value of the width
	    mov     dx,ax
	    pop     ax			; Restore the rect difference

	    ; Is the width too large?
	    cmp     ax,dx
	    jle     mrLoopBottom	; Nope, loop


	    ; The width is invalid - map the side we're moving to the other
	    ; side +/- the width.
mr300:
	    test    di,4
	    jz	    mr400
	    neg     dx
mr400:
	    mov     ax,[rc+di]		; Pin the side we're moving to the
	    add     ax,dx		;   min or max
	    mov     [rc+si],ax

mrLoopBottom:
	    jcxz    mrLoopTop

	    ; DrawDragRect(&rc, 0);
	    lea     ax,rc
	    push    ss
	    push    ax
            xor     ax,ax
            push    ax    
	    call    DrawDragRect
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  MoveRect() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Move the rect to pt, make sure we're not going out of the parent rect.

cProc MoveRect, <NEAR, PUBLIC>

ParmD pt

LocalV rc, %size RECT
LocalV rcAnd, %size RECT

cBegin
	    lea     bx,rcDrag		    ; BX = pDragRect
	    mov     cx,[bx].rcRight
	    sub     cx,[bx].rcLeft	    ; CX = rcDrag.Right - rcDrag.Left
	    mov     dx,[bx].rcBottom
	    sub     dx,[bx].rcTop	    ; DX = rcDrag.Bottom - rcDrag.Top

	    ; rc.Left = pt.X;
	    lea     bx,rc
	    mov     ax,word ptr [pt].ptX    ; AX = pt.X
	    mov     ss:[bx].rcLeft,ax

	    ; CX += pt.X;
	    add     cx,ax

	    ; rc.Top = pt.Y;
	    mov     ax,word ptr [pt].ptY    ; AX = pt.Y
	    mov     ss:[bx].rcTop,ax

	    ; DX += pt.Y;
	    add     dx,ax

	    mov     ss:[bx].rcRight,cx
	    mov     ss:[bx].rcBottom,dx

	    ; Don't move the entire rectangle off the screen.
	    lea     ax,rcAnd
	    push    ss
	    push    ax
	    push    ss
	    push    bx
	    lea     ax,rcParent
	    push    ds
	    push    ax
	    call    IntersectRect
	    or	    ax,ax
	    jz	    mrExit

	    ; DrawDragRect(&rc, 0);
	    lea     bx,rc
	    push    ss
	    push    bx
            xor     ax,ax
            push    ax
	    call    DrawDragRect
mrExit:
cEnd


sEnd %SEGNAME

end
