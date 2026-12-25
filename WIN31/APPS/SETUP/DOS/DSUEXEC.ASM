;***************************************************************************
;*
;*  DSUEXEC.ASM   - Code to overlay a program
;*
;*  NOTE this segment MUST be first!!!
;*
;***************************************************************************

memM = 1        ; Medium model.
?WIN = 0        ; No Windows prolog / epilog code needed.
?PLM = 1        ; Pascal calling convention.

.XLIST
include cmacros.inc
.LIST

;----------------------------------------------------------------------------

externFP  <DosCwd>                      ; common\dos.asm (Pascal)
externFP  <_lstrcpy>                    ; common\lstr.c (C)

;----------------------------------------------------------------------------

WEC_RESTART      equ 42h        ; Restart windows.

MAX_CMD_TAIL_LEN equ 126d       ; Used to check for overflow when appending
                                ; switches to Setup's command line.

; wExecFlags bits:

fEXEC_DOSX       equ 00000001b  ; 1 - we're execing DOSX.EXE first,
                                ; 0 - we're execing HIMEM.EXE first

fIGNORE_RET_CODE equ 00000010b  ; 1 - ignore the return code from exec
                                ; 0 - process return code from exec

fKEEP_ENV        equ 00000100b  ; 1 - pass current environent into exec
                                ; 0 - nuke the environment for the exec
                                ; (Only 0 for HIMEM.EXE.)

STACKSIZE        = 256h

WriteAux    macro   dstr
        local WriteAuxStr, WriteAuxStrLen

ifdef   DEBUG

        jmp     short @F

WriteAuxStr     db  dstr, 10, 13
WriteAuxStrLen  equ $-WriteAuxStr

@@:
        push    ax
        push    bx
        push    cx
        push    dx
        push    ds

        mov     ax, cs                  ;Get segment of string into ds
        mov     ds, ax
        lea     dx, WriteAuxStr
        mov     cx, WriteAuxStrLen
        mov     bx, 0003h               ;standard aux device
        mov     ah, 040h                ;Write String
        int     21h

        pop     ds
        pop     dx
        pop     cx
        pop     bx
        pop     ax
endif
        endm

MYFARPTR      STRUC
        off     dw      ?
        sel     dw      ?
MYFARPTR      ENDS

SLOADPARAMS  STRUC
        segEnv      dw 0        ; WORD  segEnv
        lpCmdLine   dd 0        ; LPSTR lpCmdLine
        lpFCB1      dd 0        ; LPSTR lpFCB1
        lpFCB2      dd 0        ; LPSTR lpFCB2
SLOADPARAMS   ENDS

arena   struc
        sig     db      0       ; 'M' or 'Z' for last block
        own     dw      0       ; PSP value of owner process or 0 if free
        asiz    dw      0       ; size of block (not including header)
arena   ends

;----------------------------------------------------------------------------

sBegin DATA

externW   <__psp, __osmajor>
externDP  <_gszSetupExe>

sEnd data

;----------------------------------------------------------------------------

sBegin CODE
        assumes CS, CODE
        assumes DS, DATA

szQualified   db 128 dup (?)    ; needed for path to win.com
szCopyCmdLine db 128 dup (?)    ; save a copy to use after DS is gone
bExecDOSXCopy dw ?              ; save a copy for use after SS is changed
VidMode       db ?              ; Cursor mode
VidRows       db ?              ; Cursor rows
CursPos       dw ?              ; Cursor position

align 10h
wNullEnv      dw 0
if1
if (codeOFFSET wNullEnv mod 10h)
%out wNullEnv is not paragraph-aligned for HIMEM.EXE!  We're hosed!
endif
endif

loadparams    db SIZE SLOADPARAMS dup (?) ; Exec block info struct.
MyPSP         dw ?                        ; Need stroage for PSP.
wExecFlags    dw ?


;****************************************************************************
;
; BOOL FAR DosExec(szFile)
;
; Start program with the same command line we were passed.
;
;****************************************************************************

cProc DosExec, <PUBLIC, FAR>, <ds, si, di>
    parmW   szFile
    parmW   szCmdLine
    parmW   bExecDOSX
    parmB   chMode
    parmB   chRows
    parmW   wCursPos
cBegin

    ; Save a copy for use after SS is changed.
    mov     ax, bExecDOSX
    mov     bExecDOSXCopy, ax
    mov     al,chMode
    mov     VidMode, al
    mov     al,chRows
    mov     VidRows, al
    mov     ax,wCursPos
    mov     CursPos,ax


    ; Who will we exec after the first exec?
    ; (WIN.COM -> WIN.COM, or HIMEM.EXE -> SETUP.EXE)
    cCall   KeepExecName, <bExecDOSXCopy>

    ;
    ; Free all of our memory.
    ;

    WriteAux 'Calling Fremem Now !!'

    cCall   FreeMem

    WriteAux 'We have returned from fremem'

    mov     ax, ds
    mov     es, ax
    mov     di, szCmdLine         ;Copy passed command line to szCopyCmdLine
    cCall   CopyCmd

    mov     dx, szFile            ;ds:dx == pointer to program name for exec
                                  ; (Must do this before changing stack!)

    ;
    ;   Change to the NEW stack.
    ;

    cli
    mov     ax, cs
    mov     ss, ax
    mov     sp, codeOFFSET resize + STACKSIZE
    sti

    mov     ax, __psp           ; Save pointer to PSP, we may need it later.
    mov     MyPSP, ax

    ;
    ; Init an execblock structure.
    ;

    mov     ax, cs
    mov     es, ax

    mov     di, codeOFFSET szCopyCmdLine ; es:di --> command line for Init
    cCall   Init
    push    es                          ; Save the return params from Init.
    push    bx

    ;
    ;    Shrink OUR program to include ONLY PSP + EXEC + STACK.
    ;

    mov     ax, MyPSP                   ; Blow away all memory beyond resize.
    mov     es, ax
    mov     bx, codeOFFSET resize
    add     bx, 256 + STACKSIZE
    mov     cl, 4
    shr     bx, cl
    inc     bx
    mov     ah, 4Ah
    int     21h                         ; Everything in your DS is now gone.

    pop     bx                          ; Restore exec parameters.
    pop     es

restart:

    WriteAux 'About to exec!'

    mov     ax, 4b00h                   ; DOS exec call
    int     21h

    WriteAux 'Back from the exec!'
    ;
    ;   We have returned from windows,
    ;   check for magic EXIT code and restart windows?
    ;   restore the video mode (call copied logo restore)
    ;
    mov     ah, 4Dh
    int     21h

    ; Did we just exec SETUP.EXE or WIN.COM?  If so, just exit.
    test    wExecFlags, fIGNORE_RET_CODE
    jnz     exit_no_restore

CheckRetCode:
    ; Ok, we have to check the return code.
    ; Who was just execed?  DOSX.EXE or HIMEM.EXE?
    test    wExecFlags, fEXEC_DOSX
    jz      ExecSetup

CheckDOSXReturnCode:
    cmp     al, WEC_RESTART     ; Check magic return code.
    je      restart_windows

    or      al,al               ; Return code of 0 means windows exited normaly.
    jz      restore_exit        ; Restore screen.

    ; A non-zero exit code means we better not restore the screen because the module
    ; that failed may have printer an error message and we don't wan't to destroy it.

    jmp     short exit_no_restore

restart_windows:
    ; Nuke command line for WIN.COM.
    mov     ax, MyPSP
    mov     es, ax
    mov     byte ptr es:[80h], 0
    mov     byte ptr es:[81h], 0dh
    mov     di, 80h             ; es:di --> command line for Init
    call    fnRestoreVideoMode
    jmp     short ExecAgain

ExecSetup:
    mov     ax, MyPSP
    mov     es, ax
    mov     di, 80h             ; es:di --> command line for Init

ExecAgain:
    ;
    ; Restart windows was chosen so let's do it.
    ; (Or we're execing Setup.)
    ;
    ; REMEMBER, our command tail lives in our psp.
    ;

    ; Signal that we're execing DOS Setup again, or WIN.COM.
    ; Pass on the environment in either case.
    or      wExecFlags, fIGNORE_RET_CODE
    or      wExecFlags, fKEEP_ENV

    ; (es:di --> command line for Init)
    cCall   Init                ; Reset all the .exe block params.
    mov     dx, codeOFFSET szQualified
    mov     ax, cs              ; Assure DS = CS.
    mov     ds, ax

    jmp     restart
restore_exit:
    call    fnRestoreVideoMode

exit_no_restore:
    mov     ax, 4c00h           ; Terminate if restart not chosen.
    int     21h

cEnd

;***************************************************************************
;*
;* fnRestoreVideoMode - This function restores the video mode to the state
;*                      it was in before setup was executed.
;*
;*
;* ENTRY: None
;* EXIT : None
;*
;***************************************************************************

cProc   fnRestoreVideoMode,<NEAR, PUBLIC>,<BP,BX,DS,ES>
cBegin	fnRestoreVideoMode
    mov  ah,0                   ;function 0
    mov  al,VidMode             ;put attribute byte in al.
    int  10h                    ;transfer to bios.

    mov  ah,VidRows
    cmp  ah,25
    jbe  short RestoreDone      ;If previously 43 line mode then
                                ;we need to restore that mode.
    mov  dl, ah                 ;Number lines, 2bh = 43 decimal.
    mov  ax, 1112h              ; 8 X 8 char defs. Int 10 Func 11h
    mov  bl, 0
    int  10h
    mov  ax, 1200h              ;Make sure print screen code
    mov  bl, 20h                ;will find correct number of rows
    int  10h                    ;to print.

RestoreDone:
    mov  ah,01h                 ; Now lets restore the cursor.
    mov  cx,CursPos             ; Cursor size passed in CX.
    int  10h

cEnd    fnRestoreVideoMode



;****************************************************************************
;
;   ---- EXEC RESIZE FENCE ----
;
;   ALL CODE PAST HERE IS TOAST!
;
;****************************************************************************

resize:

; Initialization data:
szWinCom      db '\win.com', 0  ; Name of .exe to exec.
szWinComLen   =  $ - szWinCom   ; Length of above szWinCom.


;****************************************************************************
;
; KeepExecName()
;
; Keep the appropriate fully qualified filename to exec in szQualified
; (SETUP.EXE or WIN.COM).
;
; Sets wExecFlags =  0                     , bExecDOSX == 0
;                    fEXEC_DOSX | fKEEP_ENV, bExecDOSX != 0
;
;****************************************************************************

cProc KeepExecName, <PUBLIC, NEAR>, <DS, ES, SI, DI>
    parmW   bExecDOSX

cBegin

    ; First off, while we still have all the setup code at our disposal,
    ; lets store our CWD in szQualified and cat on szWinCom. We do this so
    ; that the code to do this does not end up resident to our stub and so
    ; that in the event user chooses restart windows at the conclusion of
    ; of setup, we'll be able exec win.com fully qualified because we were
    ; smart !
    ;

    ; Keep a copy of the exec flag around, since we will be switching
    ; stacks.
    xor     ax, ax
    test    bExecDOSX, 0ffffh
    jz      GotFlags
    or      ax, fEXEC_DOSX
    or      ax, fKEEP_ENV

GotFlags:
    mov     wExecFlags, ax

    test    wExecFlags, fEXEC_DOSX
    jz      KeepSetupName

KeepWinComName:
    mov     ax, cs
    mov     es, ax
    mov     ds, ax                      ; cs == ds == es
    mov     si, codeOFFSET szQualified  ; DS:SI == Source pointer.
    regptr  DSSI, DS, SI
    cCall   DosCwd <DSSI>               ; Get CWD in buffer. (pascal call.)
    cld
    mov     cx, 128d                    ; Max iterations of the loop.

look_null:                              ; Seek to end of CWD. NULL terminated.
    lodsb
    cmp     al, 0
    loopne  look_null
    dec     si                          ; Back to NULL byte on the src string.
    mov     cx, szWinComLen             ; Numb iterations for strcat (rep movsb).
    mov     di, si                      ; szQualified now becomes dest for cat.
    mov     si, codeOFFSET szWinCom     ; ES:SI = Src pointer DS:DI = Dst Pointer.
    rep     movsb                       ; Now cat on the string.
    jmp     short KeepExecNameEnd

KeepSetupName:
    mov     ax, codeOFFSET szQualified
    mov     bx, dataOFFSET _gszSetupExe

    ; N.b., lstrcpy() is C, but we're using ?PLM=1.  So we have to specify
    ; the arguments in reverse order, and then pop them off the stack by
    ; hand.
    cCall   _lstrcpy, <ds, bx, cs, ax>
    add     sp, 8                       ; Pop arguments off stack.

KeepExecNameEnd:

cEnd


;****************************************************************************
;
;   Copy CMD line to szCopyCmdLine.
;
;   es:di = pointer to cmd line to copy.
;
;****************************************************************************

cProc CopyCmd, <PUBLIC, NEAR>, <ds>

cBegin

    ;
    ; How long is the command line?
    ;
    or      di, di
    jz      nocmd
    push    di
    mov     cx, 0FFFFh                  ;cx must be <> 0 for REP
    xor     ax, ax
    cld
    repnz   scasb
    not     cx
    dec     cx                          ;Length in cx

    ;
    ; copy command line to out PSP
    ; form the length prefixed command line that DOS wants
    ;
    pop     si

    mov     ax, es
    mov     ds, ax                      ;ds:si == command line
    mov     ax, cs
    mov     es, ax
    mov     di, codeOFFSET szCopyCmdLine ;es:di == szCopyCmdLine
    mov     ax, cx
    stosb                               ;Length byte           => es:di
    rep     movsb                       ;.. followed by string => es:di
    mov     ax, 0DH                     ;.. followed by a \n   => es:di
    stosb
nocmd:
cEnd


;****************************************************************************
;
; void Init(void);
;
; Sets up an execblock structure in preparation for a Dos Exec Int 21h / 4bh.
;
; Passes current environment or empty environment depending upon fKEEP_ENV
; bit in wExecFlags.
;
; Entry: es:di --> command line
;
; Exit:  es:bx --> execblock structure
;
;****************************************************************************

cProc Init, <PUBLIC, NEAR>, <>

cBegin

    mov     cs:loadparams.lpCmdLine.sel, es     ; store command line
    mov     cs:loadparams.lpCmdLine.off, di

    ; Let's nuke the environment for HIMEM.EXE.

    test    wExecFlags, fKEEP_ENV
    jz      NukeEnv

KeepEnv:
    mov     ax, MyPSP
    mov     es, ax
    mov     ax, es:[002Ch]
    jmp     short GotEnv

NukeEnv:
    ; Fake up a segment:0 address for HIMEM.EXE's empty environment.
    mov     ax, codeOFFSET wNullEnv
    shr     ax, 1
    shr     ax, 1
    shr     ax, 1
    shr     ax, 1
    mov     bx, cs
    add     ax, bx

GotEnv:
    mov     cs:loadparams.segEnv, ax            ;loadparms.segEnv = ENV;
    mov     ax, cs
    mov     cs:loadparams.lpFCB1.off, 5ch       ;loadparms.lpFCB1 = parent's fcb0
    mov     cs:loadparams.lpFCB1.sel, ax
    mov     cs:loadparams.lpFCB2.off, 6ch       ;loadparms.lpFCB2 = parent's fcb1
    mov     cs:loadparams.lpFCB2.sel, ax

    mov     es, ax
    mov     bx, codeOFFSET loadparams           ;es:bx --> param block

cEnd


;****************************************************************************
;
; FreeAll() - free all DOS memory allocated by the current program.
;
;****************************************************************************

cProc FreeMem, <PUBLIC, NEAR>, <>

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
        mov     ax, word ptr [__osmajor]
        xchg    ah, al          ; AH = _osmajor, AL = _osminor
        cmp     ax, (3 shl 8) + 30
        jb      pre_DOS330      ; _osmajor:_osminor < 3.30?

        mov     bx, 20          ; IF >= DOS 3.30 THEN
        mov     ah, 67h         ; Set Handle Count on principle
        int     21h             ; set number of handles to default value

pre_DOS330:
        mov     bx, __psp
        mov     es, bx
        mov     dx, es:[002Ch]  ; get the environment segment
        mov     cx, 50h

;       WARNING - any errors past this point - must go to execpanic
;       now free all blocks of memory belonging to this process
;       except the PSP and new environment block

;       cx = Paranoia count.
;       bx = PSP
;       dx = environment segment

freemore:

;        WriteAux 'We're in the freemore loop now.'

        dec     cx
        jcxz    free_done       ; If paranoia count goes to zero panic !!
        push    bx              ; save PSP
        mov     ah, 52h         ; magic DOS call
        int     21h
        mov     ax, es:[bx-2]   ; ax = first arena segment!!!
        pop     bx              ; restore PSP

;       ax = current segment to check

findused:

;        WriteAux 'We're in the findused loop.'

        mov     es, ax
        inc     ax
        cmp     es:[sig], 'M'   ; Is this really an arena header ?
        jne     free_done       ; If not, lets get out !!
        cmp     ax, bx          ; is it PSP?
        je      atend           ;   yes - skip
        cmp     ax, dx          ; is it environment?
        je      atend           ;   yes - skip

        cmp     es:[own], bx    ; do we own it?
        jne     atend           ;   no -skip

        mov     es, ax          ; es = must be one past arena header
        mov     ah, 49h         ; free up the segment
        int     21h
        jmp     freemore        ; and start over - even if error

atend:
        add     ax, es:[asiz]   ; add in segment size

        jnc     @f
        jmp     freemore        ;   error - changed arena - retry

@@:
        cmp     es:[sig], 'Z'   ; last segment?
        jne     findused        ;   no - check next segment

free_done:

cEnd


sEnd CODE

END
