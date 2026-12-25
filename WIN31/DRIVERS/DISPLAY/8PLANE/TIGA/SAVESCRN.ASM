;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: SAVESCRN.ASM                                                    ;
;                                                                        ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  SaveScreenBitmap() - This function saves a single from the screen,    ;
;  or restores a previously saved bitmap to the screen. It is used       ;
;  by windows primarily to save behind pulldown menus.                   ;
;                                                                        ;
;  Parameters: (lpRect, Command)                                         ;
;    lpRect is a long pointer to a rectangle structure, and command is   ;
;    the command to be performed: ie: 0=save rect, 1=restore rect,       ;
;    2=discard saved area, if any currently saved.                       ;
;                                                                        ;
;    Returns: 1 if successful                                            ;
;             0 for the following error conditions:                      ;
;               shadow mem does not exist (save,rstr,discard)            ;
;               shadow mem already in use (save)                         ;
;               shadow mem not in use     (rstr)                         ;
;               shadow mem is trashed     (rstr)                         ;
;------------------------------------------------------------------------;
;  12/11/90 - Modified for no local save of bitmap if GSP fails - JGL    ;
;  03/07/91 - Rewritten - JGL                                            ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0

.286c
;
.xlist
include     cmacros.inc
include     tiga.inc
include     externs.inc
include     gdidefs.inc
include     debug.inc
.list
;
sBegin      Data
SaveScreenExt   dw      0       ;X extent of saved area
sEnd        Data

SS_SAVE     equ     0
SS_RESTORE  equ     1
SS_DISCARD  equ     2
;
sBegin      Code
assumes     cs,Code
assumes     ds,Data
;
cProc SaveScreenBitmap,<FAR,PUBLIC,WIN,PASCAL>,<si,di>
    parmD   lpRect
    parmW   Command
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_savescrn
        int     10h
        pop     ax
endif
if      break_wdeb386
        int     1
endif
        mov     ax,Command              ;get command
        cmp     ax,SS_SAVE              ;q: save bitmap?
        je      SSBSave                 ;y:
        cmp     ax,SS_RESTORE           ;q: restore bitmap?
        je      SSBRestore              ;y:
        cmp     ax,SS_DISCARD           ;q: discard bitmap?
        je      SSBDiscard              ;y:
        xor     ax,ax                   ;n: bad command
        jmp     SSBExit                 
;------------------------------------------------------------------------;
;  SSBDiscard - discard screeen bitmap                                   ;
;------------------------------------------------------------------------;
SSBDiscard:
        mov     ax,SaveScreenExt        ;get xExtent of saved area
        or      ax,ax                   ;q: is there an area saved?
        jnz     SSBEngineDiscard        ;y: tell 340 to discard it
        jmp     SSBGoodExit
SSBEngineDiscard:
        push    2                       ;send "discard bitmap" flag
        sub     sp,8                    ;send dummy parms
        push    5                       ;send # parameters
        push    SaveScreen              ;send engine cmd #
        call    _dm_cmd                 
        add     sp,14                   ;clean up stack
        mov     SaveScreenExt,0         ;indicate discarded BM
        jmp     SSBGoodExit             
;------------------------------------------------------------------------;
;  SSBSave - Save screen bitmap                                          ;
;------------------------------------------------------------------------;
SSBSave:
        push    ds                      ;save DS --> Data
        lds     si,lpRect               ;ds:si --> rectangle
        assumes ds,nothing
        mov     ax,[si].left
        mov     bx,[si].top
        mov     cx,[si].right
        mov     dx,[si].bottom
        pop     ds
        assumes ds,Data
        sub     cx,ax                   ;xext
        mov     SaveScreenExt,cx        ;indicate save
        sub     dx,bx                   ;yext
;
        push    0                       ;flag that we want to save area
        push    dx                      ;send yExt
        push    cx                      ;send xExt
        push    bx                      ;send Top
        push    ax                      ;send Left
        push    5                       ;send # parameters
        push    SaveScreen              ;send engine cmd #
        call    _dm_ret             
        add     sp,14                   ;clean up stack
        or      ax,ax                   
        jz      SSBGoodExit             
        mov     SaveScreenExt,0        
        jmp     SSBErrorExit
;------------------------------------------------------------------------;
;  SSBRestore - Restore screen bitmap. The engine remembers where it     ;
;  saved the area. So no rectangle needs to be passed.                   ;
;------------------------------------------------------------------------;
SSBRestore:
        push    ds                      ;save DS --> Data
        lds     si,lpRect               ;ds:si --> rectangle
        assumes ds,nothing
        mov     ax,[si].left
        mov     cx,[si].right
        pop     ds
        assumes ds,Data
        sub     cx,ax                   ;xext
        cmp     cx,SaveScreenExt        ;q: is xext same as saved one?
        je      contrestore
        mov     SaveScreenExt,0
        jmp     SSBErrorExit
contrestore:
        push    1                       ;send "restore bitmap" flag
        sub     sp,8                    ;send dummies
        push    5                       ;send nbr of parameters
        push    SaveScreen          
        call    _dm_ret             
        add     sp,14                   ;reset the stack
        mov     SaveScreenExt,0
        or      ax,ax
        jz      SSBGoodExit
        jmp     SSBErrorExit
SSBGoodExit:
        mov     ax,1                    ;indicate success
        jmp     SSBExit                 
SSBErrorExit:
        xor     ax,ax                   ;indicate error
SSBExit:
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd
sEnd        Code
end
