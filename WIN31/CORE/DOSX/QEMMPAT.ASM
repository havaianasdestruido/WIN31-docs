	name	QEMMPat

include segdefs.inc
include gendefs.inc

if VCPI

.286

ONE_K			equ 1024
FOUR_K			equ 1000h
ONE_MEG			equ (ONE_K*ONE_K)
BYTES_TO_INDEX		equ 10	; shift right, then AND with NOT 3
SEG_TO_BYTES		equ 4	; shift left

; First function number (AH) to try to use
QOS_MEMMGR_PREFERRED_ID	equ	0d2h

; Subfunctions (AL) for external driver interface

QOS_MEMMGR_FIND_API	equ	00h
QOS_MEMMGR_CHECK_TYPE	equ	01h

; Signature to check for presence (subfunc 0)
QOS_MEMMGR_BX_SIG	equ	'QD'
QOS_MEMMGR_CX_SIG	equ	'ME'
QOS_MEMMGR_DX_SIG	equ	'M0'

; Signature to respond to check for presence (subfunc 0)
QOS_MEMMGR_BX_RESPONSE	equ	'ME'
QOS_MEMMGR_CX_RESPONSE	equ	'MD'
QOS_MEMMGR_DX_RESPONSE	equ	'VR'

; Signature to check for QEMM (subfunc 1)
QEMM_BX_SIG	equ	'QE'
QEMM_CX_SIG	equ	'MM'
QEMM_DX_SIG	equ	'42'

; Response from QEMM (subfunc 1)
QEMM_BX_RESPONSE equ	'OK'
; Returns in ES:DI the function entry point

QEMM_GET_VERSION	equ	3
	; Returns AX = version (in hex)
	;	  BX = version (as of version 1.2?)

DXDATA  segment

QOSMemMgrID	db 0		; Patch to D2 if you want to avoid the
				;   weird available function searching
QEMMInternalCall dd 0		; Address of far routine which handles
				;   internal calls to QEMM
extrn	fQEMM:BYTE

DXDATA	ends

DXCODE  segment

; Patch to allow QEMM 5.10 and QEMM 5.11 to run Windows 3.1 standard mode
realoffset	equ 660h
oldrealbytes	db 055h,08bh,0ech,08bh,04eh,00ah,05dh,0b8h,003h,01bh,00eh,02eh
		db 0ffh,016h,012h,000h,059h,058h,073h,003h,0b9h,0ffh,0ffh
oldreallng	equ $-oldrealbytes
newrealbytes	db 059h,0f6h,0c2h,001h,074h,006h,081h,0ffh,00ah,003h,073h,00ah
		db 0b8h,003h,01bh,00eh,0e8h
newvarloc	dw ?
		db 080h,0d1h,000h,058h

	assume	cs:RGROUP,ds:DGROUP
GetQEMMVersion proc near

	; -------------------------------
	; |  Returns:	AH = QEMM major version # (or 0)
	; |		AL = QEMM minor version # (in BCD)
	; -------------------------------
	mov	ax,352fh
	int	21h
	mov	cx,es
	jcxz	gqv_noqemm
	mov	ah,QOSMemMgrID
	test	ah,ah
	jnz	short gqv_check_id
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
	and	di,0FFh			; And off high byte
	pop	ds
	pop	ax
	jz	short gqv_noqemm	; If no one responded, there is no one
	cmp	di,0FFh			; Someone responded incorrectly?
	jne	short gqv_bump_func	; If so, cannot use this func
	cmp	bx,QOS_MEMMGR_BX_RESPONSE ; Signature matches?
	jne	short gqv_bump_func
	cmp	cx,QOS_MEMMGR_CX_RESPONSE
	jne	short gqv_bump_func
	cmp	dx,QOS_MEMMGR_DX_RESPONSE
	je	short gqv_check_qemm	; Use it if so
gqv_bump_func:
	cmp	QOSMemMgrID,0		; This func was forced by user?
	jne	short gqv_noqemm	; If so, there is no one
	inc	ah			; Bump func byte
	jnz	short gqv_check_done	; Jump if not yet wrapped
	mov	ah,0C0h			; Wrap down to 0C0h
gqv_check_done:
	cmp	ah,QOS_MEMMGR_PREFERRED_ID ; Wrapped back to start?
	jne	short gqv_try_next	; If not, try this func
gqv_noqemm:				; No one to cascade to, so set to IRET
	xor	ax,ax			; Else, no func available for XDMEM
	ret
gqv_check_qemm:
	mov	al,QOS_MEMMGR_CHECK_TYPE
	mov	bx,QEMM_BX_SIG
	mov	cx,QEMM_CX_SIG
	mov	dx,QEMM_DX_SIG
	int	2Fh
	cmp	bx,QEMM_BX_RESPONSE
	jne	short gqv_noqemm
	mov	word ptr QEMMInternalCall+2,es
	mov	word ptr QEMMInternalCall,di
	mov	bx,100h			; Prime BX for QEMM 1.00
	mov	ah,QEMM_GET_VERSION
	call	QEMMInternalCall	; Rets:  BX = version
	xchg	ax,bx			; Version -> AX
	ret
GetQEMMVersion endp

PatchRealMode proc
	les	di,QEMMInternalCall
	push	ds
	push	cs
	pop	ds
	assume	DS:NOTHING
	lea	ax,[di-673h]
	mov	newvarloc,ax
	mov	di,realoffset
	mov	si,offset RGROUP:oldrealbytes
	mov	cx,oldreallng
	push	cx
	push	di
	repe	cmps byte ptr ds:[si],es:[di]
	pop	di
	pop	cx
	jne	PRM_DONE
	rep	movs byte ptr es:[di],ds:[si] ; Make patch
PRM_DONE:
	pop	ds
	assume	DS:DGROUP
	ret
PatchRealMode endp

	public	PatchQEMM386
PatchQEMM386 proc near
	call	GetQEMMVersion
	or	ax,ax
	jz	M_DONE
	inc	fQEMM
	cmp	ax,510h
	jb	M_DONE
	cmp	ax,511h
	ja	M_DONE
	push	ax		; Return QEMM version number in AX.
	call	PatchRealMode
	pop	ax
M_DONE:
	ret
PatchQEMM386 endp

DXCODE	ends

endif ;VCPI
	end
