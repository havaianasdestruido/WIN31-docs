title   winmouse.asm - mouse interrupt stuff

include user.inc

ifdef KOREA
include winnls.inc
endif

assumes cs,TEXT

sBegin  DATA
ExternW         rcScreen
sEnd    DATA

ExternFP        <OEMMoveCursor>
ExternFP        <CopyRect>

sBegin	TEXT

ExternNP        <SaveEvent>
ExternNP        <WakeSomeone>
ExternNP        <HqCur2ES, HqCur2DS>
ExternNP        <CalcBitPos>        ; in winevent.asm
ifdef KOREA
ExternNP        <WriteSysMsg>
endif

;===========================================================================
;
; Post a button up message for the specified VK.
;
cProc	PostButtonUp,<PUBLIC>,<SI,DI>
ParmW	vk
cBegin
	mov	ax,8004h
	mov	cx,vk
	cmp	cl,VK_LBUTTON
	jz	@F
	mov	al,10h
	cmp	cl,VK_RBUTTON
	jz	@F
	mov	al,40h
@@:
	mov	dx,_INTDS
	mov	es,dx
assumes es,INTDS
	mov	bx,es:[ptCursor].ptX
	mov	cx,es:[ptCursor].ptY
assumes es,NOTHING
	mov	dx,3		    ; 3 buttons.
	xor	si,si		    ; extraInfo = 0L
	xor	di,di

	call	far ptr mouse_event
cEnd

;============================================================================
;
;       Mouse interrupt event routine
;
;       Entry:  (ax) = flags:
;                 01h = mouse move
;                 02h = left button down
;                 04h = left button up
;                 08h = right button down
;                 10h = right button up
;		  20h = middle button down
;		  40h = middle button up
;               8000h = absolute move
;               (bx) = dX
;               (cx) = dY
;               (dx) = # of buttons, which is assumed to be 2.
;               (si) = extra info loword (should be null if none)
;		(di) = extra info hiword (should be null if none)
;
;       Exit:   None
;
;       Uses:   All registers
;
LabelFP <PUBLIC, mouse_event>
        push    si                      ; save si in case of stack switch
        push    ds

        push    ax
        mov     ax,_INTDS
        mov     ds,ax                   ; all variables here are in INTDS
        pop     ax
assumes ds,INTDS

ifdef KOREA
        push    dx
        push    cx
        push    bx
        push    ax

        and     al,00001010b    ;down mask
        or      al,al
        jz      nosend_final

; we must send keyup and keydown to WINNLS for clearing system queue
; and send keyup first because sometimes WM_LBUTTONDOWN message is missed
; if not.
        mov     ax,WM_KEYUP
        push    ax
        mov     ch,0
        mov     cl,VK_FINAL
        mov     dx,1
        call    WriteSysMsg
        pop     cx
        call    WakeSomeone

        mov     ax,WM_KEYDOWN
        push    ax
        mov     ch,0
        mov     cl,VK_FINAL
        mov     dx,1
        call    WriteSysMsg
        pop     cx
        call    WakeSomeone

nosend_final:
        pop     ax
        pop     bx
        pop     cx
        pop     dx
endif	;KOREA

ifndef PMODE
        cmp     word ptr [lpMouseStack+2],0   ; Do we switch stacks?
        je      mi1                     ; no...

        inc     [NestCount]
        cmp     [NestCount],1        ; first time in?
        jnz     mi1                  ; no, dont reset stack

        mov     word ptr [prevSSSP+2],ss
        mov     word ptr [prevSSSP  ],sp
        cli
        mov     ss,word ptr [lpMouseStack +2]
        mov     sp,word ptr [lpMouseStack]
        sti
mi1:
endif	; PMODE

        cmp     ds:[fEnableInput],0     ; if input disabled, skip this interrupt
        jz      mouseexit

        call    SetAsyncMouseStuff      ; modify AsyncKeyState table if needed

        push    ax                      ; push state flags
        push    bx                      ; save dx
        push    cx                      ; save dy

        xchg    ax,dx                   ; copy state flags to dx
        xchg    ax,cx                   ; stick button count into cx

        mov     ax,WM_LBUTTONDOWN       ; push possible left button stuff
        mov     bx,WM_RBUTTONDOWN       ;
        cmp     fSwapButtons,0
        jz      fsb100
        xchg    ax,bx                   ; swap L & R
fsb100:
        call    SaveBtn
        dec     cx
        jz      sb100

        shr     dx,1
        shr     dx,1
        xchg    ax,bx                   ; get "other" button msg in ax
        call    SaveBtn                 ; save possible button stuff
        dec     cx
        jz      sb100

        shr     dx,1
        shr     dx,1
        mov     ax,WM_MBUTTONDOWN
        call    SaveBtn                 ; save possible button stuff
sb100:
        pop     cx                      ; get back dy & dx
        pop     bx
        pop     ax                      ; get back state flags
        test    al,1                    ; Test for motion
        jnz     move                    ; yes, test for absolute

mouseexit:
        jmp     nomove                  ; No motion, done
move:
        ; Don't check for journal hook if we have a system modal window up
        cmp     ds:[hqSysModal],0
        jnz     doit
;
; If journalling, we certainly don't want to move the mouse.
;
	cmp	word ptr ds:[fJournalPlayback],0
        jnz     mouseexit
doit:
        or      ax,ax                   ; absolute move?
        jns     relative                ; no, then do relative stuff
        mov     ax,[cxScreenCS]
        mul     bx                      ; dx gets screen x coord
        mov     [ptTrueCursor].ptX,dx      ; save the new x position
        mov     ax,[cyScreenCS]
        mul     cx
        mov     [ptTrueCursor].ptY,dx   ; save the new y coord
        call    normalize0              ; clip the coord
        jmp     moved                   ; cursor did move

relative:

        ; At this point, bx = deltaX and cx = deltaY
        ;
        ; Now check for mouse acceleration.  If the delta's are greater than
        ; the specified threshold(s), apply the appropriate shift factor to
        ; the delta
        ;

        cmp     MouseSpeed,0            ; are we doing acceleration at all?
        je      move_x                  ; nope, don't even check

        mov     ax,bx                   ; Do the X first
        call    do_mouse_accel
        mov     bx,ax

        mov     ax,cx                   ; Now the Y
        call    do_mouse_accel
        mov     cx,ax

move_x:
        push    cx                      ; Save deltaY
        xor     cx,cx                   ; Clear motion flag
        or      bx,bx                   ; if no x change...
        jz      move_y                  ; go fast by doing nothing
        mov     ax,[cur_x_mickey]       ; get remainder from previous operation
        add     ax,bx                   ; add in the remainder
        cwd                             ; make it dx:ax
        mov     bx,[x_mickey_rate]      ; pixels = mickeys / mickey-pixel ratio
        idiv    bx
        add     ax,[ptTrueCursor].ptX   ; get new pixel location
        cmp     ax,[rcCursorClip].rcLeft  ; Make sure it is in range
        jge     move_x1
        mov     ax,[rcCursorClip].rcLeft
        xor     dx,dx                   ; remainder = 0

move_x1:
        cmp     ax,[rcCursorClip].rcRight
        jl      move_x2
        mov     ax,[rcCursorClip].rcRight
        dec     ax
        xor     dx,dx                   ; remainder = 0
move_x2:
        mov     [cur_x_mickey],dx       ; save the remaining mickeys
        mov     cx,ax
        xchg    [ptTrueCursor].ptX,ax   ; Update current position
        sub     cx,ax                   ; Save delta X in motion flag

move_y:
        pop     ax                      ; Get delta Y
        or      ax,ax                   ; if no x change...
        jz      move_xy                 ; ...go fast by doing nothing
        add     ax,[cur_y_mickey]       ; get remainder from previous operation

        xor     dx,dx                   ; "division by 1"

;;;     cwd                             ; make it dx:ax
;;;     mov     bx,[y_mickey_rate]      ; pixels = mickeys / mickey-pixel ratio
;;;     idiv    bx

        add     ax,[ptTrueCursor].ptY   ; get new pixel location
        cmp     ax,[rcCursorClip].rcTop ; Make sure it is in range
        jge     move_y1
        mov     ax,[rcCursorClip].rcTop
        xor     dx,dx                   ; remainder = 0

move_y1:
        cmp     ax,[rcCursorClip].rcBottom
        jl      move_y2
        mov     ax,[rcCursorClip].rcBottom
        dec     ax
        xor     dx,dx                   ; remainder = 0
move_y2:
        mov     bx,ax
        mov     [cur_y_mickey],dx       ; save the remaining mickeys
        xchg    [ptTrueCursor].ptY,ax   ; Update current position
        sub     bx,ax                   ; Save delta Y in motion flag
        or      cx,bx

move_xy:
        jcxz    nomove                  ; Done if cursor didn't move

moved:
        mov     ax,WM_MOUSEMOVE
        call    SaveMouseEvent               ; Save motion event

movit:
        push    [ptTrueCursor].ptX
        push    [ptTrueCursor].ptY
        call    OEMMoveCursor           ; Inform cursor code
nomove:

ifndef PMODE
        cmp     word ptr [lpMouseStack+2],0   ; Do we switch stacks?
        je      mi2                     ; no...

        cli                             ; disable interrupts in case of 8088 bug
        dec     [NestCount]             ; (should be ok since we'll do an iret soon)
        jnz     mi2
        mov     ss,word ptr [prevSSSP+2]
        mov     sp,word ptr [prevSSSP  ]
mi2:
endif	; PMODE

	pop	ds
        pop     si                      ; restore si too

assumes ds,DATA
        retf

;
; Set AsyncKeyState if needed
;
;       Entry:  (ax) = flags:
;                 02h = left button down
;                 04h = left button up
;                 08h = right button down
;                 10h = right button up
;		  20h = middle button down
;		  40h = middle button up

assumes ds,_INTDS

SetAsyncMouseStuff:
        test    al,07eh                 ; button transition?
        jz      sams6                   ; no buttons - return

        push    ax
        push    bx
        push    cx

        xor     ch,ch                   ; assume down

        test    al,06h                  ; Left button?
        jz      sams2
        mov     bl,VK_LBUTTON
        test    al,04h
        jz      sams3
        inc     ch                      ; up
        jmps    sams3
sams2:
        test    al,18h                  ; Right button?
        jz      sams7
        mov     bl,VK_RBUTTON
        test    al,10h
        jz      sams3
        inc     ch                      ; up
        jmps    sams3
sams7:
        test    al,60h                  ; middle button?
        jz      sams5
        mov     bl,VK_MBUTTON
        test    al,40h
        jz      sams3
        inc     ch                      ; up
sams3:
        mov     al,bl

        ;ch = 1 - up, 0 - down, al = VK_LBUTTON/VK_RBUTTON

        push    cx
        xor     ah,ah                   ; AX = Virtual Key Code
        call    CalcBitPos              ; BX = Key's byte index

        pop     cx

        ; Is the key going up or down?
        or      ch,ch
        jz      sams4

        ; Up, AND out the bits from the KeyState array.
        not     al
        and     byte ptr ds:[rgbAsyncKeyState+bx],al
        jmps    sams5
sams4:
        ; Down, OR in the bits into the KeyState array.
        or      al,ah
        or      byte ptr ds:[rgbAsyncKeyState+bx],al
sams5:
        pop     cx
        pop     bx
        pop     ax
sams6:
        ret

assumes ds,DATA

;
; Test for button transitions.  Preserves bx, cx, dx
;
SaveBtn:
        test    dl,02                    ; button down?
        jz      savebtn1
        call    SaveMouseEvent

savebtn1:
        test    dl,04                    ; button up?
        jz      savebexit
        inc     al
        errnz   WM_LBUTTONUP-WM_LBUTTONDOWN-1
        call    SaveMouseEvent
savebexit:
        ret


; Save mouse event.  Calls interrupt level hook if installed then calls
; SaveEvent.

SaveMouseEvent:
assumes ds,INTDS
        cmp     word ptr ds:[hwEventHook+2],0 ; Interrupt hook installed?
        jz      sme200

        ; Call the interrupt level hook
        lea     bx,sme100
ifdef userhimem
        add     bx, word ptr ds:[fffedelta]
endif
        push    cs
        push    bx                  ; Return address

        push    word ptr ds:[hwEventHook+2]
        push    word ptr ds:[hwEventHook]
        retf                        ; "call" the function
sme100:
        ; Check for carry to decide whether to trash this event ot not
	; Fix for Bug #2264 -- 08-10-90 --  SANKAR --
        jc      sme300              ; trash the event

sme200:
        call    SaveEvent           ; Add this event to the System queue
sme300:
        ret

assumes ds,DATA

;---------------------------------------------------------------------------
; do_mouse_accel
;   input:  ax : delta value to test
;   output: ax is new delta after acceleration
;
;       if abs(ax) > MouseThresh1
;           double ax
;       if abs(ax) > MouseThresh2 && MouseSpeed == 2
;           double ax again
;
;---------------------------------------------------------------------------

assumes ds,INTDS

do_mouse_accel:
        push    bx
        mov     bx,ax                   ; make a copy in bx
        or      ax,ax                   ; negaitve?
        jge     dma_1                   ; no..
        neg     ax                      ; Yes, negate the thing
dma_1:
        cmp     ax,MouseThresh1         ; Over the threshold?
        jbe     dma_exit                ; no - out the door
        shl     bx,1                    ; yes - double the delta
        cmp     ax,MouseThresh2         ; Over the second threshold?
        jbe     dma_exit                ; no - out
        cmp     MouseSpeed,2            ; doing dual acceleration?
        jne     dma_exit                ; no - out
        shl     bx,1                    ; yes - double again
dma_exit:
        mov     ax,bx                   ; replace in ax
        pop     bx
        ret

assumes ds,DATA


;====================================================================
;
; void ClipCursor(lprc)
; LPRECT lprc;
;
cProc	IClipCursor,<PUBLIC,FAR,LOADDS>,<SI, DI>
ParmD   lprc
cBegin
	lea	si,rcScreen	    ; ds:si = source rect
	mov	cx,seg_lprc	    ; if lprc is NULL, use rcScreen.
	jcxz	@F

	lds	si,lprc

@@:
	lea	di,rcCursorClip
	mov	ax,_INTDS
	mov	es,ax

        EnterCrit

	mov	cx,(size RECT)/2
	cld
	rep	movsw

        call    normalize0

        LeaveCrit
cEnd

cProc	IGetClipCursor,<PUBLIC,FAR,LOADDS>,<SI, DI>
ParmD   lprc
cBegin
	les	di,lprc

	lea	si,rcCursorClip
	mov	ax,_INTDS
	mov	ds,ax

        EnterCrit

	mov	cx,(size RECT)/2
	cld
	rep	movsw

        LeaveCrit
cEnd

;
; MIposition( X, Y ) - routine to change the current mouse position.
; Pass coordinates are forced to lie within the bounds of the current mouse
; clipping rectangle
;
LabelFP <PUBLIC, MIposition>
;ParmW   X
;ParmW   Y
cBegin  nogen
        pop     cx                  ; pop off return address
        pop     dx
        pop     bx                  ; get Y coord
        pop     ax                  ; get X coord
        push    dx                  ; replace return address
        push    cx
        EnterCrit
        call    normalize           ; Go update
        LeaveCrit
        push    ax
        push    bx
        call    OEMMoveCursor
        retf
;
; Routine to update new X,Y coordinate, after forcing it to lie within
; the current mouse clipping rectangle.  AX = X coordinate and BX =
; Y coordinate.  On exit, ptTrueCursor.x and ptTrueCursor.y updated to contain
; clipped coordinates.
;
normalize0:
        mov     ax,_INTDS
        mov     es,ax
assumes es,INTDS
        mov     ax,es:[ptTrueCursor].ptX
        mov     bx,es:[ptTrueCursor].ptY

normalize:
        push    ds                          ; save ds
        push    ax
        mov     ax,_INTDS
        mov     ds,ax
        pop     ax
assumes ds,INTDS
        cmp     ax,ds:[rcCursorClip].rcLeft
        jge     norm1
        mov     ax,ds:[rcCursorClip].rcLeft
norm1:
        cmp     ax,ds:[rcCursorClip].rcRight
        jl      norm2
        mov     ax,ds:[rcCursorClip].rcRight
        dec     ax                          ; rcRight is a max
norm2:
        mov     ds:[ptTrueCursor].ptX,ax    ; Update X coordinate

        cmp     bx,ds:[rcCursorClip].rcTop  ; Make sure Y is in range
        jge     norm3
        mov     bx,ds:[rcCursorClip].rcTop
norm3:
        cmp     bx,ds:[rcCursorClip].rcBottom
        jl      norm4
        mov     bx,ds:[rcCursorClip].rcBottom
        dec     bx                          ; rcBottom is a max
norm4:
        mov     ds:[ptTrueCursor].ptY,bx    ; Update Y coordinate

        xor     cx,cx                       ; zero fractions
        mov     ds:[cur_x_mickey],cx
        mov     ds:[cur_y_mickey],cx

        pop     ds
assumes ds,DATA
assumes es,NOTHING
        ret

;
; SetFMouseMoved
;
LabelFP <PUBLIC, SetFMouseMoved>
        mov     cx,_INTDS
        mov     es,cx
assumes es,INTDS
        mov     es:[fMouseMoved],TRUE
	mov	word ptr es:[dwMouseMoveExtraInfo], 0
	mov	word ptr es:[dwMouseMoveExtraInfo+2], 0
        mov     cx,WM_MOUSEMOVE
        call    WakeSomeone
assumes es,NOTHING
        retf

LabelFP <PUBLIC, GetMouseEventProc>
        mov     dx,cs
        mov     ax,offset mouse_event
        retf

sEnd	TEXT
End
