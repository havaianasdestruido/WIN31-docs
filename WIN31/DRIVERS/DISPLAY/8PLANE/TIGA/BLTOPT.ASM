;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: BLTOPT.ASM                                                      ;
;                                                                        ;
;------------------------------------------------------------------------;
; Updated: 01/15/92 - CC conditionally disabled                          ;
;------------------------------------------------------------------------;
.286c
MINXEXT         equ     128
MINYEXT         equ     128
OPTCC           equ     0
;
.xlist
include         debug.inc
include 	cmacros.inc
include		gdidefs.inc
include 	tiga.inc
include         externs.inc
.list
;
sBegin          Data
sLastBrush      dd      0
sLastRop        dw      0
sSrcxOrg        dw      0
sSrcyOrg        dw      0
sDstxOrg        dw      0
sDstyOrg        dw      0
sxExt           dw      0
syExt           dw      0
sbmType         dw      0
sBMagic         dw      -1
sEnd            Data

sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
sEnd		Code
;
sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
;
;
cProc   BitBLTDummy,<FAR>
	include bitblt.inc			;setup stack frame
cBegin	<nogen>
cEnd	<nogen>
;
;------------------------------------------------------------------------;
;  OptBitBlt() - returns carry set if optomized out, clr otherwise       ;
;------------------------------------------------------------------------;
cProc   OptBitBlt,<NEAR,PUBLIC>
cBegin
        cmp     xExt,MINXEXT
        jge     bigxext
        jmp     SkipOpt
bigxext:
        cmp     yExt,MINYEXT
        jge     bigyext
        jmp     SkipOpt
bigyext:
        xor     si,si
        xor     bx,bx
        xor     cx,cx
        les     di,lpDstDev             ;pointer to target device
        mov     dx,es:[di].bmType
        or      dx,dx
        jz      CantOpt1
        cmp     dx,sbmType
        jnz     CantOpt1
        cmp     eLastOp,OP_BITBLT
        jnz     CantOpt1
        mov     ax,seg_Rop
        or      ax,ax
        jz      ropF0                   ;0s          
        cmp     ax,0FFh                 
        jz      ropF0                   ;1s
        cmp     ax,0F0h
        jz      ropF0                   
if OPTCC
        cmp     ax,0CCh                 
        jnz     CantOpt1                
;------------------------------------------------------------------------;
;  Rop is CC                                                             ;
;------------------------------------------------------------------------;
        cmp     ax,sLastRop
        jnz     CantOpt1
        les     di,lpSrcDev             ;pointer to source
        mov     ax,es:[di].bmType
        or      ax,ax
        jz      CantOpt1
        cmp     ax,sbmType
        jnz     CantOpt1
        mov     ax,sSrcxOrg
        cmp     ax,SrcxOrg
        mov     ax,sDstxOrg
        cmp     ax,DstxOrg
;
        mov     ax,sDstxOrg
        cmp     ax,DstxOrg
        jnz     CantOpt1
        mov     ax,sDstyOrg
        cmp     ax,DstyOrg
        jnz     CantOpt1
        mov     ax,sxExt
        cmp     ax,xExt
        jnz     CantOpt1
        mov     ax,syExt
        cmp     ax,yExt
        jnz     CantOpt1
        stc
        jmp     ExitOpt                
endif
CantOpt1:
        jmp     short   CantOptomize
;------------------------------------------------------------------------;
;  ropF0 code                                                            ;
;------------------------------------------------------------------------;
ropF0:
        cmp     ax,sLastRop
        jnz     CantOptomize
        mov     ax,sDstxOrg
        cmp     ax,DstxOrg
        jnz     CantOptomize
        mov     ax,sDstyOrg
        cmp     ax,DstyOrg
        jnz     CantOptomize
        mov     ax,sxExt
        cmp     ax,xExt
        jnz     CantOptomize
        mov     ax,syExt
        cmp     ax,yExt
        jnz     CantOptomize
        mov     bx,word ptr lpPBrush
        mov     cx,word ptr lpPBrush+2
        mov     es,cx
        mov     si,es:[bx].pbsMagic
        cmp     si,sBMagic
        jnz     CantOptomize
        cmp     bx,word ptr sLastBrush
        jnz     CantOptomize
        cmp     cx,word ptr sLastBrush+2
        jnz     CantOptomize
        stc
        jmp     ExitOpt                
CantOptomize:
        mov     sbmType,dx
        mov     word ptr sLastBrush,bx
        mov     word ptr sLastBrush+2,cx
        mov     sBMagic,si
;
        mov     ax,SrcxOrg
        mov     sSrcxOrg,ax
        mov     ax,SrcyOrg
        mov     sSrcyOrg,ax
;
        mov     ax,DstxOrg
        mov     sDstxOrg,ax
        mov     ax,DstyOrg
        mov     sDstyOrg,ax
;
        mov     ax,xExt
        mov     sxExt,ax
        mov     ax,yExt
        mov     syExt,ax
;
        mov     ax,seg_Rop
        mov     sLastRop,ax
        mov     eLastOp,OP_BITBLT
SkipOpt:
        clc
        jmp     short   ExitOpt
ExitOpt:
cEnd
sEnd		Code
end
