;****************************************************************************
;*									    *
;*  DOS.ASM -								    *
;*									    *
;*	Directory searching primatives					    *
;*									    *
;****************************************************************************

include cmacros.inc

;=============================================================================

createSeg _TEXT, TEXT, WORD, PUBLIC, CODE

sBegin TEXT

assumes CS,TEXT
assumes DS,DATA

;*--------------------------------------------------------------------------*
;*									    *
;*  SetCurrentDrive() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

; Returns the number of drives in AX.

cProc SetCurrentDrive, <FAR, PUBLIC>

ParmW Drive

cBegin
	    mov     dx,Drive
	    mov     ah,0Eh
	    int     21h
	    sub     ah,ah		; Zero out AH
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  SetCurrentDirectory() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc SetCurrentDirectory, <FAR, PUBLIC>

ParmD lpDirName

cBegin
	    push    ds			; Preserve DS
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

	    push    dx
	    cCall   SetCurrentDrive,<ax>
	    pop     dx
cdnodrive:
	    mov     ah,3Bh		; Change Current Directory
	    int     21h
	    jc	    SCDExit		; Skip on error
	    xor     ax,ax		; Return FALSE if successful
SCDExit:
	    pop     ds			; Restore DS
cEnd

sEnd TEXT

end
