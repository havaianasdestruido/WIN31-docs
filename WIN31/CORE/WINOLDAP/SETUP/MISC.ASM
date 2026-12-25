
; -------------------------------------------------------
;           INCLUDE FILE DEFINITIONS
; -------------------------------------------------------

.xlist
.sall
.list


VCPI	equ	1

if	VCPI

; vcpi version, presence
;
vcpiVER         =       0de00h
        ;
        ; input:
        ; return:       ah = 0, bl = vcpi minor revision, bh = major revision
        ;

VCPIINT         =       067h

RMvcpi  macro fCode
        ifnb    <fCode>
        mov     ax, fCode
        endif
        int     VCPIINT
        endm

endif

SYSINITVAR	struc
dpbhead		dd	?	;head of DPB-FAT list
sfthead		dd	?	;head of sft table list
pclockdev	dd	?	;pointer to clock dev
pcondev		dd	?	;pointer to console device
SYSINITVAR	ends

SFT	struc
sftlink		dd	?	;next sft table
sftCount	dw	?	;#entries
sftFile		db	?	
SFT	ends

SFT_MIN		equ	30

;----------------------------------------------------------------------------
;
; Alloc_Global
;
;	Entry:
;	 	BX = amount of global memory desired.
;		DS = _TEXT
;		AX = amount of offset we shouldn't blow away
;		     This memory is for the logo code, we have
;		     copied the logo code in between our code
;		     therefore, we can discard this.
;	Exit:
;		Carry clear if successful.
;		AX = entering ax + GlobalHeapSize + 1 + blow_before_alloc
;		     - blowaway
;
;		else Carry set, ax = error code, bx = largest available block
;		
;	Uses:
;		BX,CX,DX
;----------------------------------------------------------------------------

Alloc_Global	proc

	assume	ds:_TEXT

	mov	GMReserved,1
	or	bx,bx
	jnz	@F			;we require some global memory.
	mov	GMReserved,0
	mov	bx,offset blow_Before_alloc
	mov	ax,offset No_Global_Memory
	sub	ax,offset blowaway	
	clc
	jmp	Err_No_Mem		;misleading label.
@@:

; Blow away some code, otherwise we will alway fail
	
	push	bx
	push	ax

	push	cs
	pop	es				;es = cs

; should shift this calculation to win.asm


	mov	ax,offset blow_before_alloc
	mov	cl,4
	add	ax,15				;round off
	shr	ax,cl				;size in para.
	mov	bx,ax
	mov	ah, 4ah				;shrink
	int	21h				;

	pop	ax				;get back size to be saved
	pop	bx				;get back size to be alloc

	mov	ax, offset blow_before_alloc
	sub	ax, offset blowaway
	add	ax,10h				;for the arena header.

;******BUGBUG	Assume that bx0h+win.com < 64k

	mov	dx,bx
	mov	cl,4
	shl	dx,cl
	add	ax,dx				;size to be saved.	

	push	ax				;save ax in case of no error
	push	bx
	mov	ah,48h
	int	21h				;alllocate memory block
	pop	bx				;to store size of mem.
	jnc	@F
	pop	cx
	jmp	Err_No_Mem			;Cannot allocate.
@@:

;Now create the dummy arena header

	push	es

	mov	es,ax			;get seg es:[0] -> our memory.

	mov	es:[arena_signature],arena_signature_end
					;last block
	mov	es:[arena_owner],0	;No owner.
	dec	bx			;we have shaved off one para.
	mov	es:[arena_size],bx	;Size of block.
		
	mov	ax,es			;get back ax
	pop	es

	mov	arena_head,ax		;save arena header
	mov	AllocMethod,0		;allocmethod is normal.
	lea	di,gresSwitchInfo	;get switcher info
	mov	[di].GlobalHeapSize,bx	;save size of area.
	clc
	pop	ax

Err_No_Mem:

	ret
Alloc_Global	endp


;-------------------------------------------------------
;   strcpy      -- copy a null terminated string.
;
;   Input:  DS:SI       - pointer to source string
;           ES:DI       - pointer to destination buffer
;   Output: ES:DI       - pointer to end of destination string
;   Errors: none
;   Uses:   DI modified, all else preserved
;-------------------------------------------------------------

	public  strcpy

strcpy  proc   near

	push    ax
	push    si
stcp10: 
	lods    byte ptr ds:[si]
	stos    byte ptr es:[di]
	or      al,al
	jz     stcp11
	jmp	short stcp10
stcp11:
	dec     di
	pop     si
	pop     ax
	ret

strcpy  endp

; -------------------------------------------------------
;   ShrinkSmartDrv      -- This routine will attempt to free up
;       additional extended memory by shrinking the amount of
;       XMS used by an installed copy of SMARTDRV.SYS.
;
;
;   Input:  none
;   Output: none
;   Errors: none
;   Uses:   nono

	assume  ds:_TEXT,es:NOTHING,ss:_TEXT
	public  ShrinkSmartDrv

ShrinkSmartDrv  proc    near

; By and large, this code directly stolen from Win/386

	push	bp
	mov	bp,sp
	sub	sp,SIZE SD_IOCTL_Read

	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	

	lea     dx,SMRTDRVName
	mov     ax,3D02h
	int     21h			;open smartdrive device for read/write.
	jc      short DX_NoSmartShrink

	mov     bx,ax

	mov     ax,4400h
	int     21h			;get device info.
	jc      short DX_NoSmartShrinkCls	;some error
	test    dx,0080h	;reserved bit, probably means smartdrv present
	jz      short DX_NoSmartShrinkCls
	test    dx,4000h		;again reserved.	
	jz      short DX_NoSmartShrinkCls	;no shrinking required.

	lea     dx,[bp-SIZE SD_IOCTL_Read]	;get so many bytes of dev info.
	mov     cx,SIZE SD_IOCTL_Read
	mov     ax,4402h
	int     21h			;get smartdrv info ds:dx ->
	mov     si,dx			;ds:si -> device info.

	jc      short DX_NoSmartShrinkCls	;error.
	cmp     ax,cx			;bytes read cmp wanted to read.
	jne     short DX_NoSmartShrinkCls	;some error.

if      VCPI
	xor     cl,cl                           ; cl = EMS cache present
	mov     al,SD_CACHE_EMS

	test    ss:[si.SD_IR_Driver_Type],al    ; EMS cache?
	jz      novcpi                          ; No.
	push    bx
	RMvcpi  vcpiVER                  ; See if vcpi is available.
					 ; Real EMS returns error.
	pop     bx
	or      ah, ah                          ; AH = 0 means yes.
	jnz     novcpi                   ; No VCPI, cannot use EMS.
	mov     cl,SD_CACHE_EMS          ; SmartDrv is using VCPI mem.
novcpi:
	mov     al,SD_CACHE_XMS
	or      al,cl
	test    ss:[si.SD_IR_Driver_Type],al
else
	test    ss:[si.SD_IR_Driver_Type],SD_CACHE_XMS
endif
	jz      DX_NoSmartShrinkCls                ; No

	mov     ax,ss:[si.SD_IR_Current_Size]
	sub     ax,ss:[si.SD_IR_Min_Cache_Size]
	jbe     short DX_NoSmartShrinkCls

	mov     [SMRTDRVDelta.SD_I_W_FuncGS],SD_IOCTL_WR_Shrink_Cache
	mov     [SMRTDRVDelta.SD_I_W_GS_Size],ax
	mov     dx,offset SMRTDRVDelta
	mov     cx,SIZE SD_IOCTL_WR_GrwShrk
	mov     ax,4403h

	int     21h			;write data back.
	jc      short DX_SmartShrinkFailed ;error
	cmp     ax,cx			;actual xfer successful ?
	je      short DX_NoSmartShrinkCls	;yes.

DX_SmartShrinkFailed:
	mov     [SMRTDRVDelta.SD_I_W_GS_Size],0	;some error.

DX_NoSmartShrinkCls:
	mov     ax,3E00h		;close file handle.
	int     21h

DX_NoSmartShrink:

	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax

	
	mov	sp,bp
	pop	bp

	ret

ShrinkSmartDrv  endp

zap_entries	proc	near
	push	ds
	pop	dx			;we will compare with this.
	mov	cx,dx
	dec	dx			;go to arena.
	mov	ah,52h
	int	21h			;es:bx -> dos data
	sub	bx,2			;first arena
	mov	ax, es:[bx]
zaploop:
	cmp	ax,dx			;have we reached our arena ?
	jz	zap_entries_done
	mov	es, ax			;point to it.
	xor	di,di
	cmp	es:[di].arena_signature, arena_signature_end
	jz	Zap_entries_Done	;last block
	add	ax, es:[di].arena_size
	inc	ax			;for the arena.
	cmp	es:[di].arena_owner, 0	;is this free ?
	jnz	zaploop			;no
	mov	es:[di].arena_owner, cx	;we own it now!
	jmp	short zaploop		;continue.
zap_entries_done:
	push	ds
	pop	es
	ret
zap_entries	endp

;************************************************************************
; GrowSFTToMax:
;
; DESCRIPTION:	finds out the size of SF table block to be allocated.
;		Also initializes LastTableAddr (address of last block in
;		previous table and number of handles which will be added.
; ENTRY:	NONE
; EXIT:		NONE
; USES:		ax,bx,es,cx,dx
; ASSUMES:	DS = Data seg.
;************************************************************************
GrowSFTToMax	proc near

	mov	ah,52h
	int	21h				;get SYSVARS pointer
	xor	ax,ax				;ax will have the count.
	les	bx,es:[bx][sfthead]		;es:bx -> SFT table.
@@:
	add	ax,es:[bx][sftCount]		;accumulate
	cmp	word ptr es:[bx],-1		;end of chain ?
	jz	AddOneMoreSFTLink		;first word is -1.
	les	bx,es:[bx][sftlink]
	jmp	short @B	

AddOneMoreSFTLink:

	sub	ax,SFT_MIN
	jae	GrowSFTToMaxRet			;already enough
	neg	ax				;these many entries to be added
	mov	NewHandles,ax
	cmp	FileSize,0
	jne	SHORT FileSizeKnown
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	call	GetFileSize			; get file size
	mov	FileSize,ax
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
FileSizeKnown:
	mul	FileSize			;dx:ax has size.
	add	ax,(SIZE SFT) - 1		;size of initial header.
	add	ax,15				;resize to next para.
	mov	cl,4
	shr	ax,cl
	mov	NewTableSize,ax			;in paragraphs.
	mov	word ptr LastTableAddr,bx
	mov	word ptr LastTableAddr+2,es	;save the address.
	mov	cx,es:[bx]
	mov	word ptr LastTableDouble,cx
	mov	cx,es:[bx][2]
	mov	word ptr LastTableDouble+2,cx	;save the dword.
GrowSFTToMaxRet:

	ret
GrowSFTToMax endp
