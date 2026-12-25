;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: ENUM.ASM                                                        ;
;                                                                        ;
;  This module contains functions associated with the enumeration of     ;
;  objects. The following routines are defined here:                     ;
;                                                                        ;
;  EnumObj()    - Enum pens, brushes, colors                             ;
;  EnumDFonts() - Enum fonts                                             ;
;                                                                        ;
;------------------------------------------------------------------------;
;  03/24/91 - 8 EGA colors no longer enumerated first - JGL              ;
;------------------------------------------------------------------------;
bpp1_fix        equ     1
new_pals        equ     1

page            ,132
title           Enumerate Pens and Brushes
.286c
;
;
.xlist
include         debug.INC
include         CMACROS.INC
include         TIGA.INC
include         EXTERNS.INC
.list
;
;
if      new_pals
;-----
;-----
else
;-----
subttl          Data Area
page +
createSeg       _PLANE4,Plane4Seg,word,public,CODE
sBegin          Plane4Seg
externB         Palette4                        ;in PALETTE.DAT
externFP        LoadPlane4                      ;in OUTPUT.ASM
sEnd            Plane4Seg
;
;
createSeg       _PLANE8,Plane8Seg,word,public,CODE
sBegin          Plane8Seg
externB         Palette8                        ;in PALETTE.DAT
externFP        LoadPlane8                      ;in OUTPUT.ASM
sEnd            Plane8Seg
;-----
endif   ;new_pals
;
;
sBegin          Data
public  Palette1
Palette1        db      0,0,0,0ffh,0ffh,0ffh
;
EGAColourTable                  label   byte
                db      0,0,0         ;black
                db      0ffh,0ffh,0ffh      ;white
                db      0ffh,0,0              ;red
                db      0,0ffh,0              ;green
                db      0,0,0ffh              ;blue
                db      0ffh,0ffh,0           ;yellow
                db      0ffh,0,0ffh           ;magenta
                db      0,0ffh,0ffh           ;cyan

if      palette_support
if      new_pals
;-----
        externB Palette
;-----
else
;-----
        externB adPalette
;-----
endif   ;new_pals
endif   ;palette_support

sEnd            Data
;
;
subttl          Code Area
page +
createSeg       _INIT,InitSeg,word public,CODE
sBegin          InitSeg
assumes         cs,InitSeg
assumes         ds,Data
;
;
externW         GIDSNbrofColours                ;in INIT.ASM
;
;
cProc           EnumObj,<FAR,PUBLIC>,<si,di>
;
        parmD   lpDstDev
        parmW   Style
        parmD   lpCallbackFunc
        parmD   lpClientData
;
        localD  lpLogObj
        localD  PaletteAddress
        localB  LocalColourFormat
        localV  LogicalObject,10
;
cBegin

if      trace_entries
        push    ax
        mov     ax,0e00h+techar_enumobj
        int     10h
        pop     ax
endif
;
;First, setup the address of the correct palette (1 & 4 bpp only).
;
        mov     al,ePSize               ;grab this before we wreck DS
        mov     LocalColourFormat,al    
;
if      bpp1_fix        
        cmp     al,1                            ;monochrome board?
        jne     not1                            ;nope, try 4 bits per pixel
        mov     seg_PaletteAddress,ds           ;set to our monochrome palette
        mov     off_PaletteAddress,DataOFFSET Palette1
        jmp     short EODispatch                ;
not1:
endif
if      palette_support
;-----
        mov     seg_PaletteAddress,ds
if      new_pals
;-----
        mov     off_PaletteAddress,DataOFFSET Palette
;-----
else
;-----
        mov     off_PaletteAddress,DataOFFSET adPalette
;-----
endif   ;new_pals
;-----
else
;-----
ife     bpp1_fix

        cmp     al,1                            ;monochrome board?
        jne     EO4Plane                        ;nope, try 4 bits per pixel
        mov     seg_PaletteAddress,ds           ;set to our monochrome palette
        mov     off_PaletteAddress,DataOFFSET Palette1
        jmp     short EODispatch                ;
endif
;
EO4Plane:
        cmp     al,4                            ;4 plane board?
        jne     EO8Plane                        ;nope, it's 8 planes
        cCall   LoadPlane4                      ;go get the Plane4 segment
        mov     seg_PaletteAddress,si           ;
        mov     off_PaletteAddress,Plane4SegOFFSET Palette4
        jmp     short EODispatch                ;
;
EO8Plane:
        cCall   LoadPlane8                      ;go get the Plane8 segment
        mov     seg_PaletteAddress,si           ;
        mov     off_PaletteAddress,Plane8SegOFFSET Palette8
;-----
endif   ;palette_support
;
EODispatch:
        mov     ax,1                            ;assume it's a bad function
        mov     bx,Style                        ;get the enumeration type
        dec     bx                              ;is Style=1=Pen?
        jz      EnumeratePen                    ;yes, go enumerate the pen
        dec     bx                              ;is Style=2=Brush?
        jz      EnumerateBrush                  ;yes, go enumerate the brush
;
EOExitPoint:
        jmp     EOExit                          ;if not, it's a bad Style
;
;
subttl          Enumerate Pens
page +
public  EnumeratePen
EnumeratePen:
;
;We need to enumerate all of our solid pens.  Programs such as EXCEL assume
;that the first 8 pens returned are the EGA colours.  Thus, we return the
;RGBs of the 8 default EGA colours first.
;
        lea     cx,ss:LogicalObject             ;set up pointer to LOGPEN
        mov     off_lpLogObj,cx                 ;
        mov     seg_lpLogObj,ss                 ;
        xor     cx,cx                           ;initialise the LOGPEN fields
        mov     word ptr LogicalObject,cx       ;return only solid pens
        mov     word ptr LogicalObject+2,cx     ;
        mov     word ptr LogicalObject+4,cx     ;
;
public  EnumerateEGAPens
EnumerateEGAPens:
        mov     bx,InitSegOFFSET EnumerateNormalPensLoop
        cmp     LocalColourFormat,1             ;is this a monochrome board?
        je      EnumerateNormalPens             ;yes, skip EGA pen enumeration
        jmp     EnumerateNormalPens             ;TMP CODE (JGL)
        mov     cx,8                            ;there are 8 EGA pens to enum
        mov     si,DataOFFSET EGAColourTable    ;BX points at our EGA palette
        mov     bx,InitSegOFFSET EnumerateEGAPensLoop
                                                ;get address to loop back to
;
public  EnumerateEGAPensLoop
EnumerateEGAPensLoop:
        jmp     short EnumerateNormalPensLoop   ;go do common work
;
public  EnumerateNormalPens
EnumerateNormalPens:
        mov     cx,cs:GIDSNbrofColours          ;get nbr of colours as loop ctr
        lds     si,PaletteAddress               ;setup address of palette
;
public  EnumerateNormalPensLoop
EnumerateNormalPensLoop:
        lodsw                                   ;get the RED+GREEN
        mov     dx,ax                           ;get it into DX for call
        lodsb                                   ;get the BLUE
        xor     ah,ah
;
EPPutRGBInPen:
        mov     LogicalObject+6,dx              ;put in the RED+GREEN
        mov     LogicalObject+8,ax              ;put in the BLUE and extra byte
;
;Now, our LOGPEN is ready to be sent back to the caller:
;
        pusha                                   ;save the world
        push    ds                              ;
        push    es                              ;
        arg     lpLogObj                        ;
        arg     lpClientData                    ;
        cCall   lpCallbackFunc                  ;go call the "caller"
        or      ax,ax                           ;has caller ordered us to stop
                                                ;enumerating?
        pop     es                              ;(restore saved registers)
        pop     ds                              ;
        popa                                    ;
        jz      EOExitPoint                     ;yes, we're done enumerating
        dec     cx                              ;do a loop maneuver
        jcxz    EPCheckForDone                  ;we're done!
        jmp     bx                              ;go loop to preset address
;
EPCheckForDone:
;
;Since we have two loops, we need to check to see which one we're coming
;from.  If we're coming out of the EGA enum loop, we need to change to
;loop from the main colour loop.
;
        cmp     bx,InitSegOFFSET EnumerateNormalPensLoop
                                                ;are we coming from the main
                                                ;colour loop?
        je      EOExitPoint                     ;yes, we're really done
        mov     bx,InitSegOFFSET EnumerateNormalPensLoop
                                                ;no, set up for main colour loop
        jmp     EnumerateNormalPens             ;and go enter that loop
;
;
subttl          Enumerate Solid Brushes
page +
public  EnumerateBrush
EnumerateBrush:
;
;We need to enumerate all of our solid brushes.  Programs such as EXCEL assume
;that the first 8 brushes returned are the EGA colours.  Thus, we return the
;RGBs of the 8 default EGA colours first.
;
        lea     cx,ss:LogicalObject             ;set up pointer to LOGBRUSH
        mov     off_lpLogObj,cx                 ;
        mov     seg_lpLogObj,ss                 ;
        xor     cx,cx                           ;initialise the LOGBRUSH fields
        mov     word ptr LogicalObject,cx       ;put the solid style into the
                                                ;LOGBRUSH structure
        mov     word ptr LogicalObject+6,cx     ;clear unused fields of LOGBRUSH
        mov     word ptr LogicalObject+8,cx     ;
        mov     word ptr LogicalObject+10,cx    ;
;
public  EnumerateEGABrushes
EnumerateEGABrushes:
        mov     bx,InitSegOFFSET EnumerateNormalBrushesLoop
        cmp     LocalColourFormat,1             ;is this a monochrome board?
        je      EnumerateNormalBrushes          ;yes, skip EGA brush enumeration
        jmp     EnumerateNormalBrushes          ;TMP CODE (JGL)
        mov     cx,8                            ;there are 8 EGA brushes to enum
        mov     si,DataOFFSET EGAColourTable    ;BX points at our EGA palette
        mov     bx,InitSegOFFSET EnumerateEGABrushesLoop
                                                ;get address to loop back to
;
public  EnumerateEGABrushesLoop
EnumerateEGABrushesLoop:
        jmp     short EnumerateNormalBrushesLoop;and go do common work
;
public  EnumerateNormalBrushes
EnumerateNormalBrushes:
        mov     cx,cs:GIDSNbrofColours          ;get nbr of colours as loop ctr
        lds     si,PaletteAddress               ;setup address of palette
;
public  EnumerateNormalBrushesLoop
EnumerateNormalBrushesLoop:
        lodsw                                   ;get the RED+GREEN
        mov     dx,ax                           ;get it into DX for call
        lodsb                                   ;get the BLUE and extra byte
        xor     ah,ah
;
EBPutRGBInBrush:
        mov     LogicalObject+2,dx              ;get in the RED+GREEN
        mov     LogicalObject+4,ax              ;get in the BLUE and extra byte
;
;Now, our LOGBRUSH is ready to be sent back to the caller:
;
        pusha                                   ;save the world
        push    ds                              ;
        push    es
        arg     lpLogObj                        ;
        arg     lpClientData                    ;
        cCall   lpCallbackFunc                  ;go call the "caller"
        or      ax,ax                           ;has caller ordered us to stop
                                                ;enumerating?
        pop     es                              ;(restore saved registers)
        pop     ds                              ;
        popa                                    ;
        jz      EOExit                          ;yes, we're done enumerating
        dec     cx                              ;do a loop maneuver
        jcxz    EBCheckForDone                  ;we're done!
        jmp     bx                              ;go loop to preset address
;
EBCheckForDone:
;
;Since we have two loops, we need to check to see which one we're coming
;from.  If we're coming out of the EGA enum loop, we need to change to
;loop from the main colour loop.
;
        cmp     bx,InitSegOFFSET EnumerateNormalBrushesLoop
                                                ;are we coming from the main
                                                ;colour loop?
        je      EOExit                          ;yes, we're really done
        mov     bx,InitSegOFFSET EnumerateNormalBrushesLoop
                                                ;no, set up for main colour loop
        jmp     EnumerateNormalBrushes          ;and go enter that loop
;
EOExit:
if      trace_entries
        push    ax
        mov     ah,0eh
        mov     al,46   ;.
        int     10h
        pop     ax
endif
cEnd
;
;
subttl          Enumerate Device Fonts Function
page +
cProc           EnumDFonts,<FAR,PUBLIC>
;
        parmD   lpDstDev
        parmD   lpFaceName
        parmD   lpCallbackFunc
        parmD   lpClientData
;
cBegin
;
;This device has no hardware fonts.  We therefore return a code of AX = 1:
;
if      trace_entries
        push    ax
        mov     ah,0eh
        mov     al,70   ;F
        int     10h
        pop     ax
endif
        mov     ax,1
if      trace_entries
        push    ax
        mov     ah,0eh
        mov     al,46   ;.
        int     10h
        pop     ax
endif
cEnd
;
;
sEnd            InitSeg
end
