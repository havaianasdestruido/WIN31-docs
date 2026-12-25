;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: SSWITCH.ASM                                                     ;
;                                                                        ;
;  This module contains routines associated with the int 2Fh             ;
;  screen switching procedures. The following routines are defined       ;
;  here:                                                                 ;
;                                                                        ;
;  UserRepaintDisable -                                                  ;
;  hook_int_2Fh       -                                                  ;
;  restore_int_2Fh    -                                                  ;
;  driver_initialization -                                               ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/89   Original Version Written                      J.G.Littleton ;
; 03/11/91   hooked the int, added mode switching          D.Pike        ;
; 04/18/91   3.0 Shared/reg, and 3.1 reg support           D.Pike        ;
; 05/08/91   No pre_switch_to_bkgnd if shared vram board   JGL           ;
; 07/08/91   Video switch no longer uses int               MAD           ;
; 07/18/91   new 0x2F service to get shared_vram config    J.Ort         ;
; 07/30/91   Changed set_videomode vga call                MAD           ;
; 07/31/91   detects herc board w/o simms                  J.Ort         ;
;------------------------------------------------------------------------;
page    ,132
title   sswitch - int 2F (screen switching) procedures
.286p
.xlist
include cmacros.inc
include tiga.inc
.list


        externFP GetModuleHandle
        externFP GetProcAddress
        externFP AllocCSToDSAlias       ;get a DS alias for CS
        externFP FreeSelector           ;frees the selector
	externFP GlobalWire
	externFP GlobalFix

	externFP MoveCursor
	externFP SetCursor

; and for TIGA
externFP                _set_videomode
externFP                _aux_command

SCREEN_SWITCH_OUT       equ     4001h   ;Moving 3xBox to background
SCREEN_SWITCH_IN        equ     4002h   ;Moving 3xBox to foreground
AUX_CONFIG_CHECK        equ     4003h   ;aux config check                         
DOS_VERSION             equ     0310h   ;Earliest DOS we must support (03.10)
HOT_KEY_VERSION         equ     1000h   ;Version with hot key support (10.00)


INT_MULT                equ     2Fh     ;Multiplexed interrupt number

sBegin  Data

kern_mem	db	0		; =1 if memory needed by TIGA
kern_size	dd	0h		; size of memory needed by kernel

; Stucture for talking to aux_command:
aux_wind	STRUC
aux_magic	DW	?	; magic number for verification
aux_command	DW	?	; command number
aux_error	DW	?	; error code for aux command
aux_size	DD	? 	; size of memory
aux_ptr		DD	?	; far ptr to buffer
aux_seginc	DW	?	; increment for segment
aux_wind	ENDS

AUXMAGIC	EQU	0AAAAh		; magic number for AUX command

; the index passed to aux_command.
AUXWINDIDX	EQU	81h		; command index for windows aux cmd

; the following function numbers are put into aux_command
AUXKSTATECMD	EQU	1		; get state of TIGA kernel
AUXSAVEKCMD	EQU	2		; save TIGA kernel
AUXRESTKCMD	EQU	3		; restore TIGA kernel


externW SharedVramFlag                  ; in init.asm
externW int_level                               ; in winai.lib

DEFAULT_INT     equ     7fh             ; default TIGA interrupt level
TIGA_mode       dw      0

externW         is_protected                    ; in init.asm
externB         NextFontIndex                   ;in GETFONT.ASM
externB         LastUsedFont
;externB         SaveScreenFlags                 ;in SAVESCRN.ASM

SHADOW_EXISTS   equ     00000001b       ;Shadow memory exists
SHADOW_IN_USE   equ     00000010b       ;Shadow contains valid image
SHADOW_TRASHED  equ     00000100b       ;Shadow contents have been destroyed


pre_switch      label   word
                dw      pre_switch_to_background
                dw      pre_switch_to_foreground

post_switch     label   word
                dw      post_switch_to_background
                dw      post_switch_to_foreground


switch_table    label   word            ;Screen switch dispatch table
                dw      dev_to_background
                dw      dev_to_foreground


switch_control  db      0               ;Switch control flags
PREVENT_SWITCH  equ     10000000b       ;Don't allow switch (DOS 3.x, 4.x)
DO_SWITCHING    equ     01000000b       ;Have to do switching
INT_2F_HOOKED   equ     00000001b       ;Have hooked int 2Fh
DISABLE_HOT_KEY equ     00000010b       ;Set if keyboard disabling required

FLAGS_ON_STACK  equ     4               ;iret --> offset(0), seg(2), flags(4)
CARRY_FLAG      equ     00000001b


REPAINT_EXPORT_INDEX    equ     275
public repaint_addr
repaint_addr    dd      0
repaint_disable db      0h              ;ok to call user to repaint
repaint_pending db      0               ;repaint is pending.

user_string     db      'USER',0

sEnd    Data


sBegin  Code
assumes cs,Code


externW         _cstods


prev_int_2Fh    dd      0               ;Previous int 2Fh vector



;----------------------------------------------------------------------------
; screen_switch_hook - int 2f interrupt handler
;
; Watches calls to the OS/2 multiplex interrupt chain, and traps calls
; to the driver to save or restore the state of the display hardware
; before a context switch.
;
; If a save/restore call is recognized, then it will be dispatched
; to the device dependent handler unless PREVENT_SWITCH is
; set in switch_control.
;
; Currently under OS/2, we inform the keyboard driver that the
; hot key is not to be passed along to DOS whenever the display
; driver cannot save it's state (this currently only occurs when
; we've already saved the EGA state).  Since OS/2 will only take
; the screen away from us when the hot key is pressed, we should
; never see the PREVENT_SWITCH bit set).
;
; If we're not running under OS/2, it is possible a pop-up not
; caused by a hot key could try and grab the screen away from us.
; In this case, we'll return with 'C' set to show that it's a real
; bad time and try again later (they may still grab it, though).
; In this case, PREVENT_SWITCH could be set.
;
; Entry:
;       AH = multiplex number
;       AL = function code
;
; Returns:
;       'C' set if screen switch cannot occur (DOS's < 10.0)
;       'C' clear otherwise
;
; Registers Preserved:
;       AL,BX,CX,DX,SI,DI,BP,DS,ES,SS
;
; Registers Destroyed:
;       AH,FLAGS

assumes ds,nothing
assumes es,nothing

screen_switch_hook proc far
        cmp     ax,SCREEN_SWITCH_IN
        je      screen_switch_occurring
        cmp     ax,SCREEN_SWITCH_OUT
        je      screen_switch_occurring
        cmp     ax,AUX_CONFIG_CHECK 
        je      check_vram                     
        jmp     prev_int_2Fh            ;Not ours, pass it along
check_vram:
        push    ds
        mov     ds,cs:_cstods
        assumes ds,Data
        xor     ax,ax
        cmp     SharedVramFlag,0
        jz      vram_status_set
        mov     ax,1234h
        cmp     SharedVramFlag,1
        jz      vram_status_set
        mov     ax,2345h
vram_status_set:
        pop     ds
        assumes ds,nothing
        iret

screen_switch_occurring:
        push    bp                      ;set up frame for altering flags
        mov     bp,sp

        push    ds
        mov     ds,[_cstods]
        assumes ds,Data

        mov     ah,switch_control
        add     ah,ah
        jc      exit_screen_switch_error
        errnz   PREVENT_SWITCH-10000000b


ifdef   OS2_ONLY
        pusha
else
        push    ax
        push    bx
        push    cx
        push    dx
        push    si
        push    di
endif
        push    es
        and     ax,00000010b            ;Use D1 of function to index into
        xchg    ax,bx                   ;  the two word dispatch table
        errnz   SCREEN_SWITCH_OUT-4001h
        errnz   SCREEN_SWITCH_IN-4002h
        call    pre_switch[bx]
        push    bx
        push    ds
        call    switch_table[bx]        ;this guy only saved BP
        pop     ds
        assumes ds,Data
        pop     bx
        call    post_switch[bx]
        pop     es
        assumes es,nothing

ifdef   OS2_ONLY
        popa
else
        pop     di
        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     ax
endif

        pop     ds
        assumes ds,nothing


;       Note that BP is still on the stack (hence FLAGS_ON_STACK+2).

        and     word ptr [bp][FLAGS_ON_STACK][2],not CARRY_FLAG
        pop     bp
        iret

exit_screen_switch_error:
        pop     ds

assumes ds,nothing

        or      word ptr [bp][FLAGS_ON_STACK][2],CARRY_FLAG
        pop     bp
        iret

screen_switch_hook      endp


;----------------------------------------------------------------------------
; pre_switch_to_foreground
;
; This function is called when switching to the foreground, before
; any device-specific code has executed.
;
; Entry:
;       DS = Data
;
; Returns:
;       DS = Data
;
; Registers Preserved:
;       BX,SI,DI,BP,DS
;
; Registers Destroyed:
;       AX,CX,DX,ES,FLAGS

assumes ds,Data
assumes es,nothing

pre_switch_to_foreground        proc    near

        push    bx                      ;Save dispatch table index
        mov     ax,word ptr repaint_addr[0] ;We expect to always have the
        or      ax,word ptr repaint_addr[2] ;  address, but let's be sure
        jnz     @f
        jmp     pre_switch_to_fore_exit
@@:
        cmp     repaint_disable,0       ;is repaint enabled ?
        jz      @f                      ;yes.
        mov     repaint_pending,0ffh    ;repaint pending
        jmp     short pre_switch_to_fore_exit
@@:
        cmp     SharedVramFlag,0
        jz      NoRedraw
DoRedraw:
        call    repaint_addr            ;Force repaint of all windows
        jmp     redrawDone

NoRedraw:
        cmp     TIGA_mode,-1
        jz      AlreadyInTiga
        mov     TIGA_mode,-1

        mov     ax,0                    ;Assume Real Mode.
        test    is_protected,WINP       ;Jump if not protected mode.
        jz      @F                      ;

        mov     ax,1            ;Reset the flag to show protected mode.
@@:
        push    ax              ;Pass the CPU mode parameter.
;
        push    0                               ;Push style(NO_INIT)
        push    -1                              ;TIGA mode
        cCall   _set_videomode                  ;
        add     sp,6            ;Fix the stack.
AlreadyInTiga:
redrawDone:
pre_switch_to_fore_exit:
        pop     bx
        ret

pre_switch_to_foreground        endp


;----------------------------------------------------------------------------
; pre_switch_to_background
;
; This function is called when switching to the background, before
; any device-specific code has executed.
;
; Entry:
;       DS = Data
;
; Returns:
;       DS = Data
;
; Registers Preserved:
;       AH,BX,CX,DX,SI,DI,BP,DS,ES,FLAGS
;
; Registers Destroyed:
;       AL

assumes ds,Data
assumes es,nothing

pre_switch_to_background        proc    near
        push    bx
        cmp     SharedVramFlag,0        ; Q: dont need mode change?
        jnz     AlreadyInVGA
        cmp     TIGA_mode,5             ; Y: now check if already done
        jz      AlreadyInVGA
        mov     TIGA_mode,5

        mov     ax,0                    ;Assume Real Mode.
        test    is_protected,WINP       ;Jump if not protected mode.
        jz      @F                      ;

        mov     ax,1            ;Reset the flag to show protected mode.
@@:
        push    ax              ;Pass the CPU mode parameter.
;
        push    4000h                           ; Push style(NO_INIT)
        push    -2                              ; 'Special' mode
        cCall   _set_videomode                  ;
        add     sp,6            ;Fix the stack.

AlreadyInVGA:
        pop     bx
        ret

pre_switch_to_background        endp

;----------------------------------------------------------------------------
; post_switch_to_foreground
;
; This function is called when switching to the foreground, after
; any device-specific code has executed.
;
; Entry:
;       DS = Data
;
; Returns:
;       DS = Data
;
; Registers Preserved:
;       AH,BX,CX,DX,SI,DI,BP,DS,ES,FLAGS
;
; Registers Destroyed:
;       AL

assumes ds,Data
assumes es,nothing

post_switch_to_foreground       proc    near

        ret

post_switch_to_foreground       endp


; post_switch_to_background
;
; This function is called when switching to the background, after
; any device-specific code has executed.
;
; Entry:
;       DS = Data
;
; Returns:
;       DS = Data
;
; Registers Preserved:
;       AX,BX,CX,DX,SI,DI,BP,DS,ES,FLAGS
;
; Registers Destroyed:
;       None

assumes ds,Data
assumes es,nothing

post_switch_to_background       proc    near

        ret

post_switch_to_background       endp

;----------------------------------------------------------------------------;
; UserRepaintDisable:                                                        ;
;                                                                            ;
; USER calls this function to tell the display driver whether it expects     ;
; the repaint call to be postponed or not.                                   ;
;                                                                            ;
; If RepaintDisable is TRUE then the display driver should not send          ;
; repaint requests to USER immediately but wait till it is enabled again.    ;
; USER will enable repaint by seting RepaintDisable to FALSE.                ;
;----------------------------------------------------------------------------;

cProc   UserRepaintDisable,<FAR,PASCAL,PUBLIC>

        parmB   RepaintDisable          ;TRUE to Disable/FALSE to enable
cBegin

        assumes ds,Data

        mov     al,RepaintDisable       ;get the value
        mov     repaint_disable,al      ;save it
        or      al,al                   ;being enabled again
        jnz     @f                      ;no.
        cmp     repaint_pending,0ffh    ;pending repaint ?
        jnz     @f                      ;no.
        call    pre_switch_to_foreground;call repaint
        mov     repaint_pending,0       ;done with pending call
@@:

cEnd

; dev_to_foreground
;
; Performs any action necessary to restore the state of the display
; hardware prior to becoming the active context.
;
; Entry:
;       nothing
;
; Returns:
;       Any bits saved by SaveScreenBitmap in off-screen display
;       memory have been invalidated by changing flags in
;       shadow_mem_status.
;
; Registers Preserved:
;       SI,DI,DS,BP
;
; Registers Destroyed:
;       AX,BX,CX,DX,ES,FLAGS

assumes ds,Data
assumes es,nothing

dev_to_foreground       proc    near

        ret

dev_to_foreground       endp


; dev_to_background
;
; Performs any action necessary to save the state of the display
; hardware prior to becoming an inactive context.
;
; Entry:
;       nothing
;
; Returns:
;       nothing
;
; Registers Preserved:
;       SI,DI,DS,BP
;
; Registers Destroyed:
;       AX,BX,CX,DX,ES,FLAGS

assumes ds,Data
assumes es,nothing

dev_to_background       proc    near

        ret

dev_to_background       endp


sEnd    Code

createSeg       _INIT,InitSeg,word public,CODE
sBegin          InitSeg
assumes         cs,InitSeg

; --------------------------------------------------------------------------
; hook_int_2Fh
;
; Installs a link in the 2Fh multiplex interrupt chain to watch for
; calls to the driver to save or restore the state of the display
; hardware before a context switch.
;
; This function is called whenever the driver receives an enable call.
;
; Entry:
;       DS = Data
;
; Returns:
;       DS = Data
;
; Registers Preserved:
;       BX,CX,DX,SI,DI,BP,DS,ES
;
; Registers Destroyed:
;       AX,flags

assumes ds,Data
assumes es,nothing

public  hook_int_2Fh
hook_int_2Fh    proc    far

        push    bx
        push    cx
        push    dx
        push    ds
        push    es

;       See if we already have repaint_addr.

        mov     ax,word ptr [repaint_addr][0]
        or      ax,word ptr [repaint_addr][2]
        jnz     hook_int_2f_repaint_addr

;       Need module handle to pass to GetProcAddress.

        mov     ax,DataOFFSET user_string
        farPtr  module_name,ds,ax
        cCall   GetModuleHandle,<module_name>
        
;       Get the value of repaint_addr.

        xchg    ax,bx
        mov     ax,REPAINT_EXPORT_INDEX
        cwd
        farPtr  func_number,dx,ax
        cCall   GetProcAddress,<bx,func_number>
        mov     word ptr [repaint_addr][0],ax
        mov     word ptr [repaint_addr][2],dx

hook_int_2f_repaint_addr:
        mov     al,switch_control       ;Only hook if we have the correct DOS
        xor     al,INT_2F_HOOKED
        test    al,DO_SWITCHING+INT_2F_HOOKED
        jz      hook_int_done           ;Don't need to hook it

        cli     
        or      switch_control,INT_2F_HOOKED
        xor     ax,ax

;----------------------------------------------------------------------------;
; have to change the vectors properly to avoid GP faults in protected mode   ;
;----------------------------------------------------------------------------;

        push    ds                      ; save
        mov     ax,CodeBASE             ; get the CS selector
        cCall   AllocCSToDSAlias,<ax>   ; get a data segment alias
        mov     ds,ax
        assumes ds,Code                 ; do this to save address in CS

        mov     ax,3500h+INT_MULT       ; get the vector
        int     21h     
        
        mov     word ptr prev_int_2Fh[0],bx
        mov     word ptr prev_int_2Fh[2],es

        mov     bx,ds                   ;get the alias selector
        mov     dx,CodeOFFSET screen_switch_hook
        mov     ax,CodeBASE
        mov     ds,ax
        assumes ds,nothing

        mov     ax,2500h+INT_MULT       ; set the vector
        int     21h
        sti
        pop     ds                      ; get back own data segment
        assumes ds,Data

        cCall   FreeSelector,<bx>       ;free the alias

hook_int_done:
        pop     es
        assumes es,nothing
        pop     ds
        assumes ds,nothing
        pop     dx
        pop     cx
        pop     bx
        ret

hook_int_2Fh    endp
; --------------------------------------------------------------------------
; restore_int_2Fh
;
; If we installed ourselves into int 2Fh, we'll restore the previous
; vector.
;
; This function is called whenever the driver receives a disable call.
;
; Entry:
;       ES = Data
;
; Returns:
;       ES = Data
;
; Registers Preserved:
;       BX,CX,DX,SI,DI,BP,DS
;
; Registers Destroyed:
;       AX,ES,flags

assumes ds,nothing
assumes es,Data

public  restore_int_2Fh
restore_int_2Fh proc    far

        test    switch_control,INT_2F_HOOKED
        jz      restore_done
        cli     
        and     switch_control,not INT_2F_HOOKED

        push    es
        push    ds
        xor     ax,ax
        mov     ds,ax
        assumes ds,nothing

        mov     ax,CodeBASE             ; get the code address
        cCall   AllocCSToDSAlias,<ax>   ; get a data alias out of it
        mov     es,ax
        assumes es,Code

        push    dx                      ; save
        lds     dx,prev_int_2Fh         ; get the saved vector
        mov     ax,252fh                ; set vector 2F
        int     21h
        pop     dx                      ; restore

        sti
        pop     ds
        assumes ds,nothing
        mov     ax,es                   ;get the selector
        xor     bx,bx                   ;for es
        mov     es,bx                   ;es=0 till we pop it
        cCall   FreeSelector,<ax>       ;free the selector
        pop     es
        assumes es,Data

restore_done:
        ret

restore_int_2Fh endp

;--------------------------------------------------------------------------
; driver_initialization
;
; Windows display driver initialization.  All display drivers which
; require special support for screen group switching will have this
; as their load time entry point.  This function will perform its
; initialization, then call the device specific initialization code.
;
; The DOS version number is checked, and the internal flags for
; screen group switching are set.
;
; Entry:
;       CX = size of heap
;       DI = module handle
;       DS = automatic data segment
;       ES:SI = address of command line (not used)
;
; Returns:
;       DS = Data
;
; Registers Preserved:
;       SI,DI,BP,DS
;
; Registers Destroyed:
;       AX,BX,CX,DX,ES,FLAGS

assumes ds,Data
assumes es,nothing

cProc   driver_initialization,<FAR,PUBLIC>,<si,di>

cBegin
	cCall	GlobalWire, <ds>	;force data segment in low mem
	cCall	GlobalFix, <ds> 	;and make sure it doesn't move

        mov     ah,30h                  ;Check DOS version number
        int     21h
        xchg    al,ah                   ;Correct order for comparing
        xor     bl,bl                   ;Accumulate flags here
        cmp     ax,DOS_VERSION          ;Earliest DOS we must support
        jb      dont_support_switching
        or      bl,DO_SWITCHING         ;Have to handle screen group switches
        cmp     ax,HOT_KEY_VERSION
        jb      save_switch_control
        or      bl,DISABLE_HOT_KEY      ;Can disable hot key

save_switch_control:
        mov     switch_control,bl

dont_support_switching:
cEnd

	assumes	ds,Data

;----------------------------------------------------
; Initialize memory for saving TIGA kernel.
; EXIT WITH:	AX = Error code
cProc	init_mem_hook,	<FAR,PUBLIC>
	localV	win_aux,%(SIZE aux_wind)
cBegin	init_mem_hook
	lea	bx,win_aux
	mov	ax,ss
	mov	es,ax

; set kernel memory to zero
	xor	ax,ax
	mov	kern_mem,al			; set save flag to zero

; setup command buffer
	mov	ax,AUXMAGIC
	mov	es:aux_magic[bx],ax
	mov	ax,AUXKSTATECMD
	mov	es:aux_command[bx],ax
	xor	ax,ax
	mov	es:aux_error[bx],ax
	mov	word ptr es:aux_size[bx],ax
	mov	word ptr es:aux_size+2[bx],ax
	mov	ax,AUXWINDIDX

; call _aux_command
	push	es		; save regs
	push	bx		; save regs

	push	es
	push	bx
	push	ax
	call	_aux_command		; call aux to ask for kernel info
	add	sp,6

	pop	bx
	pop	es

	or	ax,dx
	jz	kern_set
; set kernel save flag
	mov	ax,word ptr es:aux_size[bx]
	mov	word ptr kern_size,ax		; save kernel size needed
	mov	dx,word ptr es:aux_size+2[bx]
	mov	word ptr kern_size+2,dx
	or	ax,dx				; test for 0 length
	jz	kern_set
	mov	ax,1
	mov	kern_mem,al

kern_set:		; kernel variables set

; Exit
	xor	ax,ax
cEnd	init_mem_hook

sEnd            InitSeg

end     driver_initialization
