; QvCopy.asm:
;
; Copyright (C) TCS Corporation 1989.
; All Rights reserved.
;
; masm -Mx -Zi -DSEGNAME=????? asm.asm
;
; History
;   16-Sep-1990 RussPJ  Renamed QvCopy to QvAsmCopy, and replaced QvCopy
;                       with a C routine.  This is dead code and could
;                       be eliminated.

	TITLE ASM.ASM - asm code dude

;****************************************************************
;* QVCOPY.ASM                                                   *
;*								*
;****************************************************************
;

?PLM=1	    ; PASCAL Calling convention is DEFAULT
?WIN=1	    ; Windows calling convention
?386=0      ; Use 386 code?

.xlist
include cmacros.inc
include windows.inc
.list

        externA         __WinFlags      ; in KERNEL
        externA         __AHINCR        ; in KERNEL
        externA         __AHSHIFT	    ; in KERNEL

; The following structure should be used to access high and low
; words of a DWORD.  This means that "word ptr foo[2]" -> "foo.hi".

LONG    struc
lo      dw      ?
hi      dw      ?
LONG    ends

FARPOINTER      struc
off     dw      ?
sel     dw      ?
FARPOINTER      ends

; -------------------------------------------------------
;               DATA SEGMENT DECLARATIONS
; -------------------------------------------------------

ifndef SEGNAME
    SEGNAME equ <_TEXT>
endif

if ?386
    .386p
    createSeg %SEGNAME, CodeSeg, word, use16, CODE
else
    .286
    createSeg %SEGNAME, CodeSeg, word, public, CODE
endif

sBegin Data
sEnd Data

sBegin CodeSeg
assumes cs,CodeSeg
assumes ds,DATA

;---------------------------Public-Routine------------------------------;
; QvAsmCopy
;
;   copy memory
;
; Entry:
;	lpSrc	LPSTR to copy from
;	lpDst	LPSTR to copy to
;	cbMem	DWORD count of bytes to move
;
;	NOTE: overlapped copies will work iff lpSrc.sel == lpDst.sel
;
; Returns:
;       nothing
; Error Returns:
;	None
; Registers Preserved:
;       BP,DS,SI,DI
; Registers Destroyed:
;       AX,BX,CX,DX,FLAGS
; Calls:
;       nothing
; History:
;
;       Wed 04-Jan-1990 13:45:58 -by-  Todd Laney [ToddLa]
;	Created.
;-----------------------------------------------------------------------;

cProc QvAsmCopy,<FAR,PUBLIC,NODATA>,<>
;	 ParmD	 lpDst
;	 ParmD	 lpSrc
;	 ParmD	 cbMem
cBegin	<nogen>
	mov	ax,__WinFlags
	test	ax,WF_CPU286
	jnz	QvCopy286
	errn$	QvCopy386
cEnd <nogen>

cProc QvCopy386,<FAR,PUBLIC,NODATA>,<ds>
	ParmD	lpDst
	ParmD	lpSrc
	ParmD	cbMem
cBegin
	.386
	push	edi
	push	esi
	cld

	mov	ecx,cbMem
	jecxz	mc386_exit

	movzx	edi,di
	movzx	esi,si
	lds	si,lpSrc
	les	di,lpDst
;
; calculate differance of pointers in "selector" space
;
	mov	ax,si		; DX:AX = lpSrc
	mov	dx,ds

	mov	bx,es		; BX = selector of ptr B

        mov     cx,__AHSHIFT    ; number of selector bits per 64K 'segment'
        shr     dx,cl           ; linearize ptr A
        shr     bx,cl           ; linearize ptr B
;
; DX and BX contain normalized selectors
;
	sub	ax,di
        sbb     dx,bx           ; do long subtraction.

	mov	ecx,cbMem

        or      dx,dx
	jns	mc_copy_forward

	std
	add	edi,ecx
	dec	edi
	add	esi,ecx
	dec	esi

mc_copy_forward:
	rep	movs byte ptr es:[edi], byte ptr ds:[esi]

mc386_exit:
	cld
	pop	esi
	pop	edi
	.286
cEnd

cProc QvCopy286,<FAR,PUBLIC,NODATA>,<ds,si,di>
	ParmD	lpDst
	ParmD	lpSrc
  ParmD cbMem
cBegin
	mov	cx,cbMem.lo	; CX holds count
	or	cx,cx
	jnz	@f
	jmp	empty_copy
@@:
	lds	si,lpSrc	  ; DS:SI = src
	les	di,lpDst	  ; ES:DI = dst
;
; calculate differance of pointers in "selector" space
;
	mov	ax,si		; DX:AX = lpSrc
	mov	dx,ds

	mov	bx,es		; BX = selector of ptr B

        mov     cx,__AHSHIFT    ; number of selector bits per 64K 'segment'
        shr     dx,cl           ; linearize ptr A
        shr     bx,cl           ; linearize ptr B
;
; DX and BX contain normalized selectors
;
	sub	ax,di
        sbb     dx,bx           ; do long subtraction.

	mov	cx,cbMem.lo

        or      dx,dx
        jns     next

        sub     ax,cx
        sbb     dx,0
        jnc     next

        dec     cx

        add     si,cx
        jnc     cross1
;
        mov     ax,ds
        add     ax,__AHINCR
        mov     ds,ax           ; advance DS
;
cross1:
        add     di,cx
        jnc     cross2
;
        mov     ax,es
        add     ax,__AHINCR
        mov     es,ax           ; advance ES
cross2:
        inc     cx
;
;       DS:SI += Count
;       ES:DI += Count
;       While Count != 0 Do
;               Num = MIN(Count,SI,DI)
;               Reverse Copy "Num" Bytes from DS:SI to ES:DI
;                       (SI -= Num, DI -= Num)
;               Count -= Num
;               If Count == 0 Then
;                       BREAK
;               If SI == 0xFFFF Then
;                       DS -= __AHINCR
;               If DI == 0xFFFF Then
;                       ES -= __AHINCR
;
next_r:
        mov     ax,cx
        dec     ax

        sub     ax,di
        sbb     bx,bx
        and     ax,bx
        add     ax,di           ; AX = MIN(Count-1, 65535-DI)

        sub     ax,si
        sbb     bx,bx
        and     ax,bx
        add     ax,si
        inc     ax              ; AX = Num = MIN(Count,SI,DI)

        xchg    ax,cx
        sub     ax,cx           ; Count -= Num

        std
        rep     movsb           ; move the bytes
        cld

        xchg    ax,cx
        jcxz    done            ; If Count == 0 Then BREAK

        cmp     si,-1
        jnz     update_r
;
        mov     ax,ds
        sub     ax,__AHINCR
        mov     ds,ax           ; update DS if appropriate
update_r:
        cmp     di,-1
        jnz     next_r
;
        mov     ax,es
        sub     ax,__AHINCR
        mov     es,ax           ; update ES if appropriate
        jmp     next_r

;
;       While Count != 0 Do
;               If (Count + SI > 65536) OR (Count + DI > 65536) Then
;                       Num = Min(65536-SI, 65536-DI)
;               Else
;                       Num = Count
;               Copy "Num" Bytes from DS:SI to ES:DI (SI += Num, DI += Num)
;               Count -= Num
;               If Count == 0 Then
;                       BREAK
;               If SI == 0 Then
;                       DS += __AHINCR
;               If DI == 0 Then
;                       ES += __AHINCR
;
next:
        mov     ax,cx
        dec     ax

        mov     dx,di
        not     dx              ; AX = Count-1, DX = 65535-DI

        sub     ax,dx
        sbb     bx,bx
        and     ax,bx
        add     ax,dx           ; AX = MIN(Count-1, 65535-DI)

        mov     dx,si
        not     dx              ; DX = -SI

        sub     ax,dx
        sbb     bx,bx
        and     ax,bx
        add     ax,dx
        inc     ax              ; AX = Num = MIN(Count,65536-SI,65536-DI)

        xchg    ax,cx
        sub     ax,cx           ; Count -= Num

        shr     cx,1
        rep     movsw
        adc     cx,cx
        rep     movsb           ; move the bytes

        xchg    ax,cx
        jcxz    done            ; If Count == 0 Then BREAK

        or      si,si
        jnz     update
;
        mov     ax,ds
        add     ax,__AHINCR
        mov     ds,ax           ; update DS if appropriate
update:
        or      di,di
        jnz     next
;
        mov     ax,es
        add     ax,__AHINCR
        mov     es,ax           ; update ES if appropriate
        jmp     next
;
; Restore registers and return
;
done:
empty_copy:
cEnd

sEnd

sEnd CodeSeg
end

