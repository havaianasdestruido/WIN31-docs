;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: CHKSTK.ASM                                                      ;
;                                                                        ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  my_stack_check() - stack checking used by display driver              ;
;                                                                        ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;------------------------------------------------------------------------;
;-----------------------------------------------------------------------;
;  my_stack_check() - A stack probe is performed to see if the requested ;
;  amount of stack space is available. If not, either a RIP will be      ;
;  performed, or an error returned, based on the debug flag.             ;
;------------------------------------------------------------------------;
;
        .xlist
        include cmacros.inc
        .list

        ifdef   DEBUG
        externFP FatalExit              ;If debugging, error will abort
        endif
;
;  Define the stack overflow error code.

stack_overflow  equ     -1


;       The driver cannot link to the library containing the
;       definitions for the stack probe locations, so they
;       have to be defined here.

        public  stack_top
        public  stack_bot
        public  stack_min

stack_top       equ     000Ah           ;Topmost location of stack
stack_bot       equ     000Eh           ;Bottom  location of stack
stack_min       equ     000Ch           ;Smaller top value


sBegin  Code
assumes cs,Code
page
;-----------------------------Public-Routine----------------------------;
; my_chkstk
;
; Our own stack probe which will allow us to gracefully abort out
; of the display driver routines if there isn't enough stack space.
; Routines like STRBLT take a lot of space, and should return an
; error if not enough room to perform the operation instead of
; trashing or ripping.
;
; Entry:
;       AX = Number of bytes of stack space needed
; Returns:
;       SP = new stack top if room
;       'C' clear
;       SS:stack_min = new low if achieved
; Error Returns:
;       'C' set if no room
;       DX:AX = 8000:0000h
;       FatalExit if DEBUG enabled
; Registers Destroyed:
;       AX,BX,Flags
;       DX if no room
; Registers Preserved:
;       CX,SI,DI,BP,DS,ES
; Calls:
;       FatalExit if DEBUG enabled
; History:
;       Fri 16-Jan-1987 19:59:47 -by-  Walt Moore [waltm]
;       Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; DWORD my_check_stack(size)
; int size;
; {
;   if ((SP =< size) || ((SP-size) < stack_top))
;   {
;       stack_min = stack_top;
;       return(0x800000000L);
;   }
;   if (new_SP < new_minimun)
;       stack_min = new_SP;
;   SP = new_SP;
;   return();
; }
;-----------------------------------------------------------------------;

        assumes ds,nothing
        assumes es,nothing

cProc   my_check_stack,<NEAR,PUBLIC>

cBegin  <nogen>

        pop     bx                      ;Save return address
        sub     ax,sp                   ;See if room
        jnc     no_room                 ;No room, return error
        neg     ax                      ;Make it positive for other checks
        cmp     ss:stack_top,ax         ;Used up too much stack?
        ja      no_room                 ;  Yes, return error
        cmp     ss:stack_min,ax         ;Lowest we've received?
        jbe     not_smaller             ;  No
        mov     ss:stack_min,ax         ;  Yes, set new minimum

not_smaller:
        mov     sp,ax                   ;Set new stack
        clc                             ;Clear 'C' to show room
        jmp     bx                      ;To caller

no_room:
        mov     ax,ss:stack_top         ;Show user that all of the
        mov     ss:stack_min,ax         ;  stack has been used

        ifdef   DEBUG
        mov     ax,stack_overflow       ;Stack overflow
        push    bx                      ;Save return address
        cCall   FatalExit,<ax>
        pop     bx
        endif                           ;Returning to caller

        xor     ax,ax                   ;Set error code(s)
        mov     dx,8000h
        stc                             ;Show no room
        jmp     bx

cEnd    <nogen>

sEnd    Code
end
