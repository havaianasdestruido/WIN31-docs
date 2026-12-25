page           60,132
title           Translate Passed Logical Pens & Brushes into Physical Objects
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:        Robject.asm
;/*
;/* Description:
;/*     Windows entry point called up to realise an object. ie. a brush
;/*     or a pen.
;/* Entry Points:       RealizeObject
;/* Publics:            RealizeObject
;/*
;/* Externals:          ColourTranslate
;/*                     ColorDither
;/*
;/* Local Routines:     None
;/* Programmer:         Roger Campbell
;/* Date:               Dec 1989
;/*
;/* Change Activity:
;/*                     Original Microsoft code taken November 1989.
;/*                     RealizePen remains unmodified,
;/*                     RealizeBrush has major changes
;/*                     ColourDither & associated routines mostly unmodified &
;/*                     not deciphered, except for the rotation.
;/*
;/*    <01<  05-2-90  Roger   New dither stuff added.
;/*    <02<  08-2-90  Roger   Fixed Patterned brushes.
;/*    <03<  19-2-90  Roger   Fix fore & background colour in brush STRUC.
;/*    <04<  05-3-90  GT      Fix colour brushes at 4bpp
;/*    <05<  08-3-90  GT      Pack dithered 4bpp brushes
;/*    <06<  15-3-90  GT      Dithered brush problem fixed
;/*    <08<  19-3-90  RJN     Mono brush change
;/*    <20<  26-3-90  RJN     Fixed Palette
;/*    <D33< 1/6/90   PRH     Save/restore 32-bit regs at entry and exit
;/*  <wet01> 06-06-91 WET     Added calls to private pen/brush realization
;/*                           functions (in XROBJECT.ASM) for "wholly"
;/*                           monochrome manipulations.  Basically, an
;/*                           additional pen/brush structure is kept
;/*                           immediately after the XGAs.
;/*
;/***************************************************************************
.286

.xlist
        include cmacros.inc
        include xdata.inc
        include xequ.inc
        include xgdidefs.inc
        include xmac.inc                ;<D33< for regs save/restore
.list

;               *** Equates specific to realizeobject ***

FILTERSIZE          equ     3   ;we use a 3 by 3 convolution kernel
PLANESIZE           equ     (PDIMENSION+FILTERSIZE)*(PDIMENSION+FILTERSIZE)
THRESHOLD           equ     3

externNP        ColourTranslate         ; in COLOUR.ASM
externNP        ColorDither             ; in dithers.asm
externFP        dmRealizeObject         ; <wet01> in XROBJECT.ASM

sBegin  Code
.386
assumes cs,Code
assumes ds,Data

;               *** Dispatch tables ***

RealizeObjectDispatchTable      label   word
        dw      RORealizePen
        dw      RORealizeBrush
        dw      ROError                 ; <01< since fonts are allowed thro'

BrushStyleTable label   word
        dw      ROSolidBrush            ;solid brush
        dw      ROHollowBrush           ;hollow brush
        dw      ROHatchedBrush          ;hatched brush
        dw      ROPatternedBrush        ;patterned brush

ObjectSizeTable         label   word
        ; <wet01> Both the pen and the brush have a 2nd "private" pen/brush
        ;         directly after the XGA one, its OEMxxx (see GDIDEFS.INC)
        ;         The sizes for that are NOT kept here, rather they are
        ;         in the dmRealizeObject() and are added to these values
        ;         after the call to that function.

        dw      2               ; size required for a pen
        dw      size NewBrush   ; size required for a brush BITMAP structure
                                ;       1 byte for brush type
                                ;       2 bytes for brush colours
                                ;       2 words for PatX and PatY origin
                                ;       64 bytes for brush pattern
        dw      0               ; no size required for fonts

;               *** Patterns for hatched brushes ***

HatchPatterns           label   byte
        db      0h, 7 dup(0ffh)                                 ;horz hatch ==
        db      8 dup(7fh)                                      ;vert hatch ||
        db      07fh, 0bfh, 0dfh, 0efh, 0f7h, 0fbh, 0fdh, 0feh  ;diag hatch \\
        db      0feh, 0fdh, 0fbh, 0f7h, 0efh, 0dfh, 0bfh, 07fh  ;diag hatch //
        db      0h, 7 dup(07fh)                                 ;cros hatch ++
        db      07eh, 0bdh, 0dbh, 0e7h, 0e7h, 0dbh, 0bdh, 07eh  ;diag X-hatch


;/*----------------------------------------------------------------------------
;/* Routine Name:       RealizeObject
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            The RealizeObject routine converts a pen, brush or font
;/*                     which is in device independent format pointed to by
;/*                     lpInObj into a device dependent format pointed to by
;/*                     lpOutObj.
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:    lpDevice        dword  ptr      Pdevice structure
;/*                     Style           word            1-pen/2-brush/3-font
;/*                     lpInObj         dword  ptr      LogBrush structure
;/*                     lpOutObj        dword  ptr      lpPBrush structure
;/*                     PatternOrigin   dword           window origin for brush
;/*                                                     OR ptr to Textform struc
;/*                                                     for a font
;/*
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------
cProc   RealizeObject, <FAR, PUBLIC, PASCAL, WIN> ;<D33< save of SI,DI by macro

        parmD   lpDevice
        parmW   Style
        parmD   lpInObj
        parmD   lpOutObj
        parmD   PatternOrigin

        localB  <bTrueRed, bTrueGreen, bTrueBlue, bIntensity>
        localB  <IntensityIncr, bBitsPixel>

;----------------------------------------------------------------------------
cBegin
        winentry                        ;<D33< save 32-bit regs
        cld
        mov     bx,Style
        or      bx,bx                   ; if sign flag set, this is a request
                                        ; for a "delete physical object"
        js      ROGoodExit              ; <05< no sign, flag, continue

RODispatch:
        push    ds                      ; <04< Get access to data segment
        pop     fs                      ; <04<
        lds     si,lpInObj              ; => input logical object
        les     di,lpOutObj             ; point ES:DI at our physical structure
        dec     bx                      ; make it offset from 0
        cmp     bx,2                    ; Is it a pen or a brush?
        ja      ROError                 ; no so return an error
        shl     bx,1                    ; make it a word offset into tables
        cmp     seg_lpOutObj,0          ; If the pointer to the output info is 0,
                                        ; they want us to return the size needed
                                        ; for physical objects

        je      ROReturnObjectSizes     ; return the sizes
        jmp     cs:[RealizeObjectDispatchTable+bx]
                                        ; go realize the object

ROReturnObjectSizes:
                                        ; Get size for the object from the table
        mov     ax,cs:ObjectSizeTable[bx]

        ; <wet01> Now set up the call to dmRealizeObject().

        push    ax                      ; <wet01> Preserve size

        arg     <lpDevice, Style>       ; <wet01> Push arguments
        arg     <lpInObj,  lpOutObj>
        arg     <PatternOrigin>
        cCall   <FAR PTR dmRealizeObject>   ; <wet01> do the call

        pop     bx                      ; <wet01> get old size
        add     ax, bx                  ; <wet01> add in "private" size

        jmp     ROExit                  ; and we're done!

ROError:
        xor     ax,ax                   ; return an error
        jmp     ROExit


subttl          Realize Pen Routines
page +
;/*----------------------------------------------------------------------------
;/* Routine Name:       RealizePen
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            Forms a physical pen structure from the passed
;/*                     logical pen.
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/* Entry:
;/*      <register>     <description>
;/*        DS:SI        points to the passed logical pen (lpInObj).
;/*        ES:DI        points to the physical pen (lpOutObj).
;/*
;/*                     This routine remains mostly unmodified for expressway.
;/* Revisions
;/*   <wet01>  91-6-13  If the physical pen size changes the SIZEXPEN equate
;/*                     in COLOR.INC must be altered.
;/*----------------------------------------------------------------------------
;       The structures are as follows :-
;
;       InObj           =       LogPen structure
;       {
;       word    lopnStyle       solid/dashed/dotted/dash-dotted/dash-dot-dotted/
;                               null
;       word    lopnWidth        structure type POINT, width & height of pen dots.
;       word    lreserved
;       dword   lopnColor       RGB colour of pen
;       }
;
;       OutObj          =       lpPen structure
;       {
;       Byte    lpStyle  (same as in the device independent format)
;       Byte    lpColour (a one byte colour index)
;       }
;----------------------------------------------------------------------------

RORealizePen:

        lodsw                           ; get the pen style into AX
        cmp     al,5                    ; is it a null pen?
        je      RORPStorePenStyle       ; yes, continue
        xor     ax,ax                   ; otherwise, make it a solid pen

RORPStorePenStyle:
        stosb                           ; get the style into OutObj
        mov     ax, [si+4]              ; get RGB colour into DL:AX
        mov     dx, [si+6]
        cmp     fs:[AssumeIndex],true   ; <20< If user wants to use indexes
        je      ROPenIndexOkay          ; <20< we will
        cmp     fs:[FixedPalette],true  ; <20< otherwise, if fixed palette load
        je      ROPNotIndex             ; <20< we can't have an index
        or      dh, dh                  ; do we already have an index (dh=0ffh)
        js      ROPenIndexOkay          ; yes, index is in al
ROPNotIndex:                            ; <20<
        cCall   ColourTranslate         ; no, go translate the Colour into index
        mov     al,dh                   ; get the physical pen colour into AL
ROPenIndexOkay:
        stosb                           ; and save it in OutObj

        jmp     ROGoodExit              ; we're done, get out


subttl          Realize Brush Routines
page +
;/*----------------------------------------------------------------------------
;/* Routine Name:       RealizeBrush
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            Using the appropriate parameters from the lpInObj,
;/*                     fills in the lpPBrush structure for use by HandleBrush.
;/*
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*                     lpInObj         dword  ptr      LogBrush structure
;/*                     lpOutObj        dword  ptr      lpPBrush structure
;/*
;/* Assumptions:
;/* Entry:
;/*     <register>      <description>
;/*        DS:SI        points to the passed logical brush (lpInObj).
;/*        ES:DI        points to the physical brush (lpOutObj).
;/*
;/*----------------------------------------------------------------------------
;       The structures are as follows :-
;
;       InObj           =       LogBrush structure
;       {
;       word    lbStyle         0 = solid, 1 = hollow, 2 = hatched, 3 = patterned
;       dword   lbColor         For solid or hatched = brush colour
;                               For pattern = pointer to BITMAP defining pattern
;       word    lbHatch         Hatch style , 0 = horizontal, 1 = vertical
;                               2 = forward diagonal, 3 = back diagonal
;                               4 = horizontal & vertical cross hatch
;                               5 = 45 degree cross-hatch
;       dword   lbBkColor       If hatched specifies the background colour
;       }
;
;       OutObj  =       lpPBrush (physical brush) structure
;       {
;       Byte    bnStyle         0=solid, 1=hollow, 2=monochrome patterned,
;                               3=hatched, 4=colour patterned or dithered.
;       Byte    bnFgColour      Foreground colour
;       Byte    bnBgColour      Background colour
;       Word    bnPatX          Pattern origin X coord
;       Word    bnPatY          Pattern origin Y coord
;       Byte 7  bnBrushdata     Data for brush pattern
;            :
;            70                 For mono patterned or hatched brushes:
;                               -- Bytes 7,8,9,10,11,12,13,14 are the bitmap
;                                  pattern for the brush.
;                               For coloured patterned & dithered brushes:
;                               -- Bytes 7 - 70 = pattern
;       }
;
;       Bitmap          =       structure type Bitmap pointes to by lbColour
;                               for pattern
;       {
;       word    bmType                  ; if 0 bitmap in main memory
;       word    bmWidth                 ; Bitmap width
;       word    bmHeight                ; Bitmap height
;       word    bmWidthBytes            ; No. of bytes / raster line
;       byte    bmPlanes                ; No. of planes in frame buffer
;       byte    bmBitsPixel             ; No. of bits to make one pixel
;       dword   bmBits                  ; ptr to bitmap
;       dword   bmWidthPlanes           ; width of each plane of bitmap
;       dword   bmlpPDevice             ; ptr to PDEVICE structure
;       word    bmSegmentIndex          ; if non zero have "huge" bitmap
;       word    bmScanSegment           ; No. of scan lines / 64K of huge map
;       word    bmFillBytes             ; No. of extra bytes / segment
;       word    reserved
;       word    reserved
;       }
;----------------------------------------------------------------------------

RORealizeBrush:
        mov     ax, [si].lbStyle        ; now AL has the passed brush style
        cmp     al, 3                   ; have we a patterned brush?
        ja      ROError                 ; anything above patterned is an error
        mov     bx, ax                  ;
        shl     bx, 1                   ; make it a word
        jmp     cs:[bx].BrushStyleTable ; jump to handle correct style

;----------------------------------------------------------------------------
ROSolidBrush:                   ; Style = 0
;----------------------------------------------------------------------------
        mov     es:[di].bnStyle,al      ; get the style into OutObj

        mov     ax, PatternOrigin.xcoord
        mov     es:[di].bnPatX, ax      ; <08< save the pattern X origin
        mov     ax, PatternOrigin.ycoord
        mov     es:[di].bnPatY, ax      ; <08< save the pattern Y origin

        mov     ax, word ptr [si].lbColor   ; now AX has the RED+GREEN component
        mov     dx, word ptr [si].lbColor+2 ; and DX has the BLUE and INDEX

        push    ax                      ; <08< Save Colour components
        push    dx                      ; <08<
        sub     dh, dh                  ; <08< Calculate an average of RGB
        add     dl, al                  ; <08< to use for mono dither
        adc     dh, dh                  ; <08<
        add     dl, ah                  ; <08<
        adc     dh, 0                   ; <08<
        mov     ax, dx                  ; <08<
        sub     dx, dx                  ; <08<
        mov     bx, 3                   ; <08<
        div     bx                      ; <08<
        mov     es:[di].bnBgColour,al   ; <08< Save average in OutObj
        pop     dx                      ; <08<
        pop     ax                      ; <08<

        cmp     fs:[AssumeIndex],true   ; <20< if user wants to use indexes
        je      ROIndexSolidBrush       ; <20< we will
        cmp     fs:[FixedPalette],true  ; <20< otherwise, if fixed palette load
        je      ROTrueSolidBrush        ; <20< we can't have an index

        or      dh, dh                  ; if dh=ffh, al=index into user palette
        js      ROIndexSolidBrush       ; so skip translation
        jmp     ROSolidDither           ; else use dither if needed

ROTrueSolidBrush:
        cmp     fs:[BitsPixel],8
        je      ROSolidNoDither

ROSolidDither:
        mov     bTrueRed, al            ; save RGB for Dither routine
        mov     bTrueGreen, ah          ;
        mov     bTrueBlue, dl           ;
        cCall   ColourTranslate         ; get physical colour
        cmp     ax, word ptr [si].lbColor    ; was it an exact match on R & G?
        jne     RODitherBrush                ; no, so do dither
        cmp     dl, byte ptr [si].lbColor+2  ; was it an exact match on B?
        jne     RODitherBrush           ; no, so do dither
        mov     al,dh                   ; <20< else, matched, so save it
        jmp     ROIndexSolidBrush       ; <20<

ROSolidNoDither:                        ; <20<
        cCall   ColourTranslate         ; <20< get physical colour
        mov     al,dh                   ; <20<
ROIndexSolidBrush:
        mov     es:[di].bnFgColour,al   ; store the physical colour in OutObj
        jmp     ROGoodExit              ; and exit

;-----------------------------------------------------------------------------

RODitherBrush:
        mov     es:[di].bnStyle, 04h    ; save dither style

        push    fs                      ; set ds to data segment
        pop     ds                      ; for ColorDither code
        assumes ds,Data                 ;

        mov     al,[BitsPixel]          ; get local copy of bits per pixel
        mov     bBitsPixel, al

        xor     ax, ax                  ; <06< ColorDither wants word values
        mov     al,bTrueRed
        push    ax
        mov     al,bTrueGreen
        push    ax
        mov     al,bTrueBlue
        push    ax
        add     di, bnBrushData         ; point to brush data area
        cCall   ColorDither             ; go dither the brush

        cmp     bBitsPixel, 4           ; <05< IF the brush is at 4bpp
        jne     ROGoodExit              ; <05< THEN
        les     di, lpOutObj            ; <05< Get es to point to brush
        add     di, bnBrushData         ; <05< And di to point to brush data

        push    es                      ; <05< Get ds to point to brush too
        pop     ds                      ; <05<
        mov     si, di                  ; <05< And si to point to brush data

        mov     cx, 32                  ; <05< 32 WORDs of data to examine

ROPackDithered:
        lodsw                           ; <05< Get two pels of data
        shl     al, 4                   ; <05< Push first pel to top of byte
        and     ah, 0fh                 ; <05< Get second pel data
        or      al, ah                  ; <05< Pack into one byte
        stosb                           ; <05< Store back into the brush

        dec     cx                      ; <05< Loop
        jne     ROPackDithered          ; <05<

        jmp     ROGoodExit

;----------------------------------------------------------------------------
ROHollowBrush:                  ; Style = 1
;----------------------------------------------------------------------------
        mov     es:[di].bnStyle, al     ; save style into OutObj
        jmp     ROGoodExit

page
;----------------------------------------------------------------------------
ROHatchedBrush:                 ; Style = 2
;----------------------------------------------------------------------------

        mov     es:[di].bnStyle, 03h    ; save hatched style into OutObj
        mov     ax, word ptr [si].lbColor   ; now AX has the RED+GREEN component
        mov     dx, word ptr [si].lbColor+2 ; and DX has the BLUE and INDEX

        cmp     fs:[AssumeIndex],true   ; <20< if Control requested assume index
        je      ROSaveColourHatched     ; <20< we will
        cmp     fs:[FixedPalette],true  ; <20< otherwise, if fixed palette load
        je      ROTrueColourHatched     ; <20< we can't have an index

        or      dh, dh                  ; if dh=ffh, al=index into user palette
        js      ROSaveColourHatched     ; so skip translation
ROTrueColourHatched:                    ; <20<
        cCall   ColourTranslate         ; <20< translate RGB into phys index
        mov     al, dh                  ; <20<
ROSaveColourHatched:
        mov     es:[di].bnFgColour,al   ; save the hatch (text) colour from dh

        mov     ax, [si].lbHatch        ; get the hatch style into AX
        shl     ax, 3                   ; multiply by 8 bytes per hatch pattern
        mov     bx, ax                  ; save it in BX
        mov     al, byte ptr [si].lbBkColor   ; get the bg colour into AL
        mov     es:[di].bnBgColour,al   ; and save in OutObj
        mov     ax,PatternOrigin.xcoord
        mov     es:[di].bnPatX,ax       ; save the pattern X origin
        mov     ax,PatternOrigin.ycoord
        mov     es:[di].bnPatY,ax       ; save the pattern Y origin

        add     di,bnBrushData          ; ES:DI -->brush data area in OutObj
        lea     si,cs:[bx].HatchPatterns ; DS:SI-->hatched pattern
        lods    dword ptr cs:[si]       ; get two bytes of hatch pattern
        stosd                           ; store in brush structure

        lods    dword ptr cs:[si]       ; get two bytes of hatch pattern
        stosd                           ; store in brush structure
        jmp     ROGoodExit

page
;----------------------------------------------------------------------------
ROPatternedBrush:                       ; Style = 3
;----------------------------------------------------------------------------
        lds     si, [si].lbPattern      ; get the pointer to the brush BITMAP
                                        ; data structure into DS:SI
        mov     dx, [si].bmWidthBytes
        cmp     byte ptr [si].bmBitsPixel,1
                                        ; is the brush in a monochrome format?
        lds     si, [si].bmBits         ; (make DS:SI point at the bitmap bits
                                        ; for this brush)
        jne     ROPBColour              ; nope, go do a colour brush
public ROPBMonochrome
;----------------------------------------------------------------------------
ROPBMonochrome:                         ; Style = 3, bits/pixel = 1
;----------------------------------------------------------------------------
        dec     dx                      ; only first byte valid in input map
        mov     es:[di].bnStyle, 02h    ; save mono patt style into OutObj
        mov     ax,PatternOrigin.xcoord
        mov     es:[di].bnPatX, ax      ; save the pattern X origin
        mov     ax,PatternOrigin.ycoord
        mov     es:[di].bnPatY, ax      ; save the pattern Y origin
        mov     cx,8                    ;
        add     di,bnBrushData          ;
Unpad:
        movsb                           ; copy pattern to Pbrush structure
        add     si,dx
        loop    Unpad
        jmp     ROGoodExit
;----------------------------------------------------------------------------
ROPBColour:                             ; Style = 3, bits/pixel != 1
;----------------------------------------------------------------------------
        movzx   bx, fs:[BitsPixel]      ; <04< Get bits per pixel
        shr     bx, 1                   ; <04<
        mov     cx, fs:ShiftMaskTable[bx]  ; <04< Get shift constant
        mov     bx, PDIMENSION          ; <04< Get brush byte size at 8bpp
        shr     bx, cl                  ; <04< Convert to current bpp
        sub     dx, bx                  ; <04< Offset to next row of data
        shr     bx, 2                   ; <04< Convert to no DWORDS in brush
        mov     es:[di].bnStyle, 04h    ; save color patt style into OutObj
        mov     ax,PatternOrigin.xcoord
        mov     es:[di].bnPatX,ax       ; save the pattern X origin
        mov     ax,PatternOrigin.ycoord
        mov     es:[di].bnPatY,ax       ; save the pattern Y origin
        mov     es:[di].bnBgColour,0ffh ; <08< flag used in handle brush
        mov     cx, PDIMENSION          ; <04< Number of lines to transfer
        add     di,bnBrushData
RemovePadding:                          ; input data is 128 bytes, only first
        push    cx                      ; 8 bytes of each line required.
        mov     cx, bx                  ; <04< Get number of bytes to transfr
rep     movsd                           ; into lpPBrush
        add     si,dx
        pop     cx
        loop    RemovePadding
ROGoodExit:

        ; <wet01> Now set up the call to dmRealizeObject().

        arg     <lpDevice, Style>       ; <wet01> Push arguments
        arg     <lpInObj,  lpOutObj>
        arg     <PatternOrigin>

        cCall   <FAR PTR dmRealizeObject>   ; <wet01> do the call

        mov     ax,1                   ; <wet01> dmReal... sets ax

ROExit:
        winexit                         ;<D33< restore 32-bit regs
cEnd

sEnd    Code
end
