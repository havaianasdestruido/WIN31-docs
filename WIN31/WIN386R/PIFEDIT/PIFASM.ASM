        title   pifasm.asm
?PLM = 1
?WIN = 1

.xlist
include cmacros.inc
.list

sBegin  DATA
sEnd    DATA

sBegin  CODE

assumes CS,CODE
assumes DS,DATA

externFP GetModuleUsage

ifdef DBCS
externFP IsDBCSLeadByte
endif

;**
;
; SetInitialMode - Set whether on WIN286 or WIN386
;
; ENTRY:
;	None
; EXIT:
;	AX == 0 if not WIN386
;	AX != 0 if WIN386
; USES:
;	C Standard
;
cProc	SetInitialMode,<PUBLIC,NEAR>

cBegin
	mov	ax,1600h
	int	2fH
	xor	ah,ah		; AX == 0 if not WIN386, AX != 0 if WIN386
cEnd

;**
;
; MemCopy - Copy a count of mem from one LPSTR to another
;
; ENTRY:
;	lpSrc  - Pointer to source
;	lpDst  - Pointer to dest
;	count  - Number of bytes to copy
; EXIT:
;	AX == 1
; USES:
;	C Standard
;
cProc	MemCopy,<PUBLIC,NEAR>,<ds,si,di>
	parmD	lpSrc
	parmD	lpDst
	parmW	count
cBegin
	lds	si,lpSrc
	les	di,lpDst
	mov	cx,count
	jcxz	MCDone
	cld
	rep	movsb
MCDone:
	xor	ax,ax
	inc	ax
cEnd

IFDEF DEBUG

cProc	int1,<PUBLIC,NEAR>

cBegin
	int	1
cEnd

ENDIF

;**
;
; delete - delete specified file
;
; ENTRY:
;	pchFile = Address of nul terminated file name to delete
; EXIT:
;	AX == 0 if file deleted
;	AX != 0 delete failed, AX id DOS error code
; USES:
;	C Standard
;
cProc	delete,<PUBLIC,NEAR>
        parmW   pchFile
cBegin
        mov     dx,pchFile
        mov     ah,41h
        int     21h
        jc      rmexit
        xor     ax,ax
rmexit:
cEnd


;**
;
; CountLines - Count the number of linefeeds (lines) in a string
;
;	A "LINE" is defined as a LINEFEED
;	The string is terminated by '*',CR
;
; ENTRY:
;	lpText = FAR Address of '*',CR terminated string to count lines of
; EXIT:
;	AX = # of lines
; USES:
;	C Standard
;
cProc	CountLines,<PUBLIC,NEAR>
        parmD   lpText
cBegin
ifdef DBCS
	les	si,lpText
	xor	cx,cx			; for LF count
CL1:
	lods	byte ptr es:[si]
	push	ax
	cCall	IsDBCSLeadByte,<ax>
	cmp	ax,0
	pop	ax
	jz	CL2			; if not lead byte
	inc	si			; skip tail byte
	jmp	CL1
CL2:
	cmp	al,10
	jnz	CL3			; if not LF
	inc	cx			; increse LF count
	jmp	CL1
CL3:
	cmp	al,'*'
	jnz	CL1			; if not '*'
	cmp	byte ptr es:[si+1],13
	jnz	CL1			; if not CR
	mov	ax,cx
else
        les     di,lpText
        xor     dx,dx
CL1:
        mov     al,10               ; lf
        mov     cx,-1
        repne   scasb
        inc     dx
        mov     ax,es:[di]
        cmp     al,'*'              ; terminate on a single *
        jne     CL1
        cmp     ah,13
        jne     CL1
        mov     ax,dx
endif
cEnd

sEnd

END

