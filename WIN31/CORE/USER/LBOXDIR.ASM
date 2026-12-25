;****************************************************************************
;*									    *
;*  LBOXDIR.ASM -							    *
;*									    *
;*	Directory Listbox primatives					    *
;*									    *
;****************************************************************************

include user.inc

;=============================================================================

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE

sBegin %SEGNAME

assumes CS,%SEGNAME

;*--------------------------------------------------------------------------*
;*									    *
;*  FFirst() -								    *
;*									    *
;*--------------------------------------------------------------------------*

cProc FFirst, <NEAR, PUBLIC>,<si,di>

ParmD lpDest
ParmD szFileSpec
ParmW attrib

cBegin
	    push    ds
	    lds     dx,lpDest
	    mov     ah,1Ah	    ; Set DTA
	    int     21h

	    mov     cx,attrib	    ; Find First File
	    lds     dx,szFileSpec   ; Path = szFileSpec
	    mov     ah,4Eh
	    int     21h
	    jb	    ffdone
	    xor     ax,ax	    ; Return zero on error
ffdone:
	    pop     ds
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  FNext() -								    *
;*									    *
;*--------------------------------------------------------------------------*

cProc FNext, <NEAR, PUBLIC>,<si,di>

ParmD lpDest
ParmW attrib

cBegin
	    les     bx,lpDest	    ; ES:BX = lpDest
	    mov     dx,attrib	    ; DX = attrib
	    mov     ch,80H	    ; Set the 'Exclusive' attribute
FNLoop:
	    mov     ah,4Fh	    ; Find Next File
	    int     21h
	    jc	    FNExit	    ; Exit on error
	    mov     cl,es:[bx+15h]  ; CL = Next file's attribute
	    test    dx,cx	    ; Is the attrib the same (or 'exclusive')?
	    jz	    FNLoop	    ; Nope, keep going
	    xor     ax,ax	    ; Return FALSE
FNExit:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  GetCurrentDirectory() -						    *
;*									    *
;*--------------------------------------------------------------------------*
cProc GetCurrentDirectory, <NEAR, PUBLIC>, <SI, DI>

ParmD lpDest
ParmW Drive

cBegin
	    push    ds			; Preserve DS
	    les     di,lpDest		; ES:DI = lpDest
	    push    es
	    pop     ds			; DS:DI = lpDest
	    cld
	    mov     ax,Drive		; AX = Drive
	    or	    al,al		; Zero?
	    jnz     CDGotDrive		; Yup, skip
	    mov     ah,19h		; Get Current Disk
	    int     21h
	    inc     al			; Convert to logical drive number
CDGotDrive:
	    mov     dl,al		; DL = Logical Drive Number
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
;*  GetCurrentDrive() - 						    *
;*									    *
;*--------------------------------------------------------------------------*
cProc GetCurrentDrive, <NEAR, PUBLIC>,<si,di>

cBegin
	    mov     ah,19h		; Get Current Drive
	    int     21h
	    sub     ah,ah		; Zero out AH
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  SetCurrentDirectory() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc SetCurrentDirectory, <NEAR, PUBLIC>,<si,di>

ParmD lpDirName

cBegin
	    push    ds			; Preserve DS
	    lds     dx,lpDirName	; DS:DX = lpDirName
	    mov     ah,3Bh		; Change Current Directory
	    int     21h
	    jc	    SCDExit		; Skip on error
	    xor     ax,ax		; Return FALSE if successful
SCDExit:
	    pop     ds			; Restore DS
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  SetCurrentDrive() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

; Returns the number of drives in AX.

cProc SetCurrentDrive, <NEAR, PUBLIC>,<si,di>

ParmW Drive

cBegin
	    mov     dx,Drive
	    mov     ah,0Eh		; Set Current Drive
	    int     21h
	    sub     ah,ah		; Zero out AH
cEnd

sEnd %SEGNAME

end
