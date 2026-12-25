;; the routines in here are mostly duplicates.  they should be
;; replaced with the calls in DOSCALL.ASM

;****************************************************************************
;
; dos.asm - Assembly language interface to DOS calls.
;
;****************************************************************************

?PLM=1      ; PASCAL calling convention.
?WIN=1      ; Windows prolog / epilog.
?386=0      ; Don't generate 386 instructions.

include cmacros.inc

;****************************************************************************

createSeg PRN_TEXT, PRN_TEXT, WORD, PUBLIC, CODE

sBegin PRN_TEXT

assumes CS, PRN_TEXT
assumes DS, DATA

;----------------------------------------------------------------------------
;
; int FAR PASCAL OEMInfDosFindFirst(LPFCB lpfcb, LPSTR szFileSpec, WORD attr);
;
;----------------------------------------------------------------------------

; Get the first directory entry.

cProc OEMInfDosFindFirst, <FAR, PUBLIC>

ParmD lpDest
ParmD szFileSpec
ParmW attrib

cBegin
        push    ds
        lds     dx,lpDest
        mov     ah,1Ah          ; Set DTA
        int     21h

        mov     cx,attrib       ; Find First File
        lds     dx,szFileSpec   ; Path = szFileSpec
        mov     ah,4Eh
        int     21h
        jc      fferr
        mov     ax,1
        jmp     short ffdone

fferr:
        xor     ax,ax           ; Return zero on error
ffdone:
        pop     ds
cEnd


;----------------------------------------------------------------------------
;
; int FAR PASCAL OEMInfDosFindNext(LPFCB lpfcb);
;
;----------------------------------------------------------------------------

cProc OEMInfDosFindNext, <FAR, PUBLIC>

ParmD lpDest

cBegin
        push    ds
        lds     dx,lpDest
        mov     ah,1Ah          ; Set DTA
        int     21h
        pop     ds

        les     bx,lpDest       ; ES:BX = lpDest
        mov     ah,4Fh          ; Find Next File
        int     21h
        mov     ax,1
        jnc     FNExit          ; Exit if no error
FNErr:
        xor     ax,ax           ; Return FALSE
FNExit:
cEnd


;----------------------------------------------------------------------------
;
; int FAR PASCAL OEMInfDosGetCurrentDrive(void);
;
;----------------------------------------------------------------------------

cProc OEMInfDosGetCurrentDrive, <FAR, PUBLIC>

cBegin
        mov     ah,19h              ; Get Current Drive
        int     21h
        sub     ah,ah               ; Zero out AH
cEnd


;----------------------------------------------------------------------------
;
; int FAR PASCAL OEMInfDosSetCurrentDrive(int iDrive);
;
;----------------------------------------------------------------------------

; Returns the number of drives in AX.

cProc OEMInfDosSetCurrentDrive, <FAR, PUBLIC>

ParmW Drive

cBegin
            mov     dx,Drive
            mov     ah,0Eh              ; Set Current Drive
            int     21h
            sub     ah,ah               ; Zero out AH
cEnd


;----------------------------------------------------------------------------
;
; int FAR PASCAL OEMInfDosCwd(LPSTR szDir);
;
;----------------------------------------------------------------------------

cProc OEMInfDosCwd, <FAR, PUBLIC>, <SI, DI>

ParmD lpDest

cBegin
            push    ds                  ; Preserve DS

            call    OEMInfDosGetCurrentDrive
            mov     si,ax               ; SI = Current drive

            les     di,lpDest           ; ES:DI = lpDest
            push    es
            pop     ds                  ; DS:DI = lpDest
            cld
            mov     ax,si               ; AX = Current drive
            inc     al                  ; Convert to logical drive number
            mov     dl,al               ; DL = Logical Drive Number
            add     al,'@'              ; Convert to ASCII drive letter
            stosb
            mov     al,':'
            stosb
            mov     al,'\'              ; Start string with a backslash
            stosb
            mov     byte ptr es:[di],0  ; Null terminate in case of error
            mov     si,di               ; DS:SI = lpDest[1]
            mov     ah,47h              ; Get Current Directory
            int     21h
            jc      CDExit              ; Skip if error
            xor     ax,ax               ; Return FALSE if no error
CDExit:
            pop     ds                  ; Restore DS
cEnd


;----------------------------------------------------------------------------
;
; int FAR PASCAL OEMInfDosChDir(LPSTR szDir);
;
;----------------------------------------------------------------------------

cProc OEMInfDosChDir, <FAR, PUBLIC>

ParmD lpDirName

cBegin
            push    ds                  ; Preserve DS
            lds     dx,lpDirName        ; DS:DX = lpDirName

            mov     bx,dx
            mov     ax,ds:[bx]
            cmp     ah,':'
            jnz     cdnodrive

            ;
            ;       Convert drive letter to drive index
            ;
            or      al,20h
            sub     al,'a'
            xor     ah,ah

            push    dx
            cCall   OEMInfDosSetCurrentDrive,<ax>
            pop     dx
cdnodrive:
            mov     ah,3Bh              ; Change Current Directory
            int     21h
            jc      SCDExit             ; Skip on error
            xor     ax,ax               ; Return FALSE if successful
SCDExit:
            pop     ds                  ; Restore DS
cEnd

sEnd

;****************************************************************************

End
