title <dos system call interface>

.xlist
include cmacros.inc
.list

; The Following added for DOS findfirst/findnext support.  Added by 
; C. Stevens, Oct. 90

SetDTAAddress           equ 1Ah
GetDTAAddress		equ 2Fh
FindFirstFile		equ 4Eh
FindNextFile		equ 4Fh

;;;; createSeg   _TEXT,DOSUTILS,byte,public,CODE

createSeg   _TEXT,code,word,public,CODE

sBegin DATA
labelW  <PUBLIC,dosAX>
        globalB dosAL,?     ; Ax register.
        globalB dosAH,?
labelW  <PUBLIC,dosBX>
        globalB dosBL,?     ; Bx register.
        globalB dosBH,?
labelW  <PUBLIC,dosCX>
        globalB dosCL,?     ; Cx register.
        globalB dosCH,?
labelW  <PUBLIC,dosDX>
        globalB dosDL,?     ; Dx register.
        globalB dosDH,?
globalW dosSI,?
globalD Win386ShellAddr,?
globalD VPDAPIAddr,?
globalD VCDAPIAddr,?
globalD Func,?

sEnd    DATA

externFP    DOS3Call

;;; sBegin  DOSUTILS
;;; Assumes cs,DOSUTILS

sBegin code
Assumes cs, code

Assumes ds,DATA

cProc   doscall <PUBLIC,FAR>,<di,si>
cBegin
        mov     ax,dosax
        mov     bx,dosbx
        mov     cx,doscx
        mov     dx,dosdx
        clc
        int     21h
Assumes ds,DATA
        mov     dosax,ax
        mov     dosbx,bx
        mov     doscx,cx
        mov     dosdx,dx
        mov     ax,0
        jnc     bye
        not     ax
bye:
cEnd

if 0
;
; remove (pch) - remove a file
;   returns 0 or -1
;

cProc   Remove,<PUBLIC,FAR>
    parmD src
cBegin
        push    ds
        lds     dx,src
        mov     ah,41h
        int     21h
        jc      rmexit
        xor     ax,ax
rmexit:
        pop     ds
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  FileMove() -							    *
;*									    *
;*--------------------------------------------------------------------------*

;   Moves a file from one place to another on the same device.
;   Assumes both paths are unambiguous.
;
;   BOOL FAR PASCAL FileMove(PSTR pFrom, PSTR pTo);
;

cProc FileMove, <FAR, PUBLIC>, <DI>

parmW	pFrom
parmW	pTo

cBegin
	    push    ds
	    pop     es
	    mov     dx,pFrom
	    mov     di,pTo
	    mov     ah,56h		; DOS move
	    cCall   DOS3Call
	    jc	    fm_exit
	    sub     ax,ax		; Return 0 for success
fm_exit:
cEnd

endif


if 0
;
; InWin386 () - Test if currently running Win386
;   returns 0 indicating no, non-zero indicating yes
;

cProc   InWin386,<PUBLIC,FAR>
cBegin nogen
        mov     ax, 1600h         ;Is Win386 here?
        int     2Fh
        and     ax, 7Fh           ; Clear AH, top bit of AL
        cmp     ax, 7Fh           ; Special (wierd) Win286 return?
        jne     Win2X
        xor     ax, ax
Win2X:  
        ret     2
cEnd nogen


; Version check code unnecessary since Control Panel can't run in
; versions earlier than 3.00, but the code is shown below

;
; Get386Addr () - return function address in DX:AX
;
; On entry:    DevId =  Device ID
;
; On exit:     DX:AX = function address, 0:0 if no address returned.
;

cProc   Get386Addr,<PUBLIC,FAR>,<si,di>
  parmW DevId
cBegin
; Get the API entry point address

        xor     di, di
        mov     es, di
        mov     bx, DevId       ; Device ID
        mov     ax, 1684h
        int     2Fh
        mov     dx, es          ; Segment
        mov     ax, di          ; get out if no address returned
cEnd


cProc   Win386CallProc,<PUBLIC,FAR>,<si,di>
    parmD lpFunc
cBegin
        mov     ax, dosax                      ; SYS VM Flags
        mov     bx, dosbx                      ; SYS VM Background
        mov     cx, doscx                      ; SYS VM Foreground
        mov     si, dossi                      ; System Time Slice (msec)
        mov     dx, dosdx                      ; Entry Flag
        call               lpFunc              ; Call the function
        jc      CallFail
        mov     dosax, ax                      ; SYS VM Flags
        mov     dosbx, bx                      ; SYS VM Background
        mov     doscx, cx                      ; SYS VM Foreground
        mov     dossi, si                      ; System Time Slice (msec)
        mov     dosdx, 1                       ; Success
        jmp     CallExit
CallFail:
        mov     dosdx, 0
CallExit:
cEnd


cProc   GetFileTime,<PUBLIC,FAR>
        parmW   fh
cBegin
        mov     ax,5700h
        mov     bx,fh
        int     21h
        mov     ax,cx
cEnd

cProc   SetFileTime,<PUBLIC,FAR>
        parmW   fh
        parmD   time
cBegin
        mov     ax,5701h
        mov     bx,fh
        mov     cx,off_time
        mov     dx,seg_time
        int     21h
cEnd

endif

;*--------------------------------------------------------------------------*
;*									    *
;*  DosGetDTAAddress() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; Get the DOS DTA address and store it in lpGlobalDTA

cProc DosGetDTAAddress, <FAR, PUBLIC>

cBegin
	    mov     ah,GetDTAAddress
	    cCall   DOS3Call
	    mov     dx,es
	    mov     ax,bx
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  DosSetDTAAddress() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; Set the DOS DTA address to lpLocalDTA

cProc DosSetDTAAddress, <FAR, PUBLIC>

ParmD lpLocalDTA

cBegin
            push    ds
            push    dx

            mov     ds,word ptr lpLocalDTA+2
            mov     dx,word ptr lpLocalDTA
	    mov     ah,SetDTAAddress
	    cCall   DOS3Call

            pop     dx
            pop     ds
cEnd



;*--------------------------------------------------------------------------*
;*									    *
;*  DosFindFirst() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Get the first directory entry.

cProc DosFindFirst, <FAR, PUBLIC>, <SI, DI>

ParmD szFileSpec
ParmW attrib

cBegin
	    push    ds		    ; Save DS

	    mov     cx,attrib	    ; Find First File
	    lds     dx,szFileSpec   ; Path = szFileSpec
	    mov     ah,FindFirstFile
	    cCall   DOS3Call
	    jc	    fferr

	    mov     ax,1
	    jmp     short ffdone

fferr:
	    xor     ax,ax	    ; Return zero on error
ffdone:
	    pop     ds
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  DosFindNext() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc DosFindNext, <FAR, PUBLIC>, <SI, DI>

cBegin
	    push    ds		    ; Save DS

	    mov     ah,FindNextFile
	    cCall   DOS3Call
	    jc	    FNErr	    ; Exit on error

	    mov     ax,1
	    jmp     short FNExit
FNErr:
	    xor     ax,ax	    ; Return FALSE
FNExit:
	    pop     ds		    ; Restore DS
cEnd

if 0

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
	    cCall   DOS3Call
	    sub     ah,ah		; Zero out AH
cEnd


ifdef	DBCS
externFP	IsDBCSLeadByte
endif

;*--------------------------------------------------------------------------*
;*									    *
;*  SetCurrentDirectory() -						    *
;*									    *
;*									    *
;*  now this accpets lowercase						    *
;*--------------------------------------------------------------------------*

cProc SetCurrentDirectory, <FAR, PUBLIC>, <DS, DI>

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
	    or	    al, 60h		; convert to lower
	    sub     al, 'a'		; normalize to zero
	    push    ax
	    call    SetCurrentDrive
	    inc     di			; Move past the drive letter
	    inc     di			;   and colon
SCDNoDrive:
	    mov     dx,di
	    mov     ah,3Bh
	    cCall   DOS3Call
	    jc	    SCDExit		; Skip on error
	    xor     ax,ax		; Return FALSE if successful
SCDExit:
cEnd

endif


;;; sEnd    DOSUTILS

    sEnd    code

END
