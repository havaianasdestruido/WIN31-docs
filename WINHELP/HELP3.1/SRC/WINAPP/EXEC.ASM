;/*****************************************************************************
;*                                                                            *
;*  EXEC.ASM                                                                  *
;*                                                                            *
;*  Copyright (C) Microsoft Corporation 1990.                                 *
;*  All Rights reserved.                                                      *
;*                                                                            *
;******************************************************************************
;*                                                                            *
;*  Module Intent                                                             *
;*                                                                            *
;*  This code is used to overlay a program.                                   *
;*                                                                            *
;*  Note:  This segment MUST BE LINKED FIRST!!!                               *
;*                                                                            *
;*                                                                            *
;******************************************************************************
;*                                                                            *
;*  Testing Notes                                                             *
;*                                                                            *
;*                                                                            *
;******************************************************************************
;*                                                                            *
;*  Current Owner: RobertBu                                                   *
;*                                                                            *
;******************************************************************************
;*                                                                            *
;*  Released by Development:                                                  *
;*                                                                            *
;*****************************************************************************/

;/*****************************************************************************
;*
;*  Revision History:  Created by ToddLa
;*
;*  07/09/90  RobertBu  Added FShell() to tell if we are in a Window's shell
;*
;*****************************************************************************/


fcb=5ch                              ; Offset of FCB within PSP

?WIN = 0
?PLM = 0

include cmacros.inc

sBegin DATA

externW _psp
externW _osmajor

sEnd data

SLOADPARAMS  STRUC
	segEnv	    dw 0     ; WORD  segEnv
	lpCmdLine   dw 0     ; LPSTR lpCmdLine
		    dw 0
	lpFCB1	    dw 0     ; LPSTR lpFCB1
		    dw 0
	lpFCB2	    dw 0     ; LPSTR lpFCB2
		    dw 0
SLOADPARAMS   ENDS

STACKSIZE = 128

sBegin CODE
    assumes CS,CODE
    assumes SS,DATA
    assumes DS,DATA

loadparams db SIZE SLOADPARAMS dup (?)



;
; BOOL NEAR DosExec(szFile)
;
; Start program with the same command line we were passed.
;
cProc	DosExec,<PUBLIC,NEAR>,<ds,si,di>
    parmW   szFile
    parmW   szCmdLine
cBegin
    ;
    ;   first things first, free all of our memory.
    ;
    cCall   FreeMem

    mov     di,szCmdLine                ;Copy passed command line to PSP
    cCall   CopyCmd

    ;
    ;    shrink OUR program to include ONLY PSP + EXEC + STACK
    ;
    mov     ax,_psp
    mov     es,ax
    mov     bx,offset cs:resize
    add     bx,256 + STACKSIZE
    mov     cl,4
    shr     bx,cl
    inc     bx
    mov     ah,4Ah
    int     21h

    mov     ax,_psp
    mov     es,ax
    mov     ax,es:[002Ch]

    mov     loadparams.segEnv,ax        ;loadparms.segEnv = ENV;
    mov     ax,cs
    mov     loadparams.lpFCB1,offset fcb;loadparms.lpFCB1 = &fcb
    mov     loadparams.lpFCB1+2,ax
    mov     loadparams.lpFCB2,offset fcb;loadparms.lpFCB2 = &fcb
    mov     loadparams.lpFCB2+2,ax
    mov     ax,_psp
    mov     loadparams.lpCmdLine,80h	;Pass the same command tail we got.
    mov     loadparams.lpCmdLine+2,ax	;

    mov     dx,szFile                   ;ds:dx == pointer to file to exec

    mov     ax,cs                       ;es:bx == pointer to param block
    mov     es,ax
    mov     bx,offset cs:loadparams

    ;
    ;   Change to the NEW stack
    ;
    cli
    mov     ax,cs
    mov     ss,ax
    mov     sp,offset resize + STACKSIZE
    sti

    mov     ax, 4b00h                   ;dos exec
    int     21h

    mov     ax, 4c00h			;Terminate
    int     21h

cEnd

;
;   ALL CODE PAST HERE IS TOAST
;
resize:

;
; BOOL NEAR FShell()
;
; fShell returns non-zero value if in a Windows shell
;
cProc FShell,<PUBLIC,NEAR>,<ds,si,di>
cBegin
        mov     ax,1600h
        int     2fh
        xor     ah, ah
cEnd


;
;   Copy CMD line to our PSP
;
;   di = pointer to cmd line to copy.
;
cProc   CopyCmd,<NEAR>,<>
cBegin
    push    ds                          ;es = ds
    pop     es

    ;
    ; How long is command line
    ;
    or	    di,di
    jz      nocmd
    push    di
    mov     cx,0FFFFh			;cx must be <> 0 for REP
    xor     ax,ax
    repnz   scasb
    not     cx
    dec     cx				;Length in cx

    ;
    ; copy command line to out PSP
    ; form the length prefixed command line that DOS wants
    ;
    pop     si                          ;ds:si == command line
    mov     ax,_psp			;es = _PSP
    mov     es,ax
    mov     di,80h			;es:di == comand tail in PSP
    mov     ax,cx
    stosb				;Length byte	       => es:di
    rep     movsb			;.. followed by string => es:di
    mov     ax,0DH			;.. followed by a \n   => es:di
    stosb
nocmd:
cEnd

;
;   Get Cmd line
;
cProc   CmdLine,<NEAR,PUBLIC>,<ds>
    ParmW   pcmd
cBegin
    push    ds
    pop     es
    mov     di,pcmd
    mov     ax,_psp
    mov     ds,ax
    mov     si,81h
    xor     ch,ch
    mov     cl,ds:[80h]
    jcxz    clz
    ;
    ;   ds:si == command tail
    ;   es:di == buffer
    ;
    rep     movsb
clz:
    xor      ax,ax
    stosb
cEnd

arena   struc
        sig     db      0               ; 'M' or 'Z' for last block
        own     dw      0               ; PSP value of owner process or 0 if free
        asiz    dw      0               ; size of block (not including header)
arena   ends

; FreeAll() - free all DOS memory allocated by the current program.
;
;
cProc   FreeMem,<NEAR>,<>
cBegin
;
;       IMPORTANT NOTE:
;
;       DOS 3.30 and later allow the user to increase the size of the
;       file handle table.  If the file handle count > 20, then a far
;       segment is allocated to store the table.  This segment must be
;       freed up before the child program is exec-ed.  This code relies
;       on the fact that DOS will free up that far segment if the handle
;       count is set back to 20.  If DOS ever changes, this code will fail.
;
        mov     ax,word ptr [_osmajor]
        xchg    ah,al           ; AH = _osmajor, AL = _osminor
        cmp     ax,(3 shl 8) + 30
        jb      pre_DOS330      ; _osmajor:_osminor < 3:30?

        mov     bx,20           ; IF >= DOS 3.30 THEN
        mov     ah,67h          ; Set Handle Count on principle
        int     21h             ; set number of handles to default value
pre_DOS330:

        mov     bx,_psp
        mov     es,bx
        mov     dx,es:[002Ch]   ; get the environment segment

;       WARNING - any errors past this point - must go to execpanic
;       now free all blocks of memory belonging to this process
;       except the PSP and new environment block

;       bx = PSP
;       dx = environment segment

freemore:
        push    bx              ; save PSP
        mov     ah,52h          ; magic DOS call
        int     21h
        mov     ax,es:[bx-2]    ; ax = first arena segment!!!
        pop     bx              ; restore PSP

;       ax = current segment to check

findused:
        mov     es,ax
        inc     ax
        cmp     ax,bx           ; is it PSP?
        je      atend           ;   yes - skip
        cmp     ax,dx           ; is it environment?
        je      atend           ;   yes - skip

        cmp     es:[own],bx     ; do we own it?
        jne     atend           ;   no -skip

        mov     es,ax           ; es = must be one past arena header
        mov     ah,49h          ; free up the segment
        int     21h
        jmp     freemore        ; and start over - even if error

atend:
        add     ax,es:[asiz]    ; add in segment size
        jc      freemore        ;   error - changed arena - retry
        cmp     es:[sig],'Z'    ; last segment?
        jne     findused        ;   no - check next segment
cEnd

sEnd CODE
END
