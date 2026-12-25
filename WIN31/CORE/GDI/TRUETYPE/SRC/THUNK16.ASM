        page    ,132
;------------------------------Module-Header--------------------------------;
; Module Name: THUNK16.ASM						    ;
;									    ;
; Generate the Sloop/Win thunking lawer for a font driver.		    ;
;									    ;
; The 16 bit thunks maps the external far calls calling convention to	    ;
; a module writen up in small model SS == DS.				    ;
; The thunks acts as 286 "call gates" and copy the callers arguments from   ;
; the caller stack to the font driver stack.				    ;
;									    ;
; Created: Monday Nov 30, 1989						    ;
; Author: Jean-Francois Peyroux [jeanp] 				    ;
;									    ;
; Copyright (c) 1985, 1986, 1987, 1988, 1989 Microsoft Corporation	    ;
;									    ;
; History:								    ;
;									    ;
;	Monday Nov 30, 1989 -by-    Jean-Francois Peyroux [jeanp]	    ;
; Wrote it.								    ;
;									    ;
;---------------------------------------------------------------------------;

        .286p

ifdef   WINDOWS
  SEG_TEXT_NAME equ _TEXT_T2
  SEG_DATA_NAME equ _DATA_T2
  CLASS_DATA    equ WORD PUBLIC 'FAR_DATA'

_DATA SEGMENT WORD PUBLIC 'DATA'

extrn   nOutlineThreshold:word

_DATA ENDS

DGROUP    GROUP _DATA


else
  SEG_TEXT_NAME equ _TEXT
  SEG_DATA_NAME equ _DATA
  CLASS_DATA    equ WORD PUBLIC 'DATA'
endif

;
; Processor flags
;

WF_CPU086   equ     40h
WF_CPU186   equ     80h
WF_CPU286   equ     02h
WF_CPU386   equ     04h
WF_CPU486   equ     08h


;
;   Font driver external function definition
;

ifdef       memL

fd_proc     macro   ProcName,attrib
            ProcName proc far
            endm

else

fd_proc     macro   ProcName,attrib
            ProcName proc attrib
            endm

endif

extrn       @fs_malloc          :far

extrn       FdEnable16          :far
extrn       FdLoadFontFile16    :far
extrn       FdUnloadFontFile16  :far
extrn       FdQueryFaces16      :far
extrn       FdQueryMetrics16    :far
extrn       FdOpenFontContext16 :far
extrn       FdSetFontContext16  :far
extrn	    FdCloseFontContext16:far
extrn       FdQueryCharAttr16   :far
extrn	    FdQueryFaceAttr16	:far
extrn	    Em2FontHeight16	:far

extrn       FixDiv16:far
extrn       FixMul16:far
extrn       FixMulDiv16:far
extrn       FixDiv32:near
extrn       FixMul32:near
extrn       FixMulDiv32:near
extrn       FracMul16:far
extrn       FracDiv16:far
extrn       FracSqrt16:far
extrn       FracMul32:near
extrn       FracDiv32:near
extrn       FracSqrt32:near
;extrn       FixDiv_Int32:near
;extrn       FixMul_Int32:near
;extrn       FixMulDiv_Int32:near


;-------------------------------Macro-----------------------------------;
; MkFdProc								;
;									;
; Generate an Fd exported entry point for a thunks.			;
;									;
; Generate the function label and set up the register for the		;
; "call gate" simulation						;
;									;
;									;
; Entry:								;
;	FdFunc	Exported function					;
;	n	Indices of this function in the dispatch table		;
;	argc	argument count in words 				;
;									;
; Call: 								;
;	CallFD								;
;									;
; History:								;
;	Monday Nov 30, 1989  -by-    Jean-Francois Peyroux [jeanp]	;
; Wrote it.								;
;-----------------------------------------------------------------------;

MkFdProc    macro   FdFunc,n,argc

	    public FdFunc
FdFunc	    proc  far

	    mov   bx, n
	    mov   cx, argc
            call  CallFD
	    ret   2*argc

FdFunc	    endp

endm


SEG_DATA_NAME SEGMENT CLASS_DATA

            org     10
	    public  IsNot386

StackLow    dw      ?
StackHigh   dw      ?
StackHigh2  dw      ?

saved_bp    dw	    ?
saved_si    dw      ?
saved_di    dw      ?
saved_sp    dw	    2 dup (?)
original_sp dw	    ?

IsNot386    dw      0
;IsNot386    dw      1

extrn       _nOutlineThreshold:word

ifdef       WINDOWS

extrn       _SystemPSP:word

ifdef   DEBUG

extern      _Checker:word
extern      _Checker_full:word
extrn       _fTrace:word

endif
endif

;
;   Dispatch table used by the font driver
;

Dispatch16  label dword

            DD      dword ptr FdLoadFontFile16
            DD      dword ptr FdQueryFaces16
            DD      dword ptr FdQueryMetrics16
            DD      dword ptr FdUnloadFontFile16
            DD      dword ptr FdOpenFontContext16
            DD      dword ptr FdSetFontContext16
            DD      dword ptr FdCloseFontContext16
            DD      dword ptr FdQueryFaceAttr16
	    DD	    dword ptr FdQueryCharAttr16
	    DD	    dword ptr Em2FontHeight16

SEG_DATA_NAME ENDS

_STACK_T2   SEGMENT PARA STACK 'STACK'
            public _StartHeap
_StartHeap   label   word

_STACK_T2   ENDS

ifdef       Windows
  T2_GROUP  GROUP SEG_DATA_NAME ,_STACK_T2
else
  DGROUP    GROUP SEG_DATA_NAME ,_STACK_T2
endif

SEG_TEXT_NAME    SEGMENT WORD PUBLIC 'CODE'

            assume  cs:SEG_TEXT_NAME
            assume  ds:SEG_DATA_NAME

;
;
;

MkFdProc    FdLoadFontFile,0,4
MkFdProc    FdQueryFaces,2,12
MkFdProc    FdQueryMetrics,4,10
MkFdProc    FdUnloadFontFile,6,2
MkFdProc    FdOpenFontContext,8,4
MkFdProc    FdSetFontContext,10,4
MkFdProc    FdCloseFontContext,12,2
MkFdProc    FdQueryFaceAttr,14,11
MkFdProc    FdQueryCharAttr,16,6
MkFdProc    Em2FontHeight,18,5

;------------------------------ Public ---------------------------------;
; FdEnable								;
;									;
; This function is called by all the thunks to call the real FD 	;
; coresponding routines. It performs also an emulation of the call gate ;
; behaviour.								;
;									;
; The arguments in the callers stack are copied into the local FD stack.;
; DS and SS are set up to same local data segment value.		;
;									;
; Entry:								;
;	bx	Indices of this function in the dispatch table		;
;	cx	argument count in words 				;
;									;
; History:								;
;	Monday Nov 30, 1989  -by-    Jean-Francois Peyroux [jeanp]	;
; Wrote it.								;
;-----------------------------------------------------------------------;

SIZE_STACK equ     (4*1024)

	    public    FdEnable
FdEnable    proc far uses ds

            mov     ax, SEG_DATA_NAME
	    mov     ds, ax

            call    FdEnable16

            mov     ax, SIZE_STACK
            call    @fs_malloc
            mov     StackLow, ax
            add     ax, SIZE_STACK
            mov     StackHigh, ax
            mov     StackHigh2, ax
            sub     ax, 10 * 4              ; 10 dwords max
	    mov     original_sp, ax

	    ret

FdEnable    endp



;------------------------------ Private --------------------------------;
; CallFD + ThunkGeneration						;
;									;
; This function is called by all the thunks to call the real FD 	;
; coresponding routines. It performs also an emulation of the call gate ;
; behaviour.								;
;									;
; The arguments in the callers stack are copied into the local FD stack.;
; DS and SS are set up to same local data segment value.		;
;									;
; Entry:								;
;	bx	Indices of this function in the dispatch table		;
;	cx	argument count in words 				;
;									;
; History:								;
;	Monday Nov 30, 1989  -by-    Jean-Francois Peyroux [jeanp]	;
; Wrote it.								;
;-----------------------------------------------------------------------;

	    public ExitRasterizer

CallFD	    proc near

;??? Needs to put semaphores here for OS/2

; Save the world

	    push    si
	    push    di
	    push    es
	    push    ds

ifdef       WINDOWS
ifdef       PROFILE

extrn       ProfStart :far

            push    ax
            push    bx
            push    cx
            push    dx
            call ProfStart
            pop     dx
            pop     cx
            pop     bx
            pop     ax
endif
endif

; set the DS (_loadds feature)

            mov     ax, SEG_DATA_NAME
	    mov     es, ax
	    mov     dx, ss
	    mov	    es:saved_bp,bp
	    mov	    es:saved_si,si
	    mov	    es:saved_di,di
	    mov     es:saved_sp+2, dx
	    mov     ds, dx

; Switch  stack in the same way as a call gate

	    mov     si, sp
	    mov     es:saved_sp, si
	    add     si, 6 + 8		    ; 2 Ret addr + 4 push
	    mov     di, es:original_sp
	    mov     ss, ax
	    mov     sp, di

            cld                             ;all the rasterizer will assume cld
	    rep     movsw

	    mov     ax, ss
	    mov     ds, ax

cfd_dispatch:
	    shl     bx, 1
            call    dword ptr [Dispatch16+bx]

; If we GP fault in the rasterizer, the handler will return at this point
; with DX:AX set to -1. (The handler will also restore DS)

ExitRasterizer label far

	    mov     ss, saved_sp+2
	    mov     sp, saved_sp
	    mov	    bp, saved_bp
	    mov	    di, saved_di
	    mov	    si, saved_si

ifdef       WINDOWS
ifdef       PROFILE

extrn       ProfStop :far

            push    ax
            push    bx
            push    cx
            push    dx
            call ProfStop
            pop     dx
            pop     cx
            pop     bx
            pop     ax
endif
endif

; restore the world

	    pop     ds
	    pop     es
	    pop     di
	    pop     si

	    ret

CallFD	    endp

;------------------------------ Public ---------------------------------;
; Math dispatch between 286 and 386                                     ;
;									;
; Entry:								;
;									;
; History:								;
;	Monday Nov 30, 1989  -by-    Jean-Francois Peyroux [jeanp]	;
; Wrote it.								;
;-----------------------------------------------------------------------;

mathText    macro   routine
            local   Slow286

            even

            public  routine
routine     proc    near

	    cmp     IsNot386, 0 	    ;;test if it is a 386+ CPU
	    jnz     short Slow286

	    jmp     &routine&32		    ;;Fast case
Slow286:
            pop     ax                      ;;286, slow case
            push    cs                      ;;Fake a far call
            push    ax
            jmp     &routine&16
routine     endp

            endm

mathText    FixDiv
mathText    FixMul
mathText    FixMulDiv

mathText    FracMul
mathText    FracDiv
mathText    FracSqrt

public	FracSqrtFar
FracSqrtFar proc    far
	enter	0, 0
	push	ss:[bp][8]
	push	ss:[bp][6]
	call	FracSqrt
	leave
	retf	4
FracSqrtFar endp

;------------------------------ Public ---------------------------------;
; ThunkInit                                                             ;
;									;
; This function is called by all the thunks to call the real FD 	;
; coresponding routines. It performs also an emulation of the call gate ;
; behaviour.								;
;									;
; The arguments in the callers stack are copied into the local FD stack.;
; DS and SS are set up to same local data segment value.		;
;									;
; Entry:								;
;	bx	Indices of this function in the dispatch table		;
;	cx	argument count in words 				;
;									;
; History:								;
;       Wed Sep 05, 1989  -by-    Jean-Francois Peyroux [jeanp]         ;
; Wrote it.								;
;-----------------------------------------------------------------------;

ifdef   WINDOWS

extrn   GetWinFlags:far

ifdef   DEBUG

extrn   GetProfileInt:far

szTrueType	db  'TrueType', 0
szChecker       db  'checker_rasterizer', 0
szTrace         db  'trace', 0

endif
        public  @Thunk16Init

@Thunk16Init proc near

        assume  ds:DGROUP

;
;       Get the outline threshold from
;
        mov     ax, DGROUP
        mov     ds, ax
        mov     dx, nOutlineThreshold

        assume  ds:SEG_DATA_NAME

        mov     ax, SEG_DATA_NAME
        mov     ds, ax

        mov     _nOutlineThreshold, dx

        call    GetWinFlags
;
; Setup the proessor bit
;
        and     ax, (WF_CPU286 + WF_CPU186 + WF_CPU086)
        mov     IsNot386, ax                ;bit set if >= 386

        call    @GetPSP
        mov     _SystemPSP, ax

;
; Get the address of the system PSP
;

ifdef   PROFILE

extrn   ProfSetup :far
extrn   ProfSampRate :far

        push 1024           ; cf SDK doc
        push 0
        call ProfSetup
        push 4
        push 1
        call ProfSampRate
endif

ifdef   DEBUG

;       Enable the checker rasterizer if necessary

        push    cs
        push    SEG_TEXT_NAME:offset szTrueType
        push    cs
        push    SEG_TEXT_NAME:offset szChecker
        push    0
        call    GetProfileInt

        or      ax, ax
        jz      no_checker

;       Enable the checker rasterizer vector.
;       Copy the function table containing the full checker rasterizer
;       into the dafault checker rasterizer table

        push    si          ; save the worls
        push    di

        push    ds          ; es=ds
        pop     es

        mov     si, offset _Checker_full
        mov     di, offset _Checker
        mov     cx, 11
        rep     movsw

        pop     di          ; restore the world
        pop     si

no_checker:
        push    cs
        push    SEG_TEXT_NAME:offset szTrueType
        push    cs
        push    SEG_TEXT_NAME:offset szTrace
        push    0
        call    GetProfileInt
        mov     _fTrace, ax

endif
        ret

@Thunk16Init endp

;------------------------------ Public ---------------------------------;
; SetPSP and GetPSP                                                     ;
;									;
; Set/Get a  PSP                                                        ;
;									;
; Entry:								;
;       ax      PSP value                                               ;
;									;
; History:								;
;       Mon Nov 11, 1991  -by-    Jean-Francois Peyroux [jeanp]         ;
; Wrote it.								;
;-----------------------------------------------------------------------;

@SetPSP proc far

        mov bx, ax
        mov ax, 05000h      ;Set PSB function
        int 21h
        ret
@SetPSP endp


@GetPSP proc far

        mov ax, 06200h      ;Get PSB function
        int 21h
        mov ax, bx
        ret
@GetPSP endp


else

;------------------------------ Public ---------------------------------;
; Misc check selector functions                                         ;
;									;
; Entry:								;
;									;
; History:								;
;       Monday tue 25, 1990  -by-    Jean-Francois Peyroux [jeanp]      ;
; Wrote it.								;
;-----------------------------------------------------------------------;

extrn   DosGetSeg : far

        public  @FdCheckSelector

fd_proc @FdCheckSelector,far

        verr    dx
        jz      short csl_exit

        push    dx
        call    DosGetSeg

csl_exit:
        ret

@FdCheckSelector endp


endif

;------------------------------ Public ---------------------------------;
; Misc swap and debug functions                                         ;
;									;
; Entry:								;
;									;
; History:								;
;	Monday Nov 30, 1989  -by-    Jean-Francois Peyroux [jeanp]	;
; Wrote it.								;
;-----------------------------------------------------------------------;

ifdef   DEBUG

szBadFont db  'Bad Truetype font, corrupting GDI',39,'s data segment', 0

        public  @Debugger
fd_proc @Debugger

ifdef   WINDOWS

DBF_GDI             equ 00400h
DBF_ERROR           equ 08000h
DBF_FATAL           equ 0c000h

extrn   _DebugOutput:far

        push    cs
        push    offset szBadFont
        push    DBF_GDI+DBF_FATAL
        call    _DebugOutput
        add     sp,6                    ; pop off args
else
        int     3
endif
        ret
@Debugger endp

endif

        public @SWAPL
fd_proc @SWAPL

        xchg ax,dx
        xchg dh,dl
        xchg ah,al
        ret

@SWAPL  endp

        public @FSWAPL
fd_proc @FSWAPL,far

        xchg ax,dx
        xchg dh,dl
        xchg ah,al
        ret

@FSWAPL endp

SEG_TEXT_NAME    ENDS

	    END
