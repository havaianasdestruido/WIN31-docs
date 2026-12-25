page            ,132
TITLE  Rectangle Support for the Expressway WIndows3.0 driver
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*     Rectngle.Asm
;/* Description:
;/*     This file contains the code to handle rectangles which are drawn onto
;/*     the card.
;/* Entry Points:
;/*     Rectangle
;/* Publics:
;/*  ?
;/* Externals:
;/*  ?
;/* Local Routines:
;/*
;/* Programmer:
;/*     Michael Coleman
;/* Date:
;/*     05th Dec 1989
;/* Change Activity:
;/*      01      10-Mar-90     MJC      ScissorEnable is now a DWORD
;/*      02      29-Mar-90     MJC      Swap fg/bg mixes if transparent and
;/*                                     have mono or hatched brush.  Also change
;/*                                     from 'rcr' to 'test' to check flag.
;/*     <03<     6/6/90         GT      Change nature of 'null pen' rectangles
;/*
;/***************************************************************************

.286

.xlist
include         CMACROS.INC
include         XGDIDEFS.INC
include         XEQU.INC
include         XDATA.INC
.list

;sBegin          Code
;assumes cs,Code
externFP        HandleBrushFar          ;in BRUSH.ASM

;sEnd            Code

externNP        Polylines               ;in POLYLINE.ASM

subttl          Code Area
page +
createSeg       _OUTPUT,OutputSeg,word,public,CODE
sBegin          OutputSeg
assumes         cs,OutputSeg
assumes         ds,Data

.386

subttl          Code for Rectangle Support
page +
cProc           OutputDummy,<FAR>

include         OUTPUT.INC              ;contains stack definitions
include         XMAC.INC

cBegin          <nogen>

;This routine exists so that we set up a stack frame which is correct for
;our common Output stack frame.  It's never called but allows us to make
;near calls to Output routines.

cEnd            <nogen>


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*     Rectangle
;/* Routine Type:
;/*     Public
;/* Purpose:
;/*     To draw rectangles onto the card
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*     I have assumed that the brush structure will ALWAYS contain a valid
;/*     style.
;/*
;/*----------------------------------------------------------------------
page +
cProc           Rectangle,<NEAR,PUBLIC>


cBegin

        cmp     seg_lpClipRect, 0          ;Have we been passed a clip rect. ?
        je      short NoClipRect           ;If not don't use it !
        les     di, lpClipRect             ;Load clip rect into ES:DI
        cCall   SetClip                    ;Intersect with screen and set up
                                           ;h/w scissor if required
        jc      RTExit                     ;If no intersect then exit now.
                                           ;
NoClipRect:
        les     di, lpPoints               ;Load points array into ES:DI
                                           ;
        mov     ax, es:[di].left           ;Top left X coord
        mov     cx, es:[di].right          ;Bottom right X coord
        mov     bx, es:[di].top            ;Top left Y coord
        mov     dx, es:[di].bottom         ;Bottom right Y coord

;At this stage the coordinates I have been passed may be erronious.
;In order to prevent the hardware being asked to do anything it can't
;we must check the passed coordinates and alter them if necessary.
;If a coordinate is negative we will set it to -1 ( this is so that when
;we draw the boundary we will not get a line down the left hand side of the
;screen ).  Similarly if the right hand ( or bottom ) coordinate exceeds 2k
;we will set it to 2k+1.  The number 2k has been selected as this is a little
;larger than any of the screens we have to support so we will be able to draw
;the relevant part of any rectangle with decent performance.

        or      ax, ax                     ;Is X1 < 0 ?
        jns     short X1OK                 ;
        mov     ax, MINUS_ONE              ;if so then set X1 = -1
                                           ;
X1OK:                                      ;
        cmp     cx, ScreenWidth            ;Is X2 > ScreenWidth
        jle     short X2OK                 ;
        mov     cx, ScreenWidth            ;if so then set X2 = ScreenWidth + 1
        inc     cx                         ;
                                           ;
X2OK:                                      ;
        cmp     ax, cx                     ;Is X1 >= X2 ?
        jge     RTExit                     ;if so then get out now
                                           ;
        or      bx, bx                     ;Is Y1 < 0 ?
        jns     short Y1OK                 ;
        mov     bx, MINUS_ONE              ;if so then set Y1 = -1
Y1OK:                                      ;
        cmp     dx, ScreenHeight           ;Is Y2 > ScreenHeight
        jle     short Y2OK                 ;
        mov     dx, ScreenHeight           ;if so then set Y2 = ScreenHeight + 1
        inc     dx                         ;
Y2OK:                                      ;
        cmp     bx, dx                     ;Is Y1 >= Y2 ?
        jge     RTExit                     ;if so then get out now
                                           ;
                                           ;By this stage all coords are valid
                                           ;

        cmp     seg_lpPPen,0               ;Have we been passed a pen?
        je      short NullPenRect          ;nope, so go do inside         <03<
                                                                        ; <03<
                                                                        ; <03<
        push    ax                                                      ; <03<
        les     di, lpPPen                                              ; <03<
        mov     ax, es:[di]                                             ; <03<
        cmp     al, NULLPEN                                             ; <03<
        pop     ax                                                      ; <03<
        je      NullPenRect                                             ; <03<
                                                                        ; <03<


                                           ;otherwise use Polyline routine to
                                           ;draw rectangle border for us
        dec     cx                         ;MS's coords are one too big for
        dec     dx                         ;our purposes so drop them by one.
        mov     Count,5                    ;Set count
        lea     di, sRectPoints            ;Get pointer to area on stack
        mov     ss:[di].coord1.xcoord, ax  ;and fill this array with the
        mov     ss:[di].coord1.ycoord, bx  ;five coordinates needed to specify
        mov     ss:[di].coord2.xcoord, cx  ;the boundary to be drawn.
        mov     ss:[di].coord2.ycoord, bx  ;
        mov     ss:[di].coord3.xcoord, cx  ;
        mov     ss:[di].coord3.ycoord, dx  ;
        mov     ss:[di].coord4.xcoord, ax  ;
        mov     ss:[di].coord4.ycoord, dx  ;
        mov     ss:[di].coord5.xcoord, ax  ;
        mov     ss:[di].coord5.ycoord, bx  ;
        mov     off_lpPoints,di            ;Set lpPoints to point to this array
        mov     seg_lpPoints,ss            ;
        mov     BandFlags, DONTCLIP        ;Tell polyline we have set h/w clip
                                           ;
        push    ax                         ;Preserve ax,...dx round the
        push    bx                         ;polylines call.
        push    cx                         ;
        push    dx                         ;
                                           ;
        cCall   Polylines                  ;Call polylines to draw border
                                           ;
        pop     dx                         ;Restore original values of ax...dx
        pop     cx                         ;
        pop     bx                         ;
        pop     ax                         ;
        inc     ax                         ;Make allowances for the fact that
        inc     bx                         ;we have drawn a border round the
                                           ;rectangle.  No need to dec bottom
                                           ;right coords 'cos will be calling
                                           ;Roger's code which will do the dec.
        jmp     FillInterior                                            ; <03<


                                                                        ; <03<
Public NullPenRect                                                      ; <03<
NullPenRect:                                                            ; <03<
          ; <03< Null rectangles to be 'last pel' null
        dec     cx                                                      ; <03<
        dec     dx                                                      ; <03<



Public FillInterior
FillInterior:
                                           ;
        cmp     seg_lpPBrush, 0            ;Have we been passed a brush?
        je      short RTExit               ;if not then exit
                                           ;
        mov     Y1, bx                     ;Set up Y1
        mov     X1, ax                     ;Save ax ( X1 ) until we need it
        mov     X2, cx                     ;<02> Save CX ( X2 )
        les     di,lpPBrush                ;Get the brush into ES:DI
        mov     cl, es:[di]                ;<02>Get brush style into cl
        cmp     cl, 1                      ;<02>Is the brush hollow?
        je      short RTExit               ;<02>if so then exit
                                           ;
        les     di,lpDrawMode              ;Get the drawmode into ES:DI
        xor     bx, bx                     ;Set BX to zero
        mov     bl,es:[di+0]               ;Get the ROP into BL
        dec     bx                         ;Make it offset from 0
        mov     al, Rop2TranslateTable[bx] ;Get h/w mix into AL
        mov     ah,al                      ;assume an opaque draw
        mov     bl,es:[di+2]               ;get the opaque flag
        test    bl, 01h                    ;<02>Test state of bottom bit
        jz      short RTSetRop2            ;<02>If 0, we're opaque
        mov     ah,leave_alone_mix         ;if transparent, set background
                                           ;function to "leave alone"
                                           ;
;At this point:
;       AL has our foreground function.
;       AH has our background function.
;<02>   CL has brush style
;<02> If brush style = mono or hatched ( 2 or 3 ) we want to swap mixes over
;<02> because of the way HandleBrush will use them.  Need to isolate styles
;<02> 2 and 3 from other possibles ( 0 and 4 ).  To do this we check the
;<02> second bit.
                                           ;
        test    cl, 02h                    ;<02>Is the bit set ?
        jz      short RTSetRop2            ;<02>Solid or dithered so don't swap
        xchg    al, ah                     ;<02>Mono patt or hatched so swap
                                           ;
;<02> Now set the hardware mix to AX
                                           ;
RTSetRop2:
        memregbase                         ;Get base of memory mapped regs
                                           ;-----use BX on pain of death-----
        waitshort                          ;Wait for h/w not busy
        memregwrite  mix, ax               ;Set f/g and b/g mixes
                                           ;
        mov     cx, X2                     ;<02>Restore corrupted CX
        sub     cx, X1                     ;cx = xExtent
        jle     short RTExit               ;If extent <=0 get out now
        sub     dx, Y1                     ;dx = yExtent
        jle     short RTExit               ;If extent <=0 get out now
                                           ;
        arg     lpPbrush                   ;Pointer to physical brush
        arg     lpDrawMode                 ;This is lpDrawMode
        arg     1                          ;Destination = Map A
        arg     X1                         ;DestXOrg
        arg     Y1                         ;DestYOrg
        arg     cx                         ;xExt
        arg     dx                         ;yExt
        arg     0FFh                       ;Tell handle brush not to reset mix
        arg     BitsPixel                  ;Pass HandleBrush current bpp
                                           ;
        cCall   HandleBrushFar             ;Call HandleBrush to draw the rect.
                                           ;
RTExit:

cEnd

subttl          Set Clipping Rectangle
page +

;******************************************************************************
;
; Routine Name: SetClip
;
; Rotine Type: Public
;
; Purpose:  This routine intersects the clipping rectangle ( in ES:DI ) and
;           the screen.
;           If the resulting rectangle is zero or negative, in either X or Y,
;           then the Carry Flag is set, otherwise the Carry Flag is cleared
;           and the hardware scissor set.
;
; Variables: None
;
; Stack Variables: None
;
; Assumptions: Note that Windows's definition of the RECT data structure causes
;              the clip rectangle passed in to have its ending X & Y coordinates
;              1 greater than they're actually supposed to be.
;
; Entry:    ES:DI -> clipping rectangle
;
; Exit:     Carry set if intersection invalid
;           Carry cleared and hardware scissor set if intersection valid
;           Trashes ax, bx, cx, dx, si
;

cProc           SetClip,<NEAR,PUBLIC>

cBegin

        mov     sClipIsScreen, 0           ;Initialise flag
        mov     ax, es:[di].left           ;Get left edge of scissor rect.
        cmp     ax, 0                      ;Compare with lh side of screen
        jg      short SC1                  ;
        mov     ax, 0                      ;Maximise starting X coord.
        or      sClipIsScreen, 0001b       ;Set to indicate lhs of clip = screen
                                           ;
SC1:
                                           ;
        mov     cx, es:[di].right          ;Get right edge of scissor rect.
        cmp     cx, ScreenWidth            ;Compare with rhs of screen
        jl      short SC2                  ;
        mov     cx, ScreenWidth            ;Minimise ending X coord.
        or      sClipIsScreen, 0010b       ;Set to indicate rhs of clip = screen
                                           ;
SC2:
                                           ;
        sub     cx, ax                     ;Is ending X <= starting X ?
        jle     short SCBadExit            ;yes so get out setting carry flag
                                           ;
        mov     si, es:[di].top            ;Get top edge of scissor rect.
        cmp     si, 0                      ;Compare with top of screen
        jg      short SC3                  ;
        mov     si, 0                      ;Maximise starting Y coord.
        or      sClipIsScreen, 0100b       ;Set to indicate top of clip = screen
                                           ;
SC3:
                                           ;
        mov     dx, es:[di].bottom         ;Get bottom edge of scissor rect.
        cmp     dx, ScreenHeight           ;Compare with bottom of screen
        jl      short SC4                  ;
        mov     dx, ScreenHeight           ;Minimise ending Y coord.
        or      sClipIsScreen, 1000b       ;Set to indicate bot. of clip= screen
                                           ;
SC4:
                                           ;
        sub     dx, si                     ;Is ending Y <= starting Y ?
        jle     short SCBadExit            ;yes so get out setting carry flag
                                           ;
        cmp     sClipIsScreen, 0Fh         ;Does clip rect = screen ?
        je      short SCExit               ;Yes so no need to set extra h/w clip
                                           ;
        dec     cx                         ;Knock one off the X and Y extents
        dec     dx                         ;to keep Expressway happy.
                                           ;
        memregbase                         ;Set up base of regs. in hardware
        waitshort                          ;Wait for h/w not busy
        memregwrite  pi_map_index, maskmap ;Set to map D
        memregwrite  pi_map_base_ptr, 0    ;Don't need base address as no data
        memregwrite  mask_org.xcoord, ax   ;Set mask map X coord
        memregwrite  pi_map_width, cx      ;Set mask map width
        memregwrite  mask_org.ycoord, si   ;Set mask map Y coord
        memregwrite  pi_map_height, dx     ;Set mask map height
        mov     ScissorEnable, boundary_enabled ;<01> Set scissor flag (DWORD)
        clc                                ;Clear the carry flag
                                           ;
        jmp     short SCExit               ;and return
                                           ;
SCBadExit:
        stc                                ;set the carry flag for error
                                           ;
SCExit:

cEnd

sEnd            OutputSeg
end
