;*
;*	COW : Character Oriented Windows
;*
;*	screen.asm : master screen control

	title	screen - Screen control code for CW

.xlist
        include dsucow.inc
	include	dsuscrn.inc		;* screen stuff
.list

;*****************************************************************************

axMax	EQU	80
ayMax	EQU	43

sBegin	DATA
    assumes DS,DGROUP

;* PUBLIC
externW <rgsa>			;* array of SA's
externW <gbUseMonoAttr>         ;* BOOL to force use of monochrome display

globalB	axMac,axMax		; Maximum column number
globalB	ayDrawing,ayNil		;* current drawing ay (for Mouse lockout).

globalB	caOld,caInit		;* old screen attribute
globalB	ayMac,0			; Maximum row number (start at 0)

globalW	fColorModeOld,0		;* last color mode
globalB	fWaitRetrace,1		; Need to wait for video retrace

globalB Vmode,?                 ; Storage to save old video mode.
globalB Rows,?                  ; Storage to save number of lines.
globalW CursorInf,?             ; Storage for saving cursor size.

;* PRIVATE *
staticB modeCga,0		;* CGA mode register
staticB modeEga,0		;* EGA mode register
staticW	psVideo,?		; Segment of video memory
staticW	axMacTimes2,axMax*2	;* for row modulus - WORD !!!

staticW CursorOn, ?             ; Storage for cursor size during setup exec.

sEnd	DATA

;*****************************************************************************

sBegin	SCREEN
    assumes CS,SCREEN
    assumes SS,DATA
    assumes DS,DATA

;*****************************************************************************
;*	* NOTE : screen init code must be fixed since calling a non-resident
;*	*  segment may call FInitScreenInternal() to set text mode to
;*	*  bring up a swap disk request (see kernel/ldseg.asm).
;*****************************************************************************


;************************ FInitScreenInternal **************************
;*	entry : n/a
;*	* Initialize the screen as needed
;*	* NOTE : this routine can be called ONLY ONCE.
;*	exit : n/a

cPublic FInitScreenInternal,<ATOMIC>,<SI,DI,ES,DS>
    parmW  SetVideoMode

    localV rgbBuff,40H		;* for info
cBegin	FInitScreenInternal

        mov     ah,03h                 ; Now lets get size of the cursor.
        xor     bx,bx
        int     10h
        mov     CursorOn,cx            ; Cursor size returned in CX.

	VideoRequest vreqGetState
	cmp	al,7			; monochrome?
	jne	graphics_display

;* Save video memory seg, cursor info, retrace flag.
        
        mov	psVideo,0b000H
	mov	fWaitRetrace,0
	mov	ayMac,25
        jmp     short setup_fin

graphics_display:
        test    SetVideoMode, 0ffffh
        jz      @f
	mov	al,3                    ; Must be in 80x25 char mode.
	VideoRequest vreqSetState
@@:

        ; Assume CGA at this point.

        mov	psVideo,0b800h		; use CGA - page 0
	mov	ax,25
	xchg	al,ayMac		;* set ayMac=25, ax = ayMacOld
	push	ax
	mov	al,30h
	xor	bx,bx
	xor	cx,cx
	xor	dx,dx			; dl == 0, (only EGA will change it)
	push	bp
	VideoRequest vreqGetInfo
	pop	bp
	pop	cx			;* ayMacOld
	cmp	dl,0
	jne	EGA_VGA  		;* it is a CGA
        jmp     short setup_fin

EGA_VGA:

;*	* EGA/VGA mode (cx = ayMacOld)
	mov	fWaitRetrace,0
;	mov	vparmCursorOn,0607H
	inc	dl
	mov	ayMac,dl
	jcxz	set_screen_size		;* no size set yet
	cmp	cl,dl
	je	set_screen_size
;*	* we must change screen size to be cl
	mov	ayMac,cl
;*	* if we want 25 line => ROM 8*14
	mov	al,11H
	cmp	cl,25
	jbe	change_screen_size
	inc	al			;* (al=12h) otherwise assume 8*8
change_screen_size:
	xor	bl,bl			;* block 0
	push	cx			;* cl = new size
	VideoRequest vreqCharGen
	pop	dx			;* dl = new size (I hope)

set_screen_size:	;* keep the current size
	cmp	dl,25
	je	setup_fin		;* 25 line mode EGA

;*

setup_fin:

        ; Now, we need to decide whether to use Monochrome or
        ; Color display attributes. To do this call SetDispAttributes.

        cCall SetDispAttributes

;*	* If PS/2 MCGA then change cursor info
	VideoRequestParm vreqGetDisplayCode,0
	cmp	al,1AH			;* function supported ?
	jne	not_ps2
;*	* it is a PS/2 machine
	cmp	bl,8
	jb	not_mga
;*	* set MCGA cursor
not_mga:
;*	* init PS/2 font
	lea	di,rgbBuff
	push	ss
	pop	es			;* ES:DI => 64 byte buffer
	xor	bx,bx			;* type 0
	VideoRequest vreqGetExtendedInfo
	cmp	al,1BH			;* function supported ?
	jne	dont_change_lines	;* ps/2 or not, don't change mode
	cmp	byte ptr es:[di+2AH],1	;* are we already in 350 line mode ?
	je	dont_change_lines
dont_change_lines:
not_ps2:

;*	* get EGA or compatible mode info (waste of time if CGA)
	mov	bl,10H			;* alternate select (get EGA info)
	VideoRequest vreqAlternateSelect
	and	bh,1			;* 0=> color
	jz	ega_color_mode
	mov	bh,22H			;* B&W mode
					;* (note: bit 20H not documented but
					;*  needed for IBM EGA).
ega_color_mode:
	mov	modeEga,bh

;*	* now set to first video page
	VideoRequestParm vreqSetActivePage,0

;*	* kludge to find the old screen attribute
	test	caOld,0ffh
	jnz	find_attr_end			;* already set
	xor	bx,bx
	VideoRequest vreqGetCursorPosition	;* DH:DL = position
	mov	al,axMac
	mul	dh
	xor	dh,dh
	add	ax,dx				;* ax = cursor screen offset
	shl	ax,1
	mov	bx,ax
	mov	es,psVideo
find_attr_loop:
	cmp	byte ptr es:[bx],' '		;* blank ?
	jnz	found_attr
	or	bx,bx
	jz	found_attr			;* top of screen
	sub	bx,2				;* back 1 more
	jmp	find_attr_loop

found_attr:
	mov	al,es:[bx+1]			;* get attribute
	mov	caOld,al
find_attr_end:

        mov     ah,03h                 ; Now lets get size of the cursor.
        xor     bx,bx
        int     10h
        mov     CursorOn,cx            ; Cursor size returned in CX.

cEnd	FInitScreenInternal

;****************************************************************************
;*
;* void SetDispAttributes(void);
;*
;* Function will decide whether the display we're running on can display
;* color or whether or not we should use the monochrome display attributes.
;*
;* ENTRY: None.
;*
;* EXIT: None.
;*
;* GLOBALS: Refers to the extern BOOL gbUseMonoAttr to see if the user wanted
;*          to force setup to user monochrome display attributes.
;*
;*
cProc   SetDispAttributes, <NEAR,ATOMIC>,<AX>
cBegin  SetDispAttributes 

        ;
        ; First, let's see if user is forcing the issue.
        ;
        mov     ax,gbUseMonoAttr
        or      ax,ax
        jz      NoCmdLineSwitch
        cCall   MonoAttributes
        jmp     short SetDispDone

NoCmdLineSwitch:
        ;
        ; No cmd line switch given so we need to determine for ourselves.
        ;
	VideoRequest vreqGetState
	cmp     al,7			; monochrome?
        jne     No_ModeVid7
        cCall   MonoAttributes
        jmp     short SetDispDone
        
No_ModeVid7:
        ;
        ; Even if video mode was not mode 7 we still may need to use the
        ; monochrome display attributes. The exception we know about is the
        ; Olivetti Indeginious display adapter, for this we need to check
        ; and see what kind of monitor is attached.
        ;
        cCall   fnLookOliBW
        or      ax,ax
        jz      no_Oli_BW
        cCall   MonoAttributes
        jmp     short SetDispDone

no_Oli_BW:
        ;
        ; We need to check for the Plasma Display type. This display will require
        ; that we switch to the monochrome display attributes.
        ;
        mov       dx, 017C6h            ; IDC Environment Register Port
        in        al, dx                ; Read Register
        cmp       al, 11100110b         ; Q: IDC signature?
        jnz       SetDispDone           ;   N: It is not an IDC
                                        ;   Y: It is an IDC
        cCall     MonoAttributes        ; We need to setup mono attributes.

SetDispDone:

cEnd    SetDispAttributes

;******* MonoAttributes ***************************************************
;*
;*  Function will transfer the monochrome screen attributes into the
;*  current screen attributes array of screen attributes.
;*
;*  Function is only called from FinitScreenInternal.
;*
;*	* Monochrome screen => we must convert SA's to monochrome form
;*	* will screw up any pre-initialized rgca pointers

cProc   MonoAttributes, <NEAR, ATOMIC>,<AX>
cBegin  MonoAttributes

        Assert	<caInit EQ 0>
	test	caOld,0ffh
	jnz	attr_setup_fin		;* already initialized
	mov	bx,dataOffset rgsa
	mov	cx,isaMax

init_loop_sa:
	mov	al,[bx].caMono
	mov	[bx].caSa,al
	add	bx,SIZE SA
	loop	init_loop_sa

attr_setup_fin:

;* Need to set bit 5 of the CRT control reg to 0 so that we can utilize
;* bit 7 of the background attribute for intensity and not blinking.

        mov 	ax,40h
        mov 	es,ax               ; load video BIOS data segment.
        mov 	dx,es:[63h]         ; Get address os 6845 controler.
        add 	dl,4                ; calculate address of 6845 control reg.
        mov 	al,es:[65h]         ; get value of ctr_mode_set
        and 	al,11011111b        ; mask bit 5 to 0.
        out 	dx,al               ; update the register.
        mov 	es:[65h],al         ; update the BIOS data area.

        mov   gbUseMonoAttr,1     ; Update global "were using mono attrib" flag.

cEnd    MonoAttributes

;****************************************************************************
;
; unsigned fnLookOliBW(void);
;
; Function will detect presemce of Olivetti PVC or Mono display.
;
;****************************************************************************

cProc   fnLookOliBW, <NEAR, PUBLIC>, <DX>
        localW  locvar1
cBegin  fnLookOliBW

        mov     locvar1,FALSE
        mov     dx,03dah
        in      al,dx
        and     al,11110110b      ; Strip off video retrace bits.
        cmp     al,0f6h           ; F6h indicates mono monitor attached.
        jne     OliBW_done
        mov     locvar1,TRUE

OliBW_done:
        mov     ax,locvar1

cEnd    fnLookOliBW

;********** EnableHardwareCursor **********
;*	entry : fOn : whether to turn cursor on or off
;*	* Turn hardware cursor on or off
;*

cPrivate EnableHardwareCursor,<ATOMIC>,<SI,DI,ES,DS>
    parmB fOn
cBegin	EnableHardwareCursor

; Now check
	mov	cx,2000H		; Assume Cursor OFF	
	test	fOn,0ffh
	jz	SetCursorOnOff
	mov	cx,CursorOn         	; No...Cursor ON

SetCursorOnOff:
	VideoRequest vreqSetCursorType

cEnd	EnableHardwareCursor

;*	* NOTE : FARPRIVATE since must be called by exit code.
cPrivate MoveCursorAxAy,<ATOMIC>
    parmB axCur
    parmB ayCur
cBegin	MoveCursorAxAy
	mov	bh,0
	mov	dh,ayCur
	mov	dl,axCur
	VideoRequest vreqSetCursorPosition
cEnd	MoveCursorAxAy

;********** SaveArc **********
;*	entry : axLeft, ayTop, axRight, ayBottom : rectangle
;*		lpb = buffer to save data in (assumed to be large enough).
;*	exit : n/a

    assumes DS,DATA

cPublic SaveArc,<ATOMIC>,<SI,DI,ES,DS>
    parmB  axLeft
    parmB  ayTop
    parmB  axRight
    parmB  ayBottom			;* also day
    parmD  lpb

cBegin	SaveArc

	AssertUp

	CalcCoord axLeft,ayTop

	mov	si,ax			; setup video as source
	les	di,lpb			; setup far destination

	mov	cl,axRight		; load cx with #columns
	sub	cl,axLeft
	xor	ch,ch

	mov	al,ayTop
	sub	ayBottom,al		;* day
	cld				; -- already cleared
	push	ds
	mov	ds,psVideo
    assumes ds,nothing

savearc_loop:
	push	si
	push	cx

	test	fWaitRetrace,0ffH	; see if can be done fast
	jnz	save_slow

	rep	movsw
save_next_row:

	pop	cx
	pop	si
	add	si,axMacTimes2		; point to next row
	dec	ayBottom		;* day
	jnz	savearc_loop

	pop	ds
        assumes ds,data

cEnd	SaveArc

;*	* Slow SAVE case
save_slow:
	mov	dx,portVideoStatus
save_slow_loop:
	WaitRetraceDefinite
	lodsw				;* load from screen
	sti
	stosw				;* save in buffer
	loop	save_slow_loop
	jmp	save_next_row


;********** RestoreArc **********
;*	entry : axLeft, ayTop, axRight, ayBottom : rectangle
;*		lpb => buffer to restore data from (assumed to be right size)
;*	exit : n/a

cPublic RestoreArc,<ATOMIC>,<SI,DI,ES,DS>
    parmB  axLeft
    parmB  ayTop				;* also used to save day
    parmB  axRight
    parmB  ayBottom
    parmD  lpb

cBegin	RestoreArc

	AssertUp

	CalcCoord axLeft,ayTop
	mov	di,ax
	mov	es,psVideo
	push	ds
	lds	si,lpb			; setup pb as source
        assumes ds,nothing
	
	mov	cl,axRight		; load cx with #columns
	sub	cl,axLeft
	xor	ch,ch

	mov	al,ayTop
	sub	ayBottom,al		;* ayBottom == day
	cld				; -- already cleared

restorearc_loop:
	push	cx
	push	di

	test	fWaitRetrace,0ffH	; see if can be done fast
	jnz	restore_slow

	rep	movsw
restore_next_row:

	pop	di
	pop	cx
	add	di,axMacTimes2		; point to next row
	dec	ayBottom		;* day
	jnz	restorearc_loop
	
	pop	ds			;* restore DS since part of far pointer

cEnd	RestoreArc

;*	* Slow RESTORE case

restore_slow:
	mov	dx,portVideoStatus
restore_slow_loop:
	lodsw				;* get old contents
	mov	bx,ax
	WaitRetraceDefinite
	mov	ax,bx
	stosw				;* store in video segment
	sti
	loop	restore_slow_loop
	jmp	restore_next_row


;*	* High level routines

;********** FillArc **********
;*	entry : axLeft, ayTop, axRight, ayBottom : rectangle to fill
;*		chFill	: fill character
;*		diCur	: draw info (HIBYTE = dm, LOBYTE = isa).
;*	* apply draw mode & data to specified rectangle
;*		D flag MUST BE CLEARED !!!
;*	exit : n/a

cPrivate FillArc,<ATOMIC>,<SI,DI,ES,DS>		;* PRIVATE
    parmB  axLeft
    parmB  ayTop 
    parmB  axRight 
    parmB  ayBottom			;* also day
    parmB  chFill
    parmW  diCur			;* draw info

    LocalW daxMax			;* line wrap value

cBegin	FillArc

	AssertUp

;*	* Find row count
	mov	al,ayTop
	sub	ayBottom,al		;* day
	jz	fill_end		;* no rows to fill

;*	* Find character count
	mov	cl,axRight
	sub	cl,axLeft
	jz	fill_end		;* no width to fill
	xor	ch,ch

;*	* Prepare for the fill
	PrepareDraw axLeft,ayTop	;* sets ES:DI
	mov	al,chFill		;* fill character
	mov	si,ax			;* lower byte of SI = character

fill_row_loop:
;*	* Perform Draw
	mov	dx,screenOffset mpdmnpfnDrawFR
	mov	bx,diCur
	Save	<cx,di>			;* cx = dax, di + start
	cCall	DoDraw			;* fill it in
	inc	ayDrawing		;* next row
	add	di,axMacTimes2		;* to next row
	dec	ayBottom		;* day
	jnz	fill_row_loop

	mov	ayDrawing,ayNil		;* clear ayDrawing first

fill_end:
	AssertUp

cEnd	FillArc


;********** TextOutAbs **********
;*	entry : axLeft, ayTop : start position
;*		pch	: pointer to string data
;*		cch	: # of characters
;*		diCur	: draw info (HIBYTE = dm, LOBYTE = isa).
;*	* apply draw mode & string data to 1 row of text
;*		D flag MUST BE CLEARED !!!
;*	exit : n/a

cPrivate TextOutAbs,<ATOMIC>,<SI,DI,ES,DS>
    parmB  axLeft
    parmB  ayTop
    parmD  pch  
    parmW  cch
    parmW  diCur			;* draw mode + isa

cBegin	TextOutAbs

	AssertUp

;*	* Prepare for the fill
	PrepareDraw axLeft,ayTop	;* sets ES:DI

	lds	si,pch			;* array

	mov	cx,cch

	mov	dx,screenOffset mpdmnpfnDrawTO
	mov	bx,diCur

	cCall	DoDraw			;* perform Text Out

	mov	ayDrawing,ayNil		;* clear ayDrawing first

textout_end:
	AssertUp

cEnd	TextOutAbs



;********** PutAxAyCh **********
;*	entry : axCur, ayCur : start position
;*		chPut	: character to put
;*		diCur	: draw info (HIBYTE = dm, LOBYTE = isa).
;*	* TextOutAbs for a single character
;*		D flag MUST BE CLEARED !!!
;*	exit : n/a

cPrivate PutAxAyCh,<ATOMIC>,<SI,DI,ES,DS>
    parmB axCur
    parmB ayCur
    parmB chPut
    parmW diCur
cBegin	PutAxAyCh

	AssertUp

	PrepareDraw axCur,ayCur	;* sets ES:DI
	lea	si,chPut
	mov	cx,1			;* 1 character TextOut

	mov	dx,screenOffset mpdmnpfnDrawTO
	mov	bx,diCur
	cCall	DoDraw			;* perform Text Out

	mov	ayDrawing,ayNil	        ;* clear ayDrawing first

put_ch_end:
	AssertUp

cEnd	PutAxAyCh


;*****************************************************************************

;*	* * * Drawing info tables * * *
;*	* Drawing routine table for TextOut
mpdmnpfnDrawTO:
	DW	TO_dmTFB	;* Normal
	DW	TO_dmT		;* Text only
	DW	InvalidMode	;* attribute only for TextOut => bogus
	DW	TO_dmF		;* foreground only N.I.
	DW	TO_dmB		;* background only N.I.
	DW	TO_dmTF		;* text & foreground
	DW	TO_dmTB		;* text & background N.I.
	DW	TO_dmTMb	;* Text Map background
	DW	TO_dmTMf	;* Text Map foreground N.I.
	DW	TO_dmMb		;* Map background N.I.
	DW	TO_dmMf		;* Map foreground
	DW	TO_dmMAttr	;* Map attribute: back & foreground

;*	* Drawing routine table for FillRectangle
mpdmnpfnDrawFR:
	DW	FR_dmTFB	;* Normal
	DW	FR_dmT		;* Text only
	DW	FR_dmFB		;* ca only
	DW	FR_dmF		;* foreground only
	DW	FR_dmB		;* background only
	DW	FR_dmTF		;* text & foreground N.I.
	DW	FR_dmTB		;* text & background N.I.
	DW	FR_dmTMb	;* Text Map background
	DW	FR_dmTMf	;* Text Map foreground N.I.
	DW	FR_dmMb		;* Map background
	DW	FR_dmMf		;* Map foreground
	DW	FR_dmMAttr	;* Map attribute: back & foreground N.I.

;********** DoDraw **********
;*	entry : ES:DI => screen location
;*		DX = pointer to table (mpdmnpfnDrawXX)
;*		CX = # of locations
;*		BX = di (drawing info) : BH = dm, BL = isa
;*		DS:SI => string (Text Out variant)
;*		LOBYTE(SI) = fill character (Fill Rectangle variant)
;*		D flag cleared !!
;*		ayDrawing set up !
;*	* Prepare & call draw routine
;*	exit : ES:DI => after last character/attrib munged over
;*	TRASHES SI !!!!

cProc	DoDraw,<NEAR,ATOMIC>,<BP>
cBegin	DoDraw

	AssertUp
	Assert <caSa EQ rgcaFill+1>	    ;* caSa MUST be in high byte

	jcxz	do_draw_end		    ;* trivial case

	Assert	<SIZE SA EQ 2>

        push    ds                          ;* save DS from TextOutAbs
        mov     ax, DGROUP                  ;* set up DS for table lookup
        mov     ds, ax

	mov	ah,bh			    ;* ah = dm
	xor	bh,bh
	shl	bx,1			    ;* bx = isa * sizeof(SA)
	add	bx,dataOffset rgsa	    ;* isa*2 + rgsa
	mov	bp,[bx].rgcaFill	    ;* bp = rgcaFill, bp(high) = caSa
	mov	bl,ah			    ;* bl = dm
	xor	bh,bh
	shl	bx,1			    ;* bx = dm * sizeof(PROC NEAR)
	add	bx,dx			    ;* bx = &mpdmnpfnDrawXX[dm]
	mov	bx,cs:[bx]		    ;* table look up procedure
					    ;* bx = npfn (near)
	mov	dx,portVideoStatus

        pop     ds                          ;* restore DS

	call	bx			    ;* call routine

do_draw_end:

cEnd	DoDraw

;*****************************************************************************

;********** Draw Routines **********
;*	entry : ES:DI => screen (character, attribute at +1)
;*		CX = # of operations
;*		AL = new character (Fill Only)
;*		DS:SI => string (TextOut Only)
;*		DX = portVideoStatus -- do not trash !! (not used for DOS5)
;*		BP = rgcaFill (for map modes only) or high byte = caSa
;*		D flag cleared
;*	available registers :
;*		BX = work register
;*		AL, AH = work (Trashed by StartDrawCrit !!)
;*	exit : n/a

DRAW_ROUTINES	PROC NEAR

;*	* TextOut Variants
TO_dmTFB:	;* Text + attributes
	lodsb
	mov	bx,bp				;* set bh = attribute
	mov	bl,al				;* set bl = character
	StartDrawCrit
	mov	ax,bx
	stosw					;* only time for 1 store
	EndDrawCrit
	loop	TO_dmTFB
	ret

TO_dmT:		;* Text only
	lodsb					;* get byte
	mov	bl,al
	StartDrawCrit
	mov	al,bl
	stosb
	EndDrawCrit
	inc	di
	loop	TO_dmT
	ret

TO_dmTF:	;* leave background alone
	mov	bh,ah
l1_tf:	lodsb
	mov	bx,bp				;* bh = attribute
	mov	bl,al
	StartDrawCrit
	mov	ah,es:[di+1]
	EndDrawCrit
	and	ah,0F0H
	or	bh,ah
	StartDrawCrit
	stosw
	EndDrawCrit
	loop	l1_tf
	ret

TO_dmTMb:	;* character + map background
	StartDrawCrit
	mov	bl,es:[di+1]
	EndDrawCrit
	lodsb					;* get character in AL
	and	bx,00F0H
	shr	bx,1
	shr	bx,1
	shr	bx,1
	shr	bx,1
	add	bx,bp
	mov	ah,ds:[bx]			;* look up new attribute
	mov	bx,ax
	StartDrawCrit
	mov	ax,bx
	stosw
	EndDrawCrit
	loop	TO_dmTMb
	ret

FR_dmMf:
TO_dmMf:		;* map foreground
	inc	di
	StartDrawCrit
	mov	bl,es:[di]
	EndDrawCrit
	and	bx,000FH
	add	bx,bp
	mov	bl,ds:[bx]			;* look up new attribute
	StartDrawCrit
	mov	al,bl
	stosb
	EndDrawCrit
	loop	TO_dmMf
	ret

TO_dmMAttr:		;* Map attribute: back & foreground
	inc	di
	StartDrawCrit
	mov	bl,es:[di]			;* get old attribute
	EndDrawCrit
	and	bx,000FH			;* mask to foreground
	add	bx,bp
	mov	bl,ds:[bx]			;* look up new foreground
	push	bx				;* save BL = new foreground

	StartDrawCrit
	mov	bl,es:[di]			;* get old attribute
	EndDrawCrit
	and	bx,00F0H			;* mask to background
	mov     cl,4
	shr	bx,cl
	add	bx,bp				;* bx = &rgca[background]
	add	bx,16				;* bg's follow fg's in array.

	StartDrawCrit
	pop	ax				;* restore AL = new fground
	or	al,ds:[bx]			;* Merge in new background
	stosb
	EndDrawCrit
	loop	TO_dmMAttr
	ret


;*	* Fill Rectangle Variants
FR_dmTFB:	                                ;* normal
	mov	ax,si				;* al = character
	mov	bx,bp				;* bh = attribute
	mov	bl,al				;* bx = ca:ch
FR_dmTFB_1:
	StartDrawCrit
	mov	ax,bx
	stosw					;* store one
	EndDrawCrit
	loop	FR_dmTFB_1
	ret

FR_dmT:		;* text only
	mov	bx,si				;* bl = character
	jmp	short FR_dmFB_1

FR_dmFB:	;* ca only
	mov	bx,bp				;* bh = attribute
	mov	bl,bh				;* bl = value to store
	inc	di				;* point to ca
FR_dmFB_1:
	StartDrawCrit
	mov	al,bl
	stosb					;* store one
	EndDrawCrit
	inc	di				;* to next ca
	loop	FR_dmFB_1
	ret

FR_dmB:	;* fill background only
	mov	bx,bp				;* bh = attribute
	and	bh,0F0H				;* change background only
	mov	bl,00FH				;* keep mask
	jmp	short FR_dmF_1

FR_dmF:	;* fill foreground only
	mov	bx,bp				;* bh = attribute
	and	bh,00FH				;* change foreground only
	mov	bl,0F0H				;* keep mask
FR_dmF_1:
	inc	di				;* point to ca
	push	bp				;* bp used for temp
FR_dmF_2:
	StartDrawCrit
	mov	al,es:[di]			;* get old background
	EndDrawCrit
	and	al,bl				;* keep half
	or	al,bh				;* replace half
	mov	bp,ax
	StartDrawCrit				;* trashes AX
	mov	ax,bp
	stosb
	EndDrawCrit
	inc	di
	loop	FR_dmF_2
	pop	bp				;* restored trashed bp
	ret

FR_dmTMb:	;* character + map background
	StartDrawCrit
	mov	bl,es:[di+1]			;* get old attribute
	EndDrawCrit
	and	bx,00F0H			;* mask background
	shr	bx,1
	shr	bx,1
	shr	bx,1
	shr	bx,1
	add	bx,bp				;* bx = &rgca[background]
	mov	ax,si				;* load character (into al)
	mov	ah,ds:[bx]			;* look up new attribute
	mov	bx,ax
	StartDrawCrit
	mov	ax,bx
	stosw
	EndDrawCrit
	loop	FR_dmTMb
	ret

FR_dmMb:	;* map background only
	inc	di				;* point to attribute
	StartDrawCrit
	mov	bl,es:[di]			;* get old attribute
	EndDrawCrit
	and	bx,00F0H			;* mask background
	shr	bx,1
	shr	bx,1
	shr	bx,1
	shr	bx,1
	add	bx,bp				;* bx = &rgca[background]
	mov	bl,ds:[bx]			;* look up new attribute
	StartDrawCrit
	mov	al,bl
	stosb
	EndDrawCrit
	loop	FR_dmMb
	ret

FR_dmMAttr:
        mov     ax,bp
        mov     al,ah

FR_dmMAttr_A:
        inc	di
        mov     bx,ax                           ;* Save AX !
	StartDrawCrit                           ;* Trashes AX !
        mov     ax,bx                           ;* Restore AX!
        stosb
	EndDrawCrit
	loop	FR_dmMAttr_A
	ret

;*	???? UNIMPLEMENTED !!!!!!
TO_dmF:
TO_dmB:
TO_dmTB:
TO_dmTMf:
TO_dmMb:
FR_dmTF:
FR_dmTB:
FR_dmTMf:

;??????

InvalidMode:
;IFDEF DEBUG
;	cCall	CowAssertFailed
;	DB	"Invalid draw mode $"
;ENDIF ;DEBUG
	ret

DRAW_ROUTINES	ENDP		;* all near

;********** EndScreen **********
;*	entry : n/a
;*	* Exit procedure - clear the screen
;*	* PRIVATE !! (far entry to be called by init code)
;*	exit : n/a

cPublic	EndScreen,<ATOMIC>			;* PRIVATE
cBegin	EndScreen

	mov	al,caOld
	mov	ah,al				;* duplicate for MONO
	xchg	ax,[rgsa]			;* change isa == 0
	push	ax				;* save old

	xor	ax,ax
	mov	bx,' '
	xor	cx,cx
	xor	dx,dx
	mov	cl,axMac
	mov	dl,ayMac
	cCall	FillArc,<ax,ax,cx,dx,bx,ax>	;* fill all with ' ' isaDefault

	pop	word ptr [rgsa]			;* restore old isaDefault

	xor	ax,ax
	cCall	MoveCursorAxAy,<ax,ax>		;* top of screen

	mov	al,1
	cCall	EnableHardwareCursor,<ax>

cEnd	EndScreen

;**************************************************************************
;*
;* fnSaveVideoMode - This function saves the number of lines currently
;*                   displayed. The information is saved in global storge
;*                   so that it can later be restored. The video mode along
;*                   with the cursor size is also saved so it can later be
;*                   restored.
;*
;* ENTRY: None
;* EXIT : None
;*
;*

cProc   fnSaveVideoMode,<FAR, PUBLIC>,<BP,BX,CX,DS,ES>
cBegin	fnSaveVideoMode

   mov  ah,0Fh                   ; function F
   int  10h                      ; transfer to bios.
   mov  Vmode,al                 ; Save video Mode.
   mov  ax,1130h                 ; int10 get current char generator info.
   xor  bx,bx                    ; BX,0 
   int  10h
   mov  Rows,dl                  ; save away number of rows.

   mov  ah,03h                   ; Now lets save the size of the cursor.
   xor  bx,bx
   int  10h
   mov  CursorInf,cx             ; Cursor size returned in CX.

cEnd    fnSaveVideoMode

;***************************************************************************
;*
;* fnRestoreVideoMode - This function restores the video mode to the state
;*                      it was in before setup was executed.
;*
;*
;* ENTRY: None
;* EXIT : None
;*
;***************************************************************************

cProc   fnRestoreVideoMode,<FAR, PUBLIC>,<BP,BX,DS,ES>
cBegin	fnRestoreVideoMode

   mov  ah,0                   ;function 0
   mov  al,Vmode               ;put attribute byte in al.
   int  10h                    ;transfer to bios.

   mov  ah,Rows
   cmp  ah,25
   jbe  short RestoreDone      ;If previously 43 line mode then
                               ;we need to restore that mode.
   mov	ax, 1112h              ; 8 X 8 char defs. Int 10 Func 11h
   mov	bl, 0
   mov	dl, Rows               ;Number lines, 2bh = 43 decimal.
   int	10h
   mov	ax, 1200h              ;Make sure print screen code
   mov	bl, 20h                ;will find correct number of rows
   int	10h                    ;to print.

RestoreDone:
   mov  ah,01h                 ; Now lets restore the cursor.
   mov  cx,CursorInf           ; Cursor size returned in CX.
   int  10h

cEnd    fnRestoreVideoMode

;***************************************************************************
;*                                                                         *
;*   fnSetVideoMode is called to set the system video mode.                *
;*   The function requires a mode parameter. This function returns         *
;*   nothing.                                                              *
;*                                                                         *
;*   Example Call:                                                         *
;*                                                                         *
;*   fnSetVideoMode(mode);                                                 *
;*                                                                         *
;***************************************************************************

;cPublic fnSetVideoMode,<PUBLIC>
;    parmB mode
;cBegin  fnSetVideoMode
;
;Int 10 function 0 bios video services.
;
;        mov ah,0                     ;function 0
;        mov al,mode                  ;put attribute byte in al.
;        int 10h                      ;transfer to bios.
;        
;cEnd    fnSetVideoMode

;***************************************************************************
;*                                                                         *
;*   Writeln function, designed to be called from small model .C           *
;*   Programs. This function is functionaly equivelent to puts()           *
;*   Uses Int 21h so it's not particularly fast but it beats printf        *
;*   for speed and size.                                                   *
;*                                                                         *
;*   Example Calls:                                                        *
;*                                                                         *
;*   writeln("Print out this text please !! ");                            *
;*   writeln(txtpointer);                                                  *
;*                                                                         *
;***************************************************************************

cPublic fnWriteln,<ATOMIC>
    parmDP npszStr
cBegin  fnWriteln

        mov si,npszStr                  ;Grab the string pointer
        mov ah,2                        ;print character function

next_char:

        mov dl,[si]                     ;Grab next char to be printed
        cmp dl,NULL                     ;is the char a NULL ?
        jz  done                        ;if yes then were done, exit.
        cmp dl,SLASH_N                  ;do they want a carriage return.
        jnz print_char                  ;no: printable char.
        mov dl,CR                       ;print CR
        int 21h
        mov dl,LF                       ;print LF
        int 21h        
        inc si
        mov dl,[si]
        jmp next_char

print_char:

        int 21h                         ;Print the next character.
        inc si
        jmp next_char

done:

cEnd  fnWriteln

;***************************************************************************
;*                                                                         *
;*   fnScroll is called to either scroll a peice of the screen up or down. *
;*   The last argument is the direction indicator. 6 = Up 7 = Down.        *
;*   The function requires an upper left and lower right set of coord's    *
;*   for the rectangle to be scrooled.                                     *
;*                                                                         *
;*   Returns: Nothing.                                                     *
;*                                                                         *
;*   Example Call:                                                         *
;*                                                                         *
;*   fnScroll(LEFTINFOMARG,First,RIGHTINFMARG,y,UP);                       *
;*                                                                         *
;***************************************************************************

cProc fnScroll,<FAR, PUBLIC>,<BP,DS,ES>
   parmB ux
   parmB uy
   parmB lx
   parmB ly
   parmB direction
   parmB Attribute
cBegin  fnScroll

;Use Int 10 func 6 and 7 to scrool.

        mov al,1                        ; Scroll 1 line.
        mov ch,uy                       ; Upper Y coord.
        mov cl,ux                       ; Upper X coord.
        mov dh,ly                       ; Lower Y coord.
        mov dl,lx                       ; Lower X coord.
        mov bh,Attribute                ; Load attribute byte.
        mov ah,direction                ; Direction (Up or Down).
        int 10h                         ; Call Bios.

cEnd    fnScroll

;***************************************************************************
;*                                                                         *
;*   fnPutCursor is called to place the cursor at a designated screen      *
;*   location. Location given in screen coordinateds (X, Y) (0-based).     *
;*                                                                         *
;*   Returns: Nothing.                                                     *
;*                                                                         *
;*   Example Call:                                                         *
;*                                                                         *
;*   fnPurCursor(x,y);                                                     *
;*                                                                         *
;***************************************************************************

cPublic fnPutCursor,<ATOMIC>
    parmB px
    parmB py
cBegin  fnPutCursor

;Int 10 function 2 bios video services.

        mov ah,2                        ;function 2
        mov bh,0                        ;video page zero.
        mov dl,px                       ;X coordinate in DL.
        mov dh,py                       ;Y coordinate in DH.
        int 10h                         ;Transfer to Bios Int 10.

cEnd    fnPutCursor

;*****************************************************************************

sEnd	SCREEN

	END


