page            ,132
title           OUTPUT routines for Expressway

;/***************************************************************************
;/* Module Name:
;/*     Output.Asm
;/* Description:
;/*     This file is the entry point for all of Windows output functions.
;/*     It will decide which function needs to be called and whether or not
;/*     it is to the card or into memory.  In the latter case care is taken to
;/*     ensure that the correct routine is called based on the current bits
;/*     per pixel
;/* Entry Points:
;/*     Output
;/* Publics:
;/*  ?
;/* Externals:
;/*  ?
;/* Local Routines:
;/*     None
;/* Programmer:
;/*     Michael Coleman  PP Display Adapter Programming ( MCOLEMAN @ WINVMD )
;/* Date:
;/*     Jan 1990
;/* Change Activity:
;/*
;/*  <01>  06/03/90 - Use of kernel calls to decide which routine to call (4/8)
;/*                   when drawing into memory were causing 286 protect mode to
;/*                   hang.  Now make decision in output itself.
;/*  <02>  22/03/90 - Rewrite of memory scanline code to use hardware means
;/*                   special routines for 4 and 8 bpp no longer necessary.
;/*  <03>  09/04/90 - Added polygon support for windows 2
;/*  <04>  25/04/90 - Under windows 3 code was dropping through to a good
;/*                   exit if didn't support requested style - now fixed.
;/* <P034> 27/04/90 - Performance of huge polygons which are largely off the
;/*                   visible screen is too slow.  Solution is to fail on the
;/*                   polygon call if polygon's bounding rectangle is outside
;/*                   the screen and let windows break the call down
;/*                   into scanlines.
;/* <P044> 16/05/90 - Removed polygon support for Windows2
;/* <D33<  01/06/90 - Save/restore 32-bit regs at entry and exit
;/* <MWC<  18/06/90 - Critical Section Stuff
;/* <P154> 20/07/90 - Fix for Pagemaker hang found in Windows2 System test
;/* <wet01>06/06/90 - Change to force all mono->mono (with mono pen or brush)
;/*                   to execute irregardless of driver focus state.  Added
;/*                   a check for a null drawmode table.
;/***************************************************************************
.286


.xlist
incOutput       equ     0ffh            ;for GDIDEFS inclusion
include         CMACROS.INC
include         XGDIDEFS.INC
include         XEQU.INC
include         XDATA.INC
include         XMAC.INC                ;<D33< for regs save/restore
.list

subttl          Data Area
page +
sBegin  Data

sEnd    Data

externFP        TranslateDrawMode
externFP        TranslatePen
externFP        TranslateBrush
externFP        MemoryPolyline4            ;in OUTPUT4.ASM
externFP        MemoryPolyline8            ;in OUTPUT8.ASM
externFP        MemoryScanlines            ;in OUTPUT8.ASM

subttl          Code Segment Definitions
page +
sBegin          Code
assumes cs,Code
sEnd            Code

externFP        ChkAllMono              ; <wet01> in XBITBLT.ASM

subttl          Definitions -- Output Segment
page +
createSeg       _OUTPUT,OutputSeg,word,public,CODE
sBegin          OutputSeg
assumes         cs,OutputSeg
assumes         ds,Data


.386

subttl          External Definitions

externNP        Scanlines                  ;in SCANLINE.ASM uses lpPBrush
externNP        Polylines                  ;in POLYLINE.ASM
externNP        Rectangle                  ;in RECTNGLE.ASM

subttl          Output Entry

cProc         Output,<FAR,PUBLIC>       ;<D33< save of SI,DI by macro

include         OUTPUT.INC                 ;contains stack definitions

cBegin
        winentry                        ;<D33< save 32-bit regs

subttl          Determine Destination Device Type

;First get the device type (board or main memory).

        mov     ax, 1                   ; <wet01> Set up to void operation
        mov     bx, seg_lpDrawMode      ; <wet01> Check for null drawmode
        cmp     bx, 0                   ; <wet01> Null ?
        je      SectionExit             ; <wet01> Yes, so void it.

        ; <wet01> Original location of Start_Critical macro

        arg     <0h, 0h>                ; <wet01> set up call, no source
        arg     lpDstDev                ; <wet01> set up call
        arg     lpPPen                  ; <wet01> set up call
        arg     lpPBrush                ; <wet01> set up call
        cCall   <FAR PTR ChkAllMono>    ; <wet01> Call checking function
        cmp     ax, OUTALLMONO          ; <wet01>
        jz      GoAhead                 ; <wet01> All mono, so do it

        ; <wet01> Moved macro to here.  Only use it if the dest is NOT a
        ;         "wholly" monochrome operation (see ChkAllMono()).

        mov      ax,1                   ; <MWC< Set Critical Failure Results
        Start_Critical SectionExit      ; <MWC< Get Section

GoAhead:                                ; <wet01> Added label

        cld                                ;Set the direction flag to forward
        push    ds                         ;
        pop     fs                         ;Set FS = DS
        les     di, lpDstDev               ;Get destination PDEVICE struct.
        mov     dx, es:[di].bmType         ;Get device type into DX
        mov     bl, es:[di].bmBitsPixel    ;Get colour format into BL
        mov     ax, MINUS_ONE              ;Initially assume style not supported
        mov     di, Style                  ;Get type of figure to draw
        or      dx, dx                     ;Are we drawing to main memory?
        jnz     short OutputToBoard        ;no, so do it to the board


subttl          Memory Output Routines

MemoryOutput:

;<P154>
;The following two lines of code have been added to cover up an obscure
;Windows bug. When a DISCARDABLE code segment is called from another
;DISCARDABLE code segment and DS points to a FIXED data segment, Windows
;will occasionally be unable to discard the calling segment.
;This only occurs in real mode, and more frequently in low memory cases.
;For this reason DS must be pointing to a discardable segment when the call
;is made.
;I have used the Output segment as we know this is guaranteed discardable.
;DS must NOT be used in the called routines until it has been re-loaded.

        push    es                         ;<P154> See above comment
        pop     ds                         ;<P154>
                                           ;
        cmp     di, OS_SCANLINES           ;Do we want scanlines?
        jne     short MemOutPolyline       ;no, so let's try for polylines
        cCall   MemoryScanlines            ;<02> - yes, so call routine
        jmp     short MemOutGoodExit       ;<02>   and exit registering success
                                           ;
MemOutPolyline:
                                           ;
        cmp     di, OS_POLYLINE            ;Do we want polylines?
        jne     short OutputQuickExit      ;no, so get out as don't support
                                           ;anything else.

        cmp     fs:[BitsPixel], 4          ;<01> <P154> used fs to acess data
        jne     short MemOutPolyAt8Bpp     ;<01>
        cCall   MemoryPolyline4            ;<01>  - yes, so call 4bpp routine
        jmp     short MemOutGoodExit       ;<01>    and exit registering success
                                           ;
MemOutPolyAt8Bpp:
                                           ;<01>
        cCall   MemoryPolyline8            ;<01>  - no, so call 8bpp routine
                                           ;<01>    and exit registering success
MemOutGoodExit:
        mov     ax,1                       ;Return success code AX = 1

OutputQuickExit:
        jmp     OutputEnd                  ;All done so get out


subttl  Output to Expressway

OutputToBoard:

        mov     ScissorEnable, 0           ;Set scissoring off initially
        test    [PaletteFlags], BITBLTACCELERATE ;
        jz      short OTBBypassXlate       ;If no need to trans. then bypass
        push    bx                         ;All the colors involved are
        push    dx                         ;translated only before drawing
        push    ds                         ;to the board
        cCall   TranslatePen, <lpPPen>     ;Translate the pen
        mov     seg_lpPPen, dx             ;
        mov     off_lpPPen, ax             ;
        cCall   TranslateDrawMode, <lpDrawMode> ;Translate the drawmode
        mov     seg_lpDrawMode, dx         ;
        mov     off_lpDrawMode, ax         ;
        cCall   TranslateBrush, <lpPBrush> ;Translate the brush
        mov     seg_lpPBrush, dx           ;
        mov     off_lpPBrush, ax           ;
        pop     ds                         ;
        pop     dx                         ;
        pop     bx                         ;

OTBBypassXlate:
        mov     BandFlags, 0               ;Initialise polyline flag

OTBScanlines:
        cmp     di, OS_SCANLINES           ;Do we want scanlines?
        jne     short OTBRectangles        ;no - go check for rectangles,
                                           ;polylines and polygons
        cCall   Scanlines                  ;yes - go do Scanlines
        jmp     short OTBGoodExit          ;and get out registering success

OTBRectangles:
        cmp     di, OS_RECTANGLE           ;Do we want a rectangle?
        jne     short OTBPolyline          ;no - go check for polylines
                                           ;and polygons
        cCall   Rectangle                  ;yes - go do Rectangle
        jmp     short OTBGoodExit          ;and get out registering success

OTBPolyline:
        cmp     di, OS_POLYLINE            ;Do we want a polyline?
        jne     short OTBExit              ;<P044>
        cCall   Polylines                  ;yes - go do Polyline
                                           ;and get out registering success

OTBGoodExit:
                                           ;
        mov     ax,1                       ;return success code
                                           ;
OTBExit:
                                           ;
        mov     fs:[ScissorEnable], 0      ;Reset Scissor flag
                                           ;
;At this point, AX has either 1 (success code) or FFFFH if style was not
;supported.

OutputEnd:

SectionExit:                            ;<MWC< Critical Section End
        End_Critical                    ;<MWC<

        winexit                         ;<D33< restore 32-bit regs
cEnd


sEnd    OutputSeg
end
