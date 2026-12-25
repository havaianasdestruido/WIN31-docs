page   60,132
TITLE  Colour Information Functions
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:        ColorInf.asm
;/*  ?
;/* Description:        Get the RGB values associated with a given index
;/*                     either in a structure or in registers
;/* Entry Points:
;/* Publics:            ColorInfo
;/*                     GetRGBOfIndex
;/*
;/* Externals:          ColourTranslate
;/*
;/* Local Routines:     NONE
;/*
;/* Programmer:         Roger Campbell
;/*
;/* Version: 1.01
;/*
;/* Date:               12-Dec-89
;/*
;/* Change Activity:    Taken from Microsoft code 12 Dec 1989
;/*                     substantial changes only to GetRgbOfIndex
;/*
;/*
;/*    <01<  12-3-90  PRH     DI saved on entry, GetRGBOfIndex
;/*                           preserves CH for the caller (Colour.Asm)
;/*    <20<  26-3-90  RJN     Fixed Palette
;/*    <D33< PRH - 1/6/90  Save/restore 32-bit regs at entry and exit
;/*
;/***************************************************************************
.286


.xlist
include         CMACROS.INC
include         xequ.inc
include         xmac.inc
include         xdata.inc
.list

subttl          Code Area
page +
sBegin  Code
assumes cs,Code
assumes ds,Data

externNP    ColourTranslate             ;in COLOUR.ASM

;/*----------------------------------------------------------------------------
;/* Routine Name:       Colorinfo
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Get the RGB values associated with a given index
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:    lpDevice        dword ptr   Pointer to device
;/*                     ColorIn         dword       colour (RGB or physical)
;/*                     lpPColour       dword ptr   Pointer colour index
;/*
;/*
;/* Assumptions:
;/* Entry:
;/*      <register>     <description>
;/*
;/* Exit:
;/*     IF lpPColour is null on entry then ColorIn is an index
;/*        and we return the corresponding RGB as follows:-
;/*     {
;/*        DL:AX        contains the RGB value corresponding to the index
;/*        DH           must be zero.
;/*     }
;/*     ELSE lpPColour not null on entry then ColorIn is an RGB and we return
;/*          the index of closest RGB in byte pointed to by lpPColour, and
;/*          closest RGB as follows:-
;/*     {
;/*        DL:AX        contains the RGB of the closest match
;/*        DH           must be zero.
;/*     }
;/*        AL           RED value.
;/*        AH           GREEN value.
;/*        DL           BLUE value.
;/*
;/* Used:
;/*      ES,DI
;/*
;/*
;/*----------------------------------------------------------------------------

cProc   ColorInfo, <FAR,PUBLIC,PASCAL,WIN>   ;<D33< save of SI,DI by macro

        parmD   lpDevice                ;Pointer to device
        parmD   ColorIn                 ;Input colour (RGB or index)
        parmD   lpPColour               ;Pointer to index

cBegin
.386
        winentry                        ;<D33< save 32-bit regs
        push    ds                      ; <20< Get access to data segment in
        pop     fs                      ; <20< fs
        cmp     seg_lpPColour,0         ;are we to return the RGB colour for
                                        ;the index passed?
        je      CIReturnRGBColour       ;yes! return RGB colour for index passed

CIReturnPhysicalColour:
        les     di,lpPColour            ;now ES:DI points to PCOLOR data
                                        ;structure
        mov     ax, off_ColorIn         ;get passed RGB colour into DX:AX
        mov     dx, seg_ColorIn         ;now AL has RED, AH has GREEN,
                                        ;    DL has BLUE of colour that GDI
                                        ;wants to match up to.
        cmp     fs:[AssumeIndex],true   ; <20< if Control requested assume index
        je      CIIndex                 ; <20< we will
        cmp     fs:[FixedPalette],true  ; <20< otherwise, if fixed palette load
        je      CINotIndex              ; <20< we can't have an index
        or      dh, dh                  ; <20< is it already an index (dh=0ffh)
        js      CIIndex                 ; <20< yes, index is in al

CINotIndex:                             ; <20<
        cCall   ColourTranslate         ; now AL has RED, AH has GREEN
                                        ; DL has BLUE of best fit colour
                                        ; DH has index for this colour
        mov     es:[di],dh              ; copy physical colour into structure
                                        ; and return the best fit RGB colour
                                        ; in DL:AX
        jmp     short CIExit

CIIndex:                                ; <20<
        mov     es:[di],al              ; <20<
        jmp     short CIExit

CIReturnRGBColour:
        mov     ax,off_ColorIn          ;get the colour index passed into AX
        sub     ah, ah                  ;or we have trouble in protected mode!!
                                        ; <20< removed greyscale code
        call    GetRGBOfIndex           ;ax=colour index

CIExit:

;At this point:
;       AL has the RED value.
;       AH has the GREEN value.
;       DL has the BLUE value.

        xor     dh,dh                   ;make sure DH is 0
        winexit                         ;<D33< restore 32-bit regs
cEnd

;/*----------------------------------------------------------------------------
;/* Routine Name:       GetRGBOfIndex
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Returns the RGB of a given index
;/*
;/* Variables:          Palette
;/*
;/* Stack Variables:    None
;/*
;/* Assumptions:        The data segment always holds a full 256 entry
;/*                     copy of the palette
;/*
;/* Entry:
;/*      <register>     <description>
;/*         AL           Colour index
;/*
;/* Exit:
;/*      <register>     <description>
;/*         AL           Red value.
;/*         AH           Green value.
;/*         DL           Blue value.
;/*
;/* Used:
;/*         BX
;/*
;/* Assumes:
;/*         DS is set to Data segment
;/*
;/*----------------------------------------------------------------------------

public  GetRGBOfIndex                   ; <20< removed FAR version of this
GetRGBOfIndex   proc near               ; <20< and rewrote to use palette
        assumes ds, Data                ; <20< from data segment

        sub     ah, ah                  ; <20< convert byte index to word
        mov     bx, DataOFFSET Palette  ; <20< get base of system palette
        add     bx, ax                  ; <20< there are three bytes per entry
        shl     ax, 1                   ; <20< entry = [(3 * index) + base]
        add     bx, ax                  ; <20<
        mov     ax, [bx]                ; <20< al = Red, ah = Green
        mov     dl, [bx+2]              ; <20< dl = Blue
        ret

GetRGBOfIndex   endp

sEnd    Code
end

