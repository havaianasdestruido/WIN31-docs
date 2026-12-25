PAGE 58,132
;******************************************************************************
TITLE fixmmgr.asm - Fix up old broken MMGRs
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1992
;
;   Title:	fixmmgr.asm
;
;   Version:	1.00
;
;   Date:	03-Sep-1991
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   03-Sep-1991 ARR
;
;==============================================================================
.386p

	.xlist
	include realseg.inc
	include loader.inc
	include ldebug.inc
	include int2fapi.inc
	include arena.asm
	.list

W386INT2F MACRO service
	mov	ax, (W386_Int_Multiplex SHL 8) OR service
	int	W386_API_Int
	ENDM

_DATA	SEGMENT

Extrn LoadHi30Compat:byte

;
; DATA FOR PATCHING QEMM.
;
      ALIGN 4

QEMMInternalCall dd   0       ; Address of far routine which handles
			      ;   internal calls to QEMM

gdt87	      db      2 dup (8 dup (0))
	      dw      -1,0,9300h,0
	      dw      -1,0,9300h,0
	      db      2 dup (8 dup (0))

VCPIHead      db 24 dup (0)	      ; Used for the VCPI inherit map call
VCPITable     dd 400h dup (0)	      ; This is a reusable 4K buffer used
				      ;   for the VCPI inherit map call

QEMMDevNm     db      "QEMM386$",0    ;Character device name
EMMDevName    db      "EMMXXXX0",0    ;Character device name


;
; This is the name of the "fixup device" for QEMM. It is a device that is
;   part of 3.10 WIN386.EXE.
;
    PUBLIC  QEMMDevName
QEMMDevName   db      "*QEMMFIX",0

;
; BUG fix patches to QEMM 5.xx so that it doesn't HANG during startup.
;
old1first     equ 2d58h
old1last      equ 2e02h
old1	      db 09ch,0fah,003h,01ch,03bh,007h,09dh
old1lng 	      equ $-old1
new1	      db 090h,0fah,003h,01ch,03bh,007h,0fbh

old2first     equ 2ba7h
old2last      equ 2c47h
old2	      db 085h,0c9h,08ah
old2lng 	      equ $-old2
new2	      db 084h,0edh,088h

; This one fixes the EMB size being 16 times too big problem, which was
; already fixed in QEMM 5.12, so the code will not be found in that version!
old3first     equ 2b58h
old3last      equ 2bf8h
old3	      db 047h,002h,066h,0c1h,0e1h,004h
old3lng 	      equ $-old3
new3	      db 047h,002h,090h,090h,090h,090h

;
; following 6 QEMM 5.xx patches only if load old 1.0 loadhi driver for
; NOEMS config
;
old4first	equ 28bdh
old4last	equ 295dh
old4		db 00ah,003h,073h,006h,066h,005h
old4lng		equ $-old4
new4		db 00ah,003h,073h,000h,066h,005h

old5first	equ 2c30h
old5last	equ 2cdah
old5		db 0b8h,00ah,001h,081h,03eh
old5lng		equ $-old5
new5		db 0b8h,00ah,003h,039h,006h

old6first	equ 2c37h
old6last	equ 2ce1h
old6		db 00ah,003h,073h,047h
old6lng		equ $-old6
new6		db 073h,001h,037h,050h

old7first	equ 2c7eh
old7last	equ 2d28h
old7		db 000h,0b8h,000h,001h
old7lng		equ $-old7
new7		db 000h,058h,0b4h,001h

old8first	equ 2f4ah
old8last	equ 2ff4h
old8		db 00ah,003h,072h,002h
old8lng		equ $-old8
new8		db 00ah,003h,0ebh,002h

old9first	equ 26e1h
old9last	equ 2781h
old9		db 00ah,003h,073h,00bh,032h,0c0h
old9lng		equ $-old9
new9		db 00ah,003h,073h,002h,032h,0c0h

PATCH_DATA struc
      PD_START_OFF	      dw 0
      PD_BYTES_TO_SCAN	      dw 0
      PD_TARGET_LNG	      dw 0
      PD_OLD_PTR	      dw 0
      PD_NEW_PTR	      dw 0
PATCH_DATA ends

LongestSearch = 0

@ONEPATCH macro oldfirst,oldlast,oldlng,oldptr,newptr
      PATCH_DATA <oldfirst,oldlast-oldfirst+1,oldlng,oldptr,newptr>
      if (oldlast-oldfirst+oldlng) gt LongestSearch
	LongestSearch = (oldlast-oldfirst+oldlng)
      endif
      endm

even
PatchTable label byte
@ONEPATCH old1first,old1last,old1lng,old1,new1
@ONEPATCH old2first,old2last,old2lng,old2,new2
@ONEPATCH old3first,old3last,old3lng,old3,new3
EndPatchTable label byte
@ONEPATCH old4first,old4last,old4lng,old4,new4
@ONEPATCH old5first,old5last,old5lng,old5,new5
@ONEPATCH old6first,old6last,old6lng,old6,new6
@ONEPATCH old7first,old7last,old7lng,old7,new7
@ONEPATCH old8first,old8last,old8lng,old8,new8
@ONEPATCH old9first,old9last,old9lng,old9,new9
EndHackPatchTable label byte

even
SearchBuffer dw (LongestSearch+1)/2 dup (0)

;
; DATA for 386Max
;
QMAX_DEVICE_NAME db '386MAX$$', 0 ; IOCTL name for 386MAX device driver


INFO_STR struc			; IOCTL info returned by 386MAX.SYS
				; Note this is a stub for the real thing
INFO_SIGN db	 '      '	; 00-05:  Signature = '386MAX'
INFO_VER  db	 ?		; 06:	  QMAX version # (filled in by QMAX)
	  db	 '.'		; 07:
	  db	 ?		; 08:
	  db	 ?		; 09:
INFO_QMAX dw	 ?		; 0A-0B:   1 = Segment of QMAX (non-relocatable)
	  db	 (3Fh-0Ch+1) dup (?) ; 0C-3F:
INFO_CM3  dw	 0		; 40-41:  26 = CM3_FLAG
	  db	 (59h-42h+1) dup (?) ; 42-59:

INFO_STR ends			; End INFO_STR structure

.erre  LongestSearch GE (SIZE INFO_STR + 1)

@CM3_NOWIN3	 equ	0001h	; INFO_CM3.@CM3_NOWIN3 disables Windows support

@CTL_XFER	 equ	03h	; Transfer INFO variable

_DATA	ENDS


_TEXT	SEGMENT

Extrn	loaderData:byte

QEMM_Switch_Call    dd	0

ASSUME	CS:_TEXT, DS:DGROUP, ES:NOTHING

;******************************************************************************
; CheckPatchQEMM/CheckPatch386Max
; Perform fixup patches to old versions of the MMGRs we care about.
;
; WARNING: We HAVE NOT detected the CPU type yet. NO 286 or 386 instructions
;	   can be used until the associated MMGR is detected.
;
; ENTRY:
;     DS=DGROUP
;
; EXIT:
;     Carry Clear
;	MMGR detected patches performed if appropriate
;
;     Carry Set
;	  MMGR not detected
;
; USES:
;     FLAGS, HIGH 16 bits of 32 bit registers
;
;==============================================================================
	PUBLIC	CheckPatchQEMM

CheckPatchQEMM PROC NEAR

	cld
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	push	ds
	call	GetQEMMVersion
	cmp	ax,510h
	jae	short Skipx5		; This jump must be SHORT QEMM not around
	jmp	QEMMNoDriver

Skipx5:
	cmp	ax,600h
	ja	QEMMNoPISSet
	push	ax			; Save Version #
    ;
    ; QEMM 6.00 and 5.x have a big monster hiddeous bug in them when they
    ; are configured NOEMS or FRAME=NONE. They don't do the paging import,
    ; and UMBs don't get set up because the LoadHi VxD doesn't do it either
    ; in 6.00 and the LoadHi VxD isn't even loaded in 5.x. In this config
    ; we need to COERSE the QEMM LoadHi VxD into setting up the UMBs. Part
    ; of doing this is to "fake" a windows 3.00 start and call to the
    ; virtual mode disable function. The furthur patching required is done
    ; in Prot Mode by the VMM.
    ;
    ; First check for NOEMS by looking for the EMM driver, if it is present,
    ; this slime is not needed.
    ;
	mov	dx,offset DGROUP:EMMDevName
	mov	ax,3D00h
	int	21h
	jnc	short Got_EMM_Open
    ;
    ; Set slime flag passed up to Prot Mode
    ;
	pop	ax			; Recover Version #
	push	ax
	cmp	ax,600h
	je	short Set600Hack
	or	cs:[loaderData.Exit_Flags],EF_QEMM5xHack
	jmp	short HackSet

Set600Hack:
	or	cs:[loaderData.Exit_Flags],EF_QEMM60Hack
HackSet:
    ;
    ; Fake a 3.00 start stop to set up UMB data inside QEMM 6.00, 5.x
    ;
	xor	bx, bx
	mov	cx, bx
	mov	dx, bx			; dx = 0 means WIN386 starting
	mov	si, bx
	mov	di, 0300h		; Fake version 3.00
	mov	es, bx
	mov	ds, bx

	W386INT2F W386_Startup

	mov	word ptr cs:[QEMM_Switch_Call],si
	mov	word ptr cs:[QEMM_Switch_Call.2],ds
	pop	ax
	pop	ds			; Recover DGROUP
	push	ds
	push	ax
	cmp	dword ptr cs:[QEMM_Switch_Call],0
	jz	short NoDisabEnabCall
    ;
    ; Special cookie for 1.00 LOADHI VxD. As part of its instance
    ;	data analysis it looks at the old 3.00 InitData structure.
    ;	We wish to "fool" this code into thinking there is no
    ;	high instance data. The first check it does is that
    ;	the byte at offset 4Bh is == 1 (old location of NumVOLEnts).
    ;	We fool this check by pointing such that this byte is != 1
    ;	(we point at a 0 byte). Fix only needed for QEMM 5.x configured
    ;	NOEMS.
    ;
	test	cs:[loaderData.Exit_Flags],EF_QEMM5xHack
	jz	short NoOldLdHiVxD
	mov	di, ds
	movzx	edi, di
	shl	edi, 4
	mov	esi, OFFSET DGROUP:LoadHi30Compat
	add	esi, edi		; esi points to compat byte
	sub	esi, 04Bh		; Back down by old NumVOLEnts offset
NoOldLdHiVxD:
	pushf
	cli
	xor	ax,ax			; Virtual Mode Disable
	call	cs:[QEMM_Switch_Call]
	mov	ax,1			; Virtual Mode Enable
	call	cs:[QEMM_Switch_Call]
	popf
NoDisabEnabCall:
	xor	dx,dx			; dx = 0, WIN386 exit

	W386INT2F W386_Exit		; broadcast exit

	jmp	short NOEMM_ConfigDone

Got_EMM_Open:
    ;
    ; EMM driver is around, not NOEMS
    ;
	mov	bx,ax
	mov	ax,3E00h
	int	21h
NOEMM_ConfigDone:
	pop	ax			; Restore Version #
	pop	ds			; Recover DGROUP
	push	ds
	or	cs:[loaderData.Exit_Flags],EF_ResetPISVer
QEMMNoPISSet:
	cmp	ax,513h
	ja	short QEMMDriverNoPatch
	call	PatchQEMM
	or	cs:[loaderData.Exit_Flags],EF_IsPatQEMM
QEMMDriverNoPatch:
	clc
	jmp	short QEMMDone

QEMMNoDriver:
	stc
QEMMDone:
	pop	ds
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret

CheckPatchQEMM ENDP

; First function number (AH) to try to use
QOS_MEMMGR_PREFERRED_ID       equ     0d2h

; Subfunctions (AL) for external driver interface

QOS_MEMMGR_FIND_API   equ     00h
QOS_MEMMGR_CHECK_TYPE equ     01h

; Signature to check for presence (subfunc 0)
QOS_MEMMGR_BX_SIG     equ     'QD'
QOS_MEMMGR_CX_SIG     equ     'ME'
QOS_MEMMGR_DX_SIG     equ     'M0'

; Signature to respond to check for presence (subfunc 0)
QOS_MEMMGR_BX_RESPONSE	      equ     'ME'
QOS_MEMMGR_CX_RESPONSE	      equ     'MD'
QOS_MEMMGR_DX_RESPONSE	      equ     'VR'

; Signature to check for QEMM (subfunc 1)
QEMM_BX_SIG   equ     'QE'
QEMM_CX_SIG   equ     'MM'
QEMM_DX_SIG   equ     '42'

; Response from QEMM (subfunc 1)
QEMM_BX_RESPONSE equ  'OK'
; Returns in ES:DI the function entry point

QEMM_GET_VERSION      equ     3
	; Returns AX = version (in hex)
	;	  BX = version (as of version 1.2?)

;;;;QOSMemMgrID     db 0	  ; Patch to D2 if you want to avoid the
;;;;				  ;   weird available function searching

GetQEMMVersion proc near

	; -------------------------------
	; |  Returns:	AH = QEMM major version # (or 0)
	; |		AL = QEMM minor version # (in BCD)
	; -------------------------------

	mov	dx,OFFSET DGROUP:QEMMDevNm
	mov	ax,3D00h		; Is QEMM device around?
	int	21h
	jc	gqv_noqemm		; No
	mov	bx,ax
	mov	ax,4400h		; Is this really a device?
	int	21h
	jc	gqv_noqemmCls		; No
	test	dx,0080h
	jz	gqv_noqemmCls		; No
	mov	ax,3E00h
	int	21h
	mov	ax,352fh
	int	21h
	mov	cx,es
	jcxz	gqv_noqemm
;;;;	  mov	  ah,[QOSMemMgrID]
;;;;	  test	  ah,ah
;;;;	  jnz	  short gqv_check_id
	mov	ah,QOS_MEMMGR_PREFERRED_ID ; Else, check for a usable id
gqv_check_id:
	mov	al,QOS_MEMMGR_FIND_API
gqv_try_next:
	mov	bx,QOS_MEMMGR_BX_SIG
	mov	cx,QOS_MEMMGR_CX_SIG
	mov	dx,QOS_MEMMGR_DX_SIG
	push	ax
	push	ds
	int	2Fh
	mov	di,ax
	and	di,0FFh 		; And off high byte
	pop	ds
	pop	ax
	jz	short gqv_noqemm	; If no one responded, there is no one
	cmp	di,0FFh 		; Someone responded incorrectly?
	jne	short gqv_bump_func	; If so, cannot use this func
	cmp	bx,QOS_MEMMGR_BX_RESPONSE ; Signature matches?
	jne	short gqv_bump_func
	cmp	cx,QOS_MEMMGR_CX_RESPONSE
	jne	short gqv_bump_func
	cmp	dx,QOS_MEMMGR_DX_RESPONSE
	je	short gqv_check_qemm	; Use it if so
gqv_bump_func:
;;;;	  cmp	  [QOSMemMgrID],0	  ; This func was forced by user?
;;;;	  jne	  short gqv_noqemm	  ; If so, there is no one
	inc	ah			; Bump func byte
	jnz	short gqv_check_done	; Jump if not yet wrapped
	mov	ah,0C0h 		; Wrap down to 0C0h
gqv_check_done:
	cmp	ah,QOS_MEMMGR_PREFERRED_ID ; Wrapped back to start?
	jne	short gqv_try_next	; If not, try this func
gqv_noqemm:			      ; No one to cascade to, so set to IRET
	xor	ax,ax			; Else, no func available for XDMEM
	jmp	short GQVERDone

gqv_noqemmCls:
	mov	ax,3E00h
	int	21h
	jmp	short gqv_noqemm

gqv_check_qemm:
	mov	al,QOS_MEMMGR_CHECK_TYPE
	mov	bx,QEMM_BX_SIG
	mov	cx,QEMM_CX_SIG
	mov	dx,QEMM_DX_SIG
	int	2Fh
	cmp	bx,QEMM_BX_RESPONSE
	jne	short gqv_noqemm
	mov	word ptr [QEMMInternalCall+2],es
	mov	word ptr [QEMMInternalCall],di
	mov	bx,100h 		; Prime BX for QEMM 1.00
	mov	ah,QEMM_GET_VERSION
	call	[QEMMInternalCall]	; Rets:  BX = version
	xchg	ax,bx			; Version -> AX
GQVERDone:
	ret

GetQEMMVersion endp

ONE_K		      equ 1024
FOUR_K			      equ 1000h
ONE_MEG 		      equ (ONE_K*ONE_K)
BYTES_TO_INDEX		      equ 10  ; shift right, then AND with NOT 3
SEG_TO_BYTES	      equ 4   ; shift left

DESCRIPTOR struc
DESC_LIMIT    dw -1
BASE_0_15     dw 0
BASE_16_23    db 0
DESC_ACCESS   db 92h	      ; Access byte
DESC_GRAN     db 0	      ; Granularity byte
BASE_24_31    db 0
DESCRIPTOR ends

; Takes in EAX a linear address
; Takes in EDX the length (<= one meg)
; Takes in SI+BX a pointer to a DESCRIPTOR field
; Points that DESCRIPTOR to that address

PointDescriptor proc near

	push	edx
	dec	edx
	cmp	edx,ONE_MEG-1		; Can it be non-granular?
	ja	short PD1		; If not, assume already correct
	mov	DESC_LIMIT[si+bx],dx
	shr	edx,16
	and	DESC_GRAN[si+bx],040h	; Preserve Default bit
	or	DESC_GRAN[si+bx],dl	; Set limit 19..16
PD1:	mov	edx,eax
	mov	BASE_0_15[si+bx],dx
	shr	edx,16
	mov	BASE_16_23[si+bx],dl
	mov	BASE_24_31[si+bx],dh
	pop	edx
	ret

PointDescriptor endp

PointExtDescriptor proc near

	push	si
	mov	si,offset dgroup:gdt87
	call	PointDescriptor
	pop	si
	ret

PointExtDescriptor endp

QMoveMemory proc near

	pushad			; Phoenix BIOS fix
	push	ds
	push	fs		; Phoenix BIOS bombs these registers
	push	gs

	push	es
	inc	ecx
	shr	ecx,1
	mov	edx,ecx
	shl	edx,1
	mov	bx,10h
	mov	eax,esi
	call	PointExtDescriptor
	mov	bx,18h
	mov	eax,edi
	call	PointExtDescriptor
	mov	si,offset dgroup:gdt87
	push	ds
	pop	es

	mov	ah,87h
	int	15h
	pop	es

	pop	gs
	pop	fs
	pop	ds
	popad
	ret

QMoveMemory endp

CodeSearch proc near

	; -------------------------------
	; |  BX = length of data to match (must be <> 0)
	; |  CX = # of bytes in dest to search (must be <> 0) (updated)
	; |  DS:SI = data to search for
	; |  ES:DI = area to search (updated)
	; |  Rets:  ZF if found
	; |  Assumes DF up
	; |  Bombs AX
	; -------------------------------
	cld
	lods	byte ptr ds:[si]
CS_CHECK_MORE:
	repne	scas byte ptr es:[di]
	jne	short CS_DONE
	push	cx
	push	si
	push	di
	lea	cx,[bx-1]
	repe	cmps byte ptr ds:[si],es:[di]
	pop	di
	pop	si
	pop	cx
	jne	short CS_CHECK_MORE
CS_DONE:
	lahf
	dec	si
	dec	di
	sahf
	ret

CodeSearch endp

PatchQEMM proc near

	mov	si,offset dgroup:VCPIHead
	mov	di,offset dgroup:VCPITable
	push	ds
	pop	es
	mov	ax,0de01h
	int	67h
	mov	edx,offset dgroup:PatchTable
PQ_NEXT_PATCH:
	xor	edi,edi
	mov	di,ds
	shl	edi,SEG_TO_BYTES
	add	edi,offset dgroup:SearchBuffer
	mov	eax,dword ptr VCPIHead[2]
	and	eax,0ffffffh		; EAX = linear addr of QEMM code
	shr	eax,BYTES_TO_INDEX
	and	al,not 3		; EAX = index into page table of QEMM
	movzx	ebx,PD_START_OFF[edx]
	mov	ecx,ebx
	shr	ecx,BYTES_TO_INDEX
	and	cl,not 3		; ECX = index into QEMM of this offset
	add	eax,ecx
	mov	esi,VCPITable[eax]
	and	si,(not FOUR_K-1)	; ESI = physical addr in QEMM code
	and	bx,(FOUR_K-1)		; EBX = offset into 4K page
	add	esi,ebx 		; ESI = physical addr of search start
	push	esi			; Save physical addr of search start
	movzx	ecx,PD_BYTES_TO_SCAN[edx]
	add	cx,PD_TARGET_LNG[edx]	; ECX = total # of bytes to move
;;;;	  add	  ecx,ebx		  ; ECX = off in page of last byte to scan
;;;;; Check for crossing 4K unnecessary
;;;;	  cmp	  cx,FOUR_K		  ; Search crosses page?
;;;;	  jbe	  short PQ_MOVE_MEM
;;;;	  push	  ecx
;;;;	  mov	  ecx,FOUR_K
;;;;	  sub	  ecx,ebx
;;;;	  call	  QMoveMemory
;;;;	  mov	  esi,VCPITable[eax+4]	  ; Phys addr of next page
;;;;	  add	  edi,ecx		  ; Bump index in search buffer
;;;;	  pop	  ecx
;;;;	  xor	  ebx,ebx		  ; Point at start of page
;;;;	  sub	  ecx,FOUR_K		  ; ECX = # of bytes into page
;;;;PQ_MOVE_MEM:
;;;;	  sub	  ecx,ebx
	call	QMoveMemory
	mov	bx,PD_TARGET_LNG[edx]
	mov	cx,PD_BYTES_TO_SCAN[edx]
	mov	si,PD_OLD_PTR[edx]
	mov	edi,offset dgroup:SearchBuffer
	call	CodeSearch
	pop	esi			; Restore physical addr of search start
	jne	short PQ_NEXT		; Jump if not found
	push	esi			; Save physical addr of search start
	mov	si,PD_NEW_PTR[edx]	; SI = ptr to new data
	mov	cx,bx			; CX = length of new data
	push	di
	cld
	rep	movs byte ptr es:[di],ds:[si] ; Make patch locally
	db	67h			; Fix for 386 bug if you're using
	nop				;   a 32-bit segment
	pop	di
	test	di,1			; Odd-aligned?
	jz	short PQ_WORD_ALIGNED
	dec	di
	inc	bx
PQ_WORD_ALIGNED:
	xor	esi,esi
	mov	si,ds
	shl	esi,SEG_TO_BYTES
	add	esi,edi
	sub	edi,offset dgroup:SearchBuffer
	pop	eax			; Restore physical addr of search start
	add	edi,eax
	movzx	ecx,bx
; Check for crossing 4K unnecessary
	call	QMoveMemory		; Make patch in QEMM memory
PQ_NEXT:
	add	edx,SIZE PATCH_DATA
	test	cs:[loaderData.Exit_Flags],EF_QEMM5xHack
	jz	short NonHackPtch
	cmp	edx,offset dgroup:EndHackPatchTable
	jb	PQ_NEXT_PATCH
	jmp	short PQ_DONE

NonHackPtch:
	cmp	edx,offset dgroup:EndPatchTable
	jb	PQ_NEXT_PATCH
PQ_DONE:
	ret

PatchQEMM ENDP

	PUBLIC CheckPatch386Max
CheckPatch386Max PROC NEAR

	cld
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	push	ds
	call	Get3MaxVersion
	cmp	ax,510h
	jb	short No3MaxAround
	or	cs:[loaderData.Exit_Flags],EF_Is386Mx
	cmp	ax,510h
	je	short Not3MaxLdHi   ; 5.10 does not have LoadHi int 21 support
    ;
    ; ????, if there is LoadHi, is it comming from DOS (we support that)
    ;	or is it comming from 386Max (we don't support that because it
    ;	gets turned off when we disable 386Max).
    ;
	mov	si,ax		    ; Save 386Max version in SI
	mov	ax,3000h
	int	21h
	xchg	ah,al
	cmp	ax,0500h	    ; At least DOS 5.00?
	jb	short Is3MaxLdHi    ; No, must be 386Max LoadHi
	mov	ax,5802h
	stc
	int	21h
	jc	short Not3MaxLdHi   ; Get Link state failed, no load hi
	push	ax		    ; Save current link state in AL
	mov	ax,5803h
	xor	bx,bx
	inc	bx		    ; Link in arenas
	stc
	int	21h
	pop	ax		    ; recover prev link state
	jc	short Not3MaxLdHi   ; Link in failed, no load hi
	push	ax		    ; Save current link state in AL
	xor	di,di		    ; NOT 386Max load hi
	mov	ax,cs:[loaderData.loader_arena]
	inc	ax		    ; Point to WIN386 PSP
	mov	es,ax
	mov	ax,word ptr es:[2]  ; Point to arena after WIN386's
    ;
    ; the low mem wraith arena is handled in a very busted way in
    ;	QEMM 5.11 and 5.12, it replaces the last paragraph OF YOU!!!!!!
    ;	This broken hack of doom is fixed in 6.00.
    ;
	cmp	si,0512h	    ; 5.11 or 5.12?
	ja	short NoBogusAdjust ; No
	dec	ax		    ; Point at last para of WIN386 mem!!!
NoBogusAdjust:
	mov	es,ax
	cmp	es:[arena_signature],arena_signature_normal
	jne	short Not3MaxLdHiP
	cmp	es:[arena_owner],0FFFDh
	jne	short Not3MaxLdHiP
	inc	di		    ; Is 386Max load hi
Not3MaxLdHiP:
	pop	bx		    ; Prev link state in BL
	xor	bh,bh
	mov	ax,5803h
	int	21h		    ; Restore initial link state
	or	di,di		    ; 386Max LoadHi?
	jz	short Not3MaxLdHi   ; No.
Is3MaxLdHi:
	or	cs:[loaderData.Exit_Flags],EF_LIMuLdHi
Not3MaxLdHi:
	clc
	jmp	short CP3Max

No3MaxAround:
	stc
CP3Max:
	pop	ds
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret

CheckPatch386Max ENDP

Get3MaxVersion PROC NEAR

	 mov	 dx,offset DGROUP:QMAX_DEVICE_NAME ; DS:DX ==> '386MAX$$', 0
	 mov	 ax,3D02h	; Open file, R/W access
	 int	 21h		; DOS services
	 jc	 short g3v_no3Max
	 mov	 bx,ax		; Copy handle to DOS's favorite register

; Ensure it's a character device driver

	 mov	 ax,4400h	; Funtion code to get device info
	 int	 21h		; DOS services
	 jc	 short g3v_no3MaxCls
	 test	 dx,0080h	; Izit a device?
	 jz	 short g3v_no3MaxCls ; No
	 test	 dx,4000h	; Can it do IOCTL?
	 jz	 short g3v_no3MaxCls ; No

; Get QMAXINFO structure

	 mov	 [SearchBuffer],@CTL_XFER ; Mark as INFO transfer
	 mov	 ax,4402h	  ; Read from device
	 mov	 cx,size INFO_STR ; CX = # bytes to read for INFO structure
	 mov	 si,offset dgroup:SearchBuffer ; DS:DX ==> INFO_CTL
	 mov	 dx,si
	 int	 21h		  ; DOS services
	 jc	 short g3v_no3MaxCls

; We do not check that # of bytes read match # of bytes requested here
; because 386Max currently doesn't look at bytes requested and doesn't
; set bytes transfered.

	 lea	 si,[si+1]	  ; Point to data returned.

; Make sure it's really 386MAX and is of the correct version range

	 cmp	 word ptr [si.INFO_SIGN+0],'83' ; Our marker?
	 jne	 short g3v_no3MaxCls	; Not this time

	 cmp	 word ptr [si.INFO_SIGN+2],'M6' ; Our marker?
	 jne	 short g3v_no3MaxCls	; Not this time

	 cmp	 word ptr [si.INFO_SIGN+4],'XA' ; Our marker?
	 jne	 short g3v_no3MaxCls	; Not this time

; Get the 386MAX.SYS version # into a more convenient form

	 mov	 ax,word ptr [si.INFO_VER+2] ; Minor version #
	 sub	 ax,('0' shl 8) or '0' ; Remove ASCII digit bases
	 mov	 cl,4		; Shift count
	 shl	 al,cl		; Shift high-order minor digit to high nibble
	 or	 al,ah		; AL = minor version #s

	 mov	 ah,[si.INFO_VER+0] ; Major version digit
	 sub	 ah,'0' 	; Remove ASCII digit base

; AX is the version # in the form DX=0512h is 386MAX 5.12

	 push	 ax		; Save version #
	 mov	 ax,3E00h
	 int	 21h
	 pop	 ax		; Recover version #
G3VERDone:
	 ret

g3v_no3MaxCls:
	 mov	 ax,3E00h
	 int	 21h
g3v_no3Max:
	 xor	 ax,ax		; Return version 0 if not present
	 jmp	 short G3VERDone

Get3MaxVersion ENDP

_TEXT	ENDS

END
