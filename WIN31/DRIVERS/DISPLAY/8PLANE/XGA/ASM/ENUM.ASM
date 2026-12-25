page   60,132
TITLE  Enumerate the expressway Pens and Brushes
SUBTTL IBM Confidential
;/***************************************************************************
;/* Module Name:        Enum.asm
;/*
;/* Description:        Enumerates solid pens and brushes only, hardware fonts
;/*                     returned as not supported.
;/*
;/* Entry Points:
;/* Publics:            GetSystemColors
;/*                     EnumObj
;/*                     EnumDFonts
;/*
;/* Externals:          CallBackFunc
;/*
;/* Local Routines:     NONE
;/*
;/* Programmer:         Roger Campbell
;/*
;/* Date:               11 Dec 1989
;/*
;/* Change Activity:    Taken from Microsofts code 11 Dec 1989.
;/*                     All changes are generally asthetic or purely
;/*                     documentation changes.
;/*
;/*    <20<  26-3-90  RJN     Fixed Palette + rewrote get system colours
;/*   <D33<  1/6/90   PRH     Save/restore 32-bit regs at entry and exit
;/*  <P110<  13/6/90  GT      Fix the loop induced hang
;/*
;/***************************************************************************
.286

.xlist
include CMACROS.INC
include xgdidefs.inc
include xequ.inc
include xdata.inc
include xmac.inc
.list

DoubleWord  struc
    lo  dw  ?
    hi  dw  ?
DoubleWord  ends

LogicalColor    struc
    lcRed   db  0
    lcGreen db  0
    lcBlue  db  0
    lcSpare db  0
LogicalColor    ends


;----------------------------------------------------------------------------
;
; Microsoft tell us to send the first enumerations as the original 8 EGA
; compatible colours as in the table below but starting with white.
; However the system palette is not in the same order as the EGA table,
; but even so Microsoft seem to ignore this fact and return the colours
; starting with the last entry in the palette of 16 or 20 colours and then
; proceed to work backwards through the entries.
; In this situation there seems little else to do, but to do as they do not as
; they say !!
;
; EGAColourTable
;                db      0,0,0                 ; black
;                db      0ffh,0ffh,0ffh        ; white
;                db      0ffh,0,0              ; red
;                db      0,0ffh,0              ; green
;                db      0,0,0ffh              ; blue
;                db      0ffh,0ffh,0           ; yellow
;                db      0ffh,0,0ffh           ; magenta
;                db      0,0ffh,0ffh           ; cyan
;----------------------------------------------------------------------------


subttl          Code Area
page +
createSeg       _ENUM,EnumSeg,word public,CODE
sBegin          EnumSeg
assumes         cs,EnumSeg
assumes         ds,Data
;/*----------------------------------------------------------------------------
;/* Routine Name:       GetSystemColors
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Get the number of colours and the location of the
;/*                     palette.
;/*
;/* Variables:
;/*
;/*
;/*
;/* Stack Variables:    NONE
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Exit:
;/*      <register>     <description>
;/*          CX         = number of system colours
;/*       DS:SI         => last system palette entry
;/*
;/*
;/*
;/*----------------------------------------------------------------------------

cProc   GetSystemColors, <NEAR, PUBLIC>
cBegin
.386                                            ;<20< rewrote this totally
        mov     si, DataOFFSET Palette          ;set to base of palette
        mov     cx, [SystemPaletteColors]       ;set cx = no of system pal cols
        cmp     cx, 20                          ;if 20, we want to use
        jne     GSCFixed                        ;table of system colors
        mov     si, DataOFFSET SystemColors     ;instead of full palette
GSCFixed:
        mov     ax, cx                          ;get no of colours
        add     ax, cx                          ;x3 for RGB
        add     ax, cx                          ;
        sub     ax, 3                           ;step back to last entry
        add     si, ax                          ;si points to last colour

cEnd
;/*----------------------------------------------------------------------------
;/* Routine Name:       EnumObj
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:
;/*
;/* Variables:          lpLogObj        dword ptr
;/*                     LogicalObject   array
;/*
;/*
;/* Stack Variables:    lpDstDev        dword ptr       struc of type PDEVICE
;/*                     Style           word            pen (1), brush (2)
;/*                     lpCallbackFunc  dword ptr       user supplied callback
;/*                     lpClientData    dword ptr       user supplied data
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*
;/*
;/* Exit:
;/*      <register>     <description>
;/*          AL         = 1 if none enumerated
;/*
;/*
;/*
;/*
;/*----------------------------------------------------------------------------

cProc           EnumObj,<FAR,PUBLIC>    ;<D33< save of SI,DI by macro

        parmD   lpDstDev
        parmW   Style
        parmD   lpCallbackFunc
        parmD   lpClientData

        localD  lpLogObj
        localV  LogicalObject,12

cBegin
        winentry                        ;<D33< save 32-bit regs
        lea     cx,ss:LogicalObject     ; set up pointer to LogObj we return
        mov     off_lpLogObj,cx         ; common to pen and brush enumeration
        mov     seg_lpLogObj,ss
        xor     cx,cx
        mov     ax,1                    ; assume it's a bad function
        mov     bx,Style                ; get the enumeration type
        dec     bx                      ; is Style=1=Pen?
        jz      EnumeratePen            ; yes, go enumerate the pen
        dec     bx                      ; is Style=2=Brush?
        jz      EnumerateBrush          ; yes, go enumerate the brush
        jmp     short EOExit            ; if not, it's a bad Style

;----------------------------------------------------------------------------
EnumeratePen:

; We need to enumerate all of our solid pens.  Programs such as EXCEL assume
; that the first 8 pens returned are the EGA colours.  Thus, we return the
; RGBs of the 8 default EGA colours first.  (assuming the old 3 plane driver)
;----------------------------------------------------------------------------

        mov     LogicalObject.lopnStyle, 0      ; style = solid
        mov     LogicalObject.lopnWidth.lo, 1   ; return pen width=1
        mov     LogicalObject.lopnWidth.hi, 1   ; pen height = 1
        mov     LogicalObject.lopnColor.lcSpare, 0

        cCall   GetSystemColors         ; CX=number of system colors
                                        ; DS:SI-->last palette entry (white)


EnumeratePensLoop:
        lodsw                                       ; get the RED + GREEN in AX
        mov     LogicalObject.lopnColor.lo, ax      ; store the RED+GREEN
        lodsb                                       ; get the BLUE in AL
        sub     si, 6                               ; DS:SI-->next lower color
        mov     LogicalObject.lopnColor.lcBlue,al   ; store the BLUE

; Now, our LOGPEN is ready to be sent back to the caller:

        push    cx                                      ; <P110< SAVE cx!!
        push    si
        push    ds
        arg     lpLogObj
        arg     lpClientData
        cCall   lpCallbackFunc          ; go call the "caller"
        pop     ds
        pop     si
        pop     cx                                      ; <P110< RESTORE cx!!
        or      ax,ax                   ; has caller ordered us to stop
                                        ; enumerating?
        jz      EOExit                  ; yes, we're done enumerating
        loop    EnumeratePensLoop
        jmp     short EOExit            ; get out of here!

;----------------------------------------------------------------------------
EnumerateBrush:

; We need to enumerate all of our solid brushes.  Programs such as EXCEL assume
; that the first 8 brushes returned are the EGA colours.  Thus, we return the
; RGBs of the 8 default EGA colours first.  (assuming the old 3 plane driver)

                                                        ; zero the structure
        mov     LogicalObject.lbStyle, cx               ; style = solid
        mov     LogicalObject.lbColor.lcSpare, cl
        mov     LogicalObject.lbHatch, cx
        mov     LogicalObject.lbBkColor.lo, cx
        mov     LogicalObject.lbBkColor.hi, cx

        cCall   GetSystemColors

EnumerateBrushesLoop:
        lodsw                                   ; get the RED + GREEN in AX
        mov     LogicalObject.lbColor.lo, ax    ; store the RED+GREEN
        lodsb                                   ; get the BLUE in AL
        sub     si, 6
        mov     LogicalObject.lbColor.lcBlue,al ; store the BLUE

; Now, our LOGBRUSH is ready to be sent back to the caller:

        push    cx                                      ; <P110< SAVE cx!!
        push    si
        push    ds
        arg     lpLogObj
        arg     lpClientData
        cCall   lpCallbackFunc                  ; go call the "caller"
        pop     ds
        pop     si                              ; (restore saved registers)
        pop     cx                                      ; <P110< RESTORE cx!!
        or      ax,ax                           ; has caller ordered us to stop
                                                ; enumerating?
        jz      EOExit                          ; yes, we're done enumerating
        loop    EnumerateBrushesLoop

EOExit:
        winexit                         ;<D33< restore 32-bit regs
cEnd
page +
subttl          Enumerate Device Fonts Function
;/*----------------------------------------------------------------------------
;/* Routine Name:       EnumDFonts
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:
;/*
;/* Variables:
;/*
;/*
;/*
;/* Stack Variables:    lpDstDev        dword ptr       struc of type PDEVICE
;/*                     lpFaceName      dword ptr       name of font face
;/*                     lpCallbackFunc  dword ptr       user supplied callback
;/*                     lpClientData    dword ptr       user supplied data
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*
;/* Exit:
;/*      <register>     <description>
;/*         AX          = 1 none supported
;/*
;/*----------------------------------------------------------------------------
cProc           EnumDFonts,<FAR,PUBLIC>

        parmD   lpDstDev
        parmD   lpFaceName
        parmD   lpCallbackFunc
        parmD   lpClientData

cBegin
;       winentry                        ;<D33< save 32-bit regs (but not now)

; This device has no hardware fonts.  We therefore return a code of AX = 1:

        mov     ax,1
;       winexit                         ;<D33< restore 32-bit regs (but not now)
cEnd

sEnd            EnumSeg
end

