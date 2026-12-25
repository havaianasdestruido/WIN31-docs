;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: CONTROL.ASM                                                     ;
;                                                                        ;
;  This module contains the driver Escape functions. Calls by an app to  ;
;  the GDI Escape function are translated by GDI into the Control()      ;
;  function defined here. Control is defined so that device specific     ;
;  commands can be issued that are not supported by GDI.                 ;
;                                                                        ;
;  Control() - Execute an Escape function                                ;
;                                                                        ;
;  The following escape functions are supported here:                    ;
;                                                                        ;
;  QueryEscSupport                                                       ;
;  GetTechnology                                                         ;
;  GetColorTable                                                         ;
;  SetColorTable                                                         ;
;                                                                        ;
;------------------------------------------------------------------------;
;  02/15/91 - Original version written - J.G.Littleton                   ;
;  03/11/91 - Infinite loop bug - M.Asal                                 ;
;  06/15/91 - Added rev to GetTech escape - JGL                          ;                				 
;  07/12/91 - Clamped size request for getcolortable  - MAD              ;
;  09/26/91 - GetColorTable returns entry in full palette  -JO           ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
page            ,132
.286c
;
.xlist
include         debug.inc
include         cmacros.inc
include         tiga.inc
include         externs.inc
.list
;
sBegin          Data
TechString      db      'TIGA1.6',0		
TechStringLen   equ     $-DataOFFSET TechString
sEnd            Data
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
ESC_SETCOLORTABLE   equ     4
ESC_GETCOLORTABLE   equ     5
ESC_QUERYESCSUPPORT equ     8
ESC_GETTECHNOLOGY   equ     20

;------------------------------------------------------------------------;
;  Control() - Execute an escape function                                ;
;------------------------------------------------------------------------;
cProc   Control,<FAR,PUBLIC>,<si,di>
        parmD   lpDevice
        parmW   Function
        parmD   lpInData
        parmD   lpOutData
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_control
        int     10h
        pop     ax
endif
if      break_wdeb386
        int     1
endif
        xor     ax,ax                   ;assume failure                  
        cmp     Function,ESC_QUERYESCSUPPORT
        jne     not_queryescsupport
        cCall   QueryEscSupport
        jmp     short ExitControl
not_queryescsupport:
        cmp     Function,ESC_SETCOLORTABLE                                    
        jne     not_setcolortable
        cCall   GetColorTable
        jmp     short ExitControl
not_setcolortable:
        cmp     Function,ESC_GETCOLORTABLE
        jne     not_getcolortable
        cCall   GetColorTable
        jmp     short ExitControl
not_getcolortable:
        cmp     Function,ESC_GETTECHNOLOGY
        jne     not_gettechnology
        cCall   GetTechnology
        jmp     short ExitControl
not_gettechnology:
ExitControl:
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd

;------------------------------------------------------------------------;
;  QueryEscSupport (Escape #8)                                           ;
;------------------------------------------------------------------------;
cProc QueryEscSupport,<NEAR,PUBLIC>
cBegin
        mov     ax,1                    ;assume we support escape
        cmp     word ptr lpInData+2,0
        jz      EscNotSupported
        push    es
        les     bx,lpInData
        mov     bx,word ptr es:[bx]     ;get function to check
        pop     es
        cmp     bx,ESC_QUERYESCSUPPORT
        jz      ExitQueryEscSupport
        cmp     bx,ESC_GETTECHNOLOGY
        jz      ExitQueryEscSupport
        cmp     bx,ESC_SETCOLORTABLE                                    
        jnz     @F
        cmp     ePSize,1                ;q: are we color?
        jnz     ExitQueryEscSupport     ;y: then we support setcolor
@@:                                     ;n: fall through and fail
        cmp     bx,ESC_GETCOLORTABLE
        jnz     @F
        cmp     ePSize,1
        jnz     ExitQueryEscSupport
@@:
EscNotSupported:
        xor     ax,ax
ExitQueryEscSupport:
cEnd

;------------------------------------------------------------------------;
;  GetColorTable (Escape #5) - This escape retrieves an RGB color table  ;
;  entry and copies it to location pointer to by lpOutData.              ;
;                                                                        ;
;  short *lpIndata;  pointer to color table index                        ;
;  long  *lpOutdata; pointer to long RGB color value we output           ;
;                                                                        ;
;  Returns positive if successful, negative otherwise                    ;
;------------------------------------------------------------------------;
cProc GetColorTable,<NEAR,PUBLIC>
cBegin
        les     si,lpInData             ;get pointer to index
        mov     bx,es                   ;q: valid ptr?
        or      bx,si
        jz      ExitGetColorTable       ;n: exit
        mov     bx,es:[si]              ;y: get 
        cmp     NumberOfColors,bx
        jc      ErrorGetColorTable
        les     di,lpOutData            ;get ptr where to put RGB
        mov     si,DataOFFSET TIGAPalette   ;get ptr to palette
        assumes ds,nothing
        shl     bx,2
        add     si,bx
        movsb                           ;set RED and GREEN values
        movsb
        movsb                           ;set BLUE value
        xor     ax,ax                   ;return 0 for high byte of xRGB
        stosb                           
        mov     ax,1                    ;return success code
        jmp     short ExitGetColorTable
ErrorGetColorTable:                     
        xor     ax,ax                   ;return error
ExitGetColorTable:
cEnd


;------------------------------------------------------------------------;
;  GetTechnology (Escape #20) - This escape retrieves the general        ;
;  technology for a printer. lpOutData points to an array of chars       ;
;  (DDK docs don't say how big) where a string is placed (ie: postscript);
;  In our case we copy "TIGA" to the buffer so applications can          ;
;  detect they are running with the TIGA windows driver.                 ;
;                                                                        ;
;  Returns 1 if successful, zero otherwise                               ;
;------------------------------------------------------------------------;
cProc GetTechnology,<NEAR,PUBLIC>
cBegin
        mov     si, DataOFFSET TechString
        les     di, lpOutData 		
        mov     cx, TechStringLen
        rep     movsb
        mov     ax,1                    ;return success code
cEnd
sEnd            Code
end


