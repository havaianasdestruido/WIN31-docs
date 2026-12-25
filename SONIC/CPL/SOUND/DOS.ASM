?PLM=1	    ; PASCAL Calling convention is DEFAULT
?WIN=0      ; Windows calling convention
PMODE=1

        .xlist
        include cmacros.inc
        .list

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

ifndef SEGNAME
    SEGNAME equ <_TEXT>
endif

createSeg %SEGNAME, CodeSeg, word, public, CODE

;=============================================================================

sBegin DATA

sEnd   DATA

;=============================================================================

sBegin CodeSeg

assumes CS,CodeSeg
assumes DS,DATA

;*--------------------------------------------------------------------------*
;*									    *
;*  GetCurrentDrive() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc GetCurrentDrive, <NEAR, PUBLIC>

cBegin
        mov     ah,19h              ; Get Current Drive
        int     21h
        sub     ah,ah               ; Zero out AH
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetCurrentDirectory() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc DosCwd, <NEAR, PUBLIC>, <SI, DI>

ParmD lpDest

cBegin
	    push    ds			; Preserve DS

	    call    GetCurrentDrive
	    mov     si,ax		; SI = Current drive

	    les     di,lpDest		; ES:DI = lpDest
	    push    es
	    pop     ds			; DS:DI = lpDest
	    cld
	    mov     ax,si		; AX = Current drive
	    inc     al			; Convert to logical drive number
	    mov     dl,al		; DL = Logical Drive Number
	    add     al,'@'		; Convert to ASCII drive letter
	    stosb
	    mov     al,':'
	    stosb
	    mov     al,'\'		; Start string with a backslash
	    stosb
	    mov     byte ptr es:[di],0	; Null terminate in case of error
	    mov     si,di		; DS:SI = lpDest[1]
	    mov     ah,47h		; Get Current Directory
	    int     21h
	    jc	    CDExit		; Skip if error
	    xor     ax,ax		; Return FALSE if no error
CDExit:
	    pop     ds			; Restore DS
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  SetCurrentDirectory() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc DosChDir, <NEAR, PUBLIC>, <ds>

ParmD lpDirName

cBegin
	    lds     dx,lpDirName	; DS:DX = lpDirName

	    mov     bx,dx
	    mov     ax,ds:[bx]
	    cmp     ah,':'
	    jnz     cdnodrive

	    ;
	    ;	    Convert drive letter to drive index
	    ;
	    or	    al,20h
	    sub     al,'a'
	    xor     ah,ah

            mov     cx,dx
            mov     dx,ax
	    mov     ah,0Eh		; Set Current Drive
	    int     21h
            jc      chdir_error
            mov     dx,cx

            inc     dx                  ; advance over drive and ':'
            inc     dx
cdnodrive:
            mov     bx,dx
            mov     al,ds:[bx]          ; treat "" as "."
            or      al,al
            jz      chdir_ok

	    mov     ah,3Bh		; Change Current Directory
            int     21h
            jc      chdir_error
chdir_ok:
            xor     ax,ax
            jz      chdir_exit
chdir_error:
            xor     ax,ax               ; Return (-1) if error
            dec     ax
chdir_exit:
cEnd


sEnd CodeSeg

end
