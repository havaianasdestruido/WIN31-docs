;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: FBORDER.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with graphics output.       ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  FastBorder() - Frame rect/patn frame rect type function.              ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  03/27/91 - Changed to call upload_brush      - MAD                    ;
;  08/19/91 - Operation flag set for call optomization               JGL ;
;  12/15/91 -  Bounds checking                    ...J.Ort
;------------------------------------------------------------------------;
break_wdeb386   equ     0
dword_color_parm        equ     0
new_struc_def   equ     0
page            ,132
title           Fast Border Support for TiGA
.286c
;
.xlist
include         debug.INC
include         CMACROS.INC
include         TIGA.INC
include         EXTERNS.INC
incDrawMode     equ     1
incLogical      equ     1
include         gdidefs.inc
.list
;
sBegin          Data

externD GspPatternBuff
sEnd
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data

;
externNP upload_brush
;
subttl          Fast Border Function
page +
cProc           FastBorder,<FAR,PUBLIC>,<es,si,di>
;
        parmD   lpRect
        parmW   HorizBorderThick
        parmW   VertBorderThick
        parmD   Rop
        parmD   lpDstDev
        parmD   lpPBrush
        parmD   lpDrawMode
        parmD   lpClipRect
;
cBegin
;
;Even though we are passed a Rop3, USER.EXE will only ever call us in
;either brush replace mode or in XOR brush mode.  Thus, we need only
;check which of these functions are required.  In addition,
;all borders are done opaquely.
;
;First, set the clipping rectangle:
;
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_fborder
        int     10h
        pop     ax
endif

if      break_wdeb386
        int     1
endif
        mov     eLastOp,OP_FASTBORDER

        cmp     seg_lpClipRect,0                ;any clipping rectangle?
        je      FBSendCoordinates               ;nope skip setting it
        mov     ax,ds
        mov     es,ax
        lds     si,lpClipRect                   ;DS:SI --> clipping rect
        assumes ds,nothing
        lodsw                                   ;get starting X
        mov     dx,ax                           ;into DX
        lodsw                                   ;get starting Y
        mov     cx,ax                           ;into CX
        lodsw                                   ;get ending X
        mov     bx,ax                           ;into BX
        lodsw                                   ;get ending Y into AX
        assumes ds,Data
        cmp     bx,dx                           ;is clip window = 0?
        jbe     FBGoodExit                      ;yes, leave successfully
        cmp     ax,cx                           ;is clip window = 0?
        jbe     FBGoodExit                      ;yes, leave successfully
        dec     ax                              ;clip rect is 1 too big
        push    ax                              ;send the clip rectangle
        dec     bx                              ;clip rect is 1 too big
        push    bx                              ;
        push    cx                              ;
        push    dx                              ;
        push    4                               ;send argument length = 4
        push    SetClippingRect                 ;send command
        cCall   _dm_cmd                         ;
        add     sp,12                           ;fix the stack
;
public  FBSendCoordinates
FBSendCoordinates:
        push    VertBorderThick                 ;
        push    HorizBorderThick                ;
        lds     si,lpRect                       ;get the rectangle
        lodsw                                   ;get starting X
        mov     dx,ax                           ;into DX
        lodsw                                   ;get starting Y
        mov     cx,ax                           ;into CX
        push    ds
        mov     ax,es
        mov     ds,ax
        mov     ax,eHRes
        mov     bx,eVRes
        pop     ds
        cmp     dx,ax
        jg      FBBadExit
        cmp     cx,bx
        jg      FBBadExit
        lodsw                                   ;get ending X
        or      ax,ax
        jl      FBBadExit
        mov     bx,ax                           ;into BX
        lodsw                                   ;get ending Y into AX
        or      ax,ax
        jl      FBBadExit
        sub     bx,dx                           ;get xExt into BX
        sub     ax,cx                           ;get yExt into AX
        push    ax                              ;send the coordinates
        push    bx                              ;
        push    cx                              ;
        push    dx                              ;
;
FBGetBrush:
        lds     si,lpPBrush                     ;get the brush in DS:SI
        mov     ax,ds                           ;is there a brush?
        or      ax,si                           ;
        jnz     FBBrushPresent                  ;nope, nothing to draw
;
public  FBBrushError
FBBrushError:
;
;There is either no brush or a hollow brush. Leave
;the FastBorder routine successfully.
;
        add     sp,12                           ;fix the stack
;
FBGoodExit:
        mov     ax,1                            ;set success code
        jmp     FBExit                          ;and leave successfully
;
public  FBBrushPresent
FBBrushPresent:
;
        les     di,lpDrawMode           ;pointer to DRAWMODE data structure
        mov     cx,word ptr es:[di].TextColor
        mov     dx,word ptr es:[di].bkColor
        les     di,lpDstDev
        call    upload_brush
        cmp     bl,BS_HOLLOW
        jz      FBBrushError
        push    dx                              ;send brush background color
        push    cx                              ;send brush foreground color
        shl     bx,1
        push    bx                              ;send brush flags
;
public  FBGetRop
FBGetRop:
        mov     ax,seg_Rop                      ;get the ternary Rop
        mov     dx,XORMode                      ;assume an XOR brush
        cmp     al,5ah                          ;is it an XOR?
        je      FBSendRop                       ;yes, go send it!
        xor     dx,dx                           ;assume a replace mode brush
.errnz          ReplaceMode
        cmp     al,0f0h                         ;is it replace?
        je      FBSendRop                       ;yes, go send it!
if      dword_color_parm
        add     sp,22
else
        add     sp,18                           ;fix the stack
endif
        xor     ax,ax                           ;otherwise, it's an error
        jmp     short FBExit                    ;get out with error return
;
FBSendRop:
        push    dx                              ;send the TI GSP function
if      dword_color_parm
        push    12
else
        push    10                              ;send length of parameters
endif
        push    FastBorderRect                  ;send the function
        call    _dm_cmd                         ;call TiGA
if      dword_color_parm
        add     sp,28
else
        add     sp,24                           ;fix the stack
endif
        mov     ax,1                            ;set success code
;
        jmp     short FBExit
FBBadExit:
        add     sp,4
        push    -1
        sub     sp,6
        push    4                       ;send argument length = 4
        push    SetClippingRect         ;send command
        cCall   _dm_cmd                 
        add     sp,12                   ;fix the stack

FBExit:
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd                                            ;and return it to caller
;
;
sEnd            Code
end
