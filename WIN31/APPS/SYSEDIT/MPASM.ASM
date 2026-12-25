        title   mpasm.asm

;****************************************************************/
;*     assembly code utilities                            */
;****************************************************************/

.xlist
include cmacros.inc
.list

GetSetFileAttributes equ 43h

sBegin  DATA
sEnd    DATA

sBegin  CODE

assumes CS,CODE
assumes DS,DATA

        extrn   DOS3Call : far

;---------------------------------------------
; _lrename rename a file
; 	syntax: _lrename(LPSTR oldFile, LPSTR newFile)
;   returns 0 or DOS error number
;---------------------------------------------

cProc   _lrename,<PUBLIC,FAR>,<di,si>
	parmD old
        parmD new
cBegin
        push    ds
        push    es
        lds     dx,old
        les     di,new
	mov     ah,56h
        call    DOS3Call
	jc      @F
	xor     ax,ax
@@:
        pop     es
        pop     ds
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetFileAttributes() - return DOS file attributes on a file              *
;*									    *
;*  History:                                                                *
;*  16 Jul 1991   clarkc - Added to check ReadOnly flag when saving files   *
;*--------------------------------------------------------------------------*

cProc GetFileAttributes, <FAR, PUBLIC>

ParmD lpszPath

cBegin
	    push    ds			; Preserve DS
	    lds     dx,lpszPath 	; DS:DI = lpszPath
	    mov     ah,GetSetFileAttributes
	    mov     al,0
	    cCall   DOS3Call
	    jc	    GFAErr
	    mov     ax,cx		; AX = attribute
	    jmp     short GFAExit	; Return attribute
GFAErr:     mov     ah,80h		; Return negative error code
GFAExit:
	    pop     ds			; Restore DS
cEnd

ifdef JAPAN

;*--------------------------------------------------------------------------*
;*									    *
;*  KKGetBootDrive() - return DOS boot drive (Called only Dos 4 and later)  *
;*									    *
;*--------------------------------------------------------------------------*

cProc	KKGetBootDrive,<PUBLIC,FAR>,<di,si>

cBegin
	mov	ax,3305h
	cCall   DOS3Call
	mov	al, dl
	xor	ah, ah
	dec	al
cEnd

endif

sEnd    CODE

end
