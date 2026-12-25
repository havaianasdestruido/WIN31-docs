;
;   shstart.asm -
;
;   Startup code for the shell DLL
;
memS = 1

?PLM = 1
?WIN = 1

.xlist
include cmacros.inc
.list

; DOS Calls
;
SelectDisk		equ 0Eh
FCBFindFirstFile	equ 11h
FCBFindNextFile 	equ 12h
FCBDeleteFile		equ 13h
FCBRenameFile		equ 17h
GetCurrentDisk		equ 19h
GetFileSize		equ 23h
GetDTAAddress		equ 2Fh
GetDiskFreeSpace	equ 36h
CreateDir		equ 39h
RemoveDir		equ 3Ah
ChangeCurrentDir	equ 3Bh
CreateFile		equ 3Ch
DeleteFile		equ 41h
GetSetFileAttributes	equ 43h
GetCurrentDir		equ 47h
FindFirstFile		equ 4Eh
FindNextFile		equ 4Fh
RenameFile		equ 56h


public	InitDLL

ExternFP    RInit	    ; Registration Init Function

?PLM=0                           ;'C'naming
externA  <_acrtused>             ;Ensures that Win DLL startup code is linked

?PLM=1
ExternFP    LocalInit

ExternFP    DOS3CALL	    ; Pmode int 21h

sBegin	code
assumes cs,code

;
;	Entry:	CX = size of heap
;		DI = module handle
;		DS = automatic data segment
;		ES:SI = address of command line (not used)
;
;	Exit:	ax = 0 if error
;
;	Uses:	ax,bx,cx,dx,es,flags

cProc	InitDLL, <FAR, PUBLIC>, <si, di>

include CONVDLL.INC

cBegin

    xor     ax,ax
    push    ax
    push    ax
    push    cx
    call    LocalInit

    push    di
    call    RInit

cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetCurrentDrive() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc GetCurrentDrive, <FAR, PUBLIC>

cBegin
	    mov     ah,GetCurrentDisk
	    cCall   DOS3Call
	    sub     ah,ah		; Zero out AH
cEnd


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
	    mov     ah,SelectDisk
	    cCall   DOS3Call
	    sub     ah,ah		; Zero out AH
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  GetCurrentDirectory() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc GetDirectory, <FAR, PUBLIC>, <SI, DI>

parmW wDrive
ParmD lpDest

cBegin
	    push    ds			; Preserve DS

	    mov     ax,wDrive
	    or	    al,al
	    jnz     GCDHaveDrive

	    call    GetCurrentDrive

	    inc     al			; Convert to logical drive number

GCDHaveDrive:
	    les     di,lpDest		; ES:DI = lpDest
	    push    es
	    pop     ds			; DS:DI = lpDest
	    cld

	    mov     dl,al		; DL = Logical Drive Number
	    add     al,'@'		; Convert to ASCII drive letter
	    stosb
	    mov     al,':'
	    stosb
	    mov     al,'\'		; Start string with a backslash
	    stosb
	    mov     byte ptr es:[di],0	; Null terminate in case of error
	    mov     si,di		; DS:SI = lpDest[1]
	    mov     ah,GetCurrentDir
	    cCall   DOS3Call
	    jc	    GCDExit		; Skip if error
	    xor     ax,ax		; Return FALSE if no error
GCDExit:
	    pop     ds			; Restore DS
cEnd

ifdef	DBCS
externFP	IsDBCSLeadByte
endif

;*--------------------------------------------------------------------------*
;*									    *
;*  SetCurrentDirectory() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc SetDirectory, <FAR, PUBLIC>, <DS, DI>

ParmD lpDirName

cBegin
	    lds     di,lpDirName	; DS:DI = lpDirName

	    ; Is there a drive designator?
ifdef	DBCS
	    mov     al, [di]		; fetch first byte of pathname
	    xor     ah,ah		; normalize
	    push    ax			;
	    cCall   IsDBCSLeadByte	; test if the char is DBCS lead byte..
	    test    ax,ax		; is it DBCS lead byte?
	    jne     SCDNoDrive		; jump if so
endif
	    cmp     byte ptr [di+1],':'
	    jne     SCDNoDrive		; Nope, continue
	    mov     al,byte ptr [di]	; Yup, change to that drive
	    sub     ah,ah
	    sub     al,'a'		; subtract off lower case
	    jnc     @F			; no carry
	    add     al, 'a'-'A' 	; if neg, add value to get it in range
@@:
	    push    ax
	    call    SetCurrentDrive
	    inc     di			; Move past the drive letter
	    inc     di			;   and colon
SCDNoDrive:
	    cmp     byte ptr [di], 0	; is it a drive only?
	    jz	    SCDOkExit		;
	    mov     dx,di
	    mov     ah,ChangeCurrentDir
	    cCall   DOS3Call
	    jc	    SCDExit		; Skip on error
SCDOkExit:
	    xor     ax,ax		; Return FALSE if successful
SCDExit:
cEnd


; DWORD GetEMSFree(lpSmartDrive)
; LPDWORD    lpSmartDrive
;

externFP GetCurPID


cProc	GetEMSFree,<PUBLIC, FAR>, <DI>
	parmD	lpSmartDrive

        localW  cbPage      ; bytes per page
        localW  cPageFree   ; free pages
        localW  cPageSD     ; pages smartdrive owns
cBegin
        mov     ax,5
        push    ax
        xor     ax,ax
        push    ax
        cCall   GetCurPID

        ; GetCurPID(5,0) = get expanded memory sizes
        ; AX = page size in paragraphs
        ; BX = free pages available
        ; CX = total pages smartdrv owns
        ; DX = total pages in system

        shl     ax,1            ; convert paragraphs to bytes
        shl     ax,1
        shl     ax,1
        shl     ax,1
        mov     cbPage,ax
        mov     cPageFree,bx
	mov	cPageSD,cx

	cmp	cx,-1
	jne	GEFMultSD
	mov	ax,cx
	mov	dx,cx
	jmp	short GEFStuffIt

GEFMultSD:
	mul	cPageSD 	; ax:di gets cbPage * cPageSD

GEFStuffIt:
	les	di,lpSmartDrive
	mov	es:[di],ax
	mov	es:[di+2],dx

        mov     ax,cbPage
        mul     cPageFree       ; ax:dx gets cbPage * cPageFree
cEnd


sEnd

_WEP SEGMENT WORD PUBLIC 'CODE'

EXTRN	WEPC:NEAR

	assume	cs:_WEP

PUBLIC	WEP

WEP	PROC

	push	ds
	mov	ax,_DATA
	push	ax
	call	WEPC
	pop	ds
	retf	2

WEP	ENDP

_WEP	ENDS

end InitDLL
