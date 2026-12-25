        TITLE   DISKIO

?PLM = 1
include cmacros.inc

	externW	 RCIOERROR
	externFP RCMAPDOSERRORW

sBegin  CODE

ASSUMES CS,CODE

cProc   _LOPEN,<PUBLIC,FAR>
;	parmD	lpFilename
;	parmW	mode
cBegin  nogen
        mov     ch,3Dh          ; Open File
        db      0BBh
cEnd    nogen

cProc   _LCREAT,<PUBLIC,FAR>
;	parmD	lpFilename
;	parmW	attributes
cBegin  nogen
        mov     ch,3Ch          ; Create File

; Common code for open and creat functions. CH = function code
        mov     bx,sp
        push    ds
        mov     dx,ss:[bx+6]
        mov     ds,ss:[bx+8]
        mov     cl,ss:[bx+4]
        mov     ax,cx
        xor     ch,ch
        int     21h
        pop     ds
        jnc     lopen_ok
	push	ax
	call	RCMAPDOSERRORW
	mov	RCIOERROR,ax
        mov     ax,-1
	jmp	lopen_ret
lopen_ok:
	mov	RCIOERROR,0
lopen_ret:
        ret     6
cEnd    nogen


cProc   RCCLOSEFID,<PUBLIC,FAR>
;       parmW   fd
cBegin  nogen
        mov     bx,sp
        mov     bx,ss:[bx+4]
        mov     ah,3Eh              ; DOS file close function
        int     21h
	jnc	lclose_ok
	push	ax
	call	RCMAPDOSERRORW
	jmp	lclose_ret
lclose_ok:
	xor	ax,ax
lclose_ret:
	mov	RCIOERROR,ax
        ret     2
cEnd    nogen

cProc   LSEEKFID,<PUBLIC,FAR>
;   parmW   fh
;   parmD   fileOffset
;   parmW   mode
cBegin  nogen
        mov     bx,sp
        mov     dx,ss:[bx+6]
        mov     cx,ss:[bx+8]
        mov     ax,ss:[bx+4]
        mov     bx,ss:[bx+10]
        mov     ah,42h
        int     21h
        jnc     lseek_ok
	push	ax
	call	RCMAPDOSERRORW
	mov	RCIOERROR,ax
	mov	ax,-1
        cwd                         ; must return a long
	jmp	lseek_ret
lseek_ok:
	mov	RCIOERROR,0
lseek_ret:
        ret     8
cEnd    nogen

cProc   _LWRITE,<PUBLIC,FAR>
;       parmW   fh
;       parmD   lpBuf
;       parmW   bufsize
cBegin  nogen
        mov     cl,40h
        jmp     short _lrw
cEnd    nogen

cProc   _LREAD,<PUBLIC,FAR>
;       parmW   fh
;       parmD   lpBuf
;       parmW   bufsize
cBegin  nogen
        mov     cl,3fh
        errn$   _lrw
cEnd    nogen

; Common code for read and write functions. CL = function code
cProc   _lrw,<PUBLIC,FAR>
cBegin nogen
        mov     bx,sp
        push    ds
        mov     ah,cl                       ; read or write operation
        mov     cx,ss:[bx+4]                ; bufSize
        lds     dx,DWORD PTR ss:[bx+6]      ; lpBuf
        mov     bx,ss:[bx+10]               ; fh
        int     21h
        pop     ds
        jnc     lwrite_ok
	push	ax
	call	RCMAPDOSERRORW
	mov	RCIOERROR,ax
        mov     ax,-1
	jmp	lwrite_ret
lwrite_ok:
	mov	RCIOERROR,0
lwrite_ret:
        ret     8
cEnd    nogen


cProc   RCUNLINKFM,<PUBLIC,FAR>
        ParmD   qfd
cBegin
        push    ds
        mov     ah, 41h
        mov     dx, OFF_qfd
        mov     ds, SEG_qfd
        int     21h
        pop     ds
        jnc     lunlink_ok
	push	ax
	call	RCMAPDOSERRORW
        jmp     lunlnk_ret
lunlink_ok:
        xor     ax, ax
lunlnk_ret:
	mov	RCIOERROR,ax
cEnd

;************************************************************;
;                                                            ;
;         Function 59H: Get Extended Error Information       ;
;                                                            ;
;         WORD WExtendedError(qwErr,qbClass,qbAction,qbLocus);
;             QW qwErr;                                      ;
;             QB qbClass, qbAction, qbLocus;                 ;
;                                                            ;
;         Return value is same as *qwErr.                    ;
;                                                            ;
;************************************************************;
; from the MS-DOS encyclopedia

cProc   WExtendedError,PUBLIC,<ds,si,di>
parmDP  perr
parmDP  pclass
parmDP  paction
parmDP  plocus
cBegin
        push    ds              ; Save DS.
        xor     bx,bx
        mov     ah,59h          ; Set function code.
        int     21h             ; Request error info from MS-DOS.
        pop     ds              ; Restore DS.
	lds	si,perr		; loadDP  ds,si,perr   ;Get pointer to err.
        mov     [si],ax         ; Store err.
	lds	si, pclass	; loadDP  ds,si,pclass ;Get pointer to class.
        mov     [si],bh         ; Store class.
	lds	si,paction	; loadDP  ds,si,paction;Get pointer to action.
        mov     [si],bl         ; Store action.
        lds	si,plocus	;loadDP  ds,si,plocus  ; Get pointer to locus.
        mov     [si],ch         ; Store locus.
cEnd

sEnd    CODE

end
