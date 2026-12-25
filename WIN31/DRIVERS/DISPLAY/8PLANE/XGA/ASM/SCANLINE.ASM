page            ,132
TITLE  Scanline Support for the Expressway Windows3.0 driver
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*     Scanline.Asm
;/* Description:
;/*     This file contains the code to handle scanlines which are drawn onto
;/*     the card.
;/* Entry Points:
;/*     Scanlines
;/* Publics:
;/*  ?
;/* Externals:
;/*  ?
;/* Local Routines:
;/*     None
;/* Programmer:
;/*     Michael Coleman
;/* Date:
;/*     11th Jan 1990
;/* Change Activity:
;/*      <01>       10-Mar-90      MJC    ScissorEnable is now a DWORD
;/*      <02>       29-Mar-90      MJC    Must swap fg/bg mixes if have a
;/*                                       mono/hatched brush and transparent
;/*      <03>       29-Mar-90      MJC    Only use pen if it is solid
;/*      <04>       29-Mar-90      MJC    Change method of testing opaque flag
;/*                                       do a 'test' instead of a 'rcr'
;/*
;/***************************************************************************

.286

.xlist
include         CMACROS.INC
include         XEQU.INC
include         XGDIDEFS.INC
include         XDATA.INC
.list

subttl          Code Area
page +


subttl          External Definitions
externFP        HandleBrushFar             ;In Brush.Asm
externNP        SetClip                    ;In Rectngle.Asm
page +


createSeg       _OUTPUT,OutputSeg,word,public,CODE
sBegin          OutputSeg

assumes         cs,OutputSeg
assumes         ds,Data


.386

subttl          Code for Scanline Support
page +
cProc           OutputDummy,<FAR>

include         OUTPUT.INC                      ;contains stack definitions
include         XMAC.INC

cBegin          <nogen>

;This routine exists so that we set up a stack frame which is correct for
;our common Output stack frame.  It's never called but allows us to make
;near calls to Output routines.

cEnd            <nogen>

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*     Scanlines
;/* Routine Type:
;/*     Public
;/* Purpose:
;/*     To draw scanlines onto the card
;/*
;/* Variables:
;/*
;/* Stack Variables:
;/*     sTempYCoord  - temporary storage of Y coordinate
;/*     sFgColour   - temporary storage of fg colour
;/*
;/* Assumptions:
;/*
;/* Statements:
;/*<03>      1. If there is no brush ( or it's null ) then I will only use the
;/*<03>         pen if it is solid.
;/*----------------------------------------------------------------------
page +

cProc           Scanlines,<NEAR,PUBLIC>,<ds>

cBegin

        cmp     seg_lpClipRect, 0          ;Have we been passed a scissor rect
        je      short SCNoClip             ;If not then don't set h/w clip
        les     di, lpClipRect             ;Clip Rect into ES:DI
        cCall   SetClip                    ;Go set the hardware scissor
        jc      SCEnd                      ;If no intersect then get out now

;Prior to drawing anything we must set up the hardware with information from
;the DrawMode structure so we will get this done now.

SCNoClip:
        les     di,lpDrawMode              ;Get the drawmode into ES:DI
        xor     bx, bx                     ;Set BX to zero
        mov     bl, es:[di]                ;Get the ROP into BL
        dec     bx                         ;Make it offset from 0
        mov     al, Rop2TranslateTable[bx] ;Get h/w mix into AL
        mov     ah, al                     ;Assume an opaque draw
        mov     bx, es:[di+2]              ;Get the opaque flag
        test    bx, 01h                    ;<04>Are we opaque ?
        jz      short SCSetRop2            ;<04>Yes so carry on
        mov     ah, leave_alone_mix        ;If transparent, set background
                                           ;function to "leave alone"

;At this point:
;       AL has our foreground function.
;       AH has our background function.
;So we just output these values to the card

SCSetRop2:

        mov     sRop2, ax                  ;<02>Save mix so we can set it later

;Now we start to try to ascertain what form of brush or pen we are being asked
;to use to draw the scanline.

        cmp     seg_lpPBrush, 0            ;Is there a brush ?
        je      SCGetPen                   ;nope, go try for a pen

;We now know that we have been passed a brush so we must decide which type it
;is and act accordingly.

        les     di, lpPBrush               ;ES:DI points to physical brush
        mov     ax, es:[di]                ;Load brush style into al and, if it
                                           ;has been set, colour into ah.
        cmp     al, 1                      ;Do we have a null brush ?
        je      SCGetPen                   ;Yes, so try for a pen
                                           ;No, so see if we have a solid brush
        cmp     al, 0                      ;Do we have a solid brush ?
        jne     short SCBrushNotSolid      ;No so try something else
        mov     sFgColour, ah              ;Save solid brush colour away
        jmp     SCDoSolidLine              ;Go and draw solid line

SCBrushNotSolid:

;Here we just pass responsibility on to the HandleBrush routine to cope with
;the remaining possible styles of brush.
;<02>By this stage we know that the brush is one of mono patterned, hatched,
;<02>or dithered.  If we are transparent then because of the way that handle
;<02>brush will treat a mono( hatched ) brush we must interchange the fg and bg
;<02>mixes.  For simplicity I will always interchange the fg and bg mixes on
;<02>either of the mono brushes - this will work 'cos if we are opaque then
;<02>fg and bg mixes are already set the same so swapping has no effect.

        mov     cx, sRop2                  ;<02>Get the saved fg/bg mixes
        cmp     al, 4                      ;<02>If brush is ditherd don't swap
        je      short SCDitheredBrush      ;
        xchg    cl, ch                     ;<02>Otherwise swap fg/bg mixes
                                           ;
SCDitheredBrush:
                                           ;
        memregbase                         ;<02>Get base of memory mapped regs
        waitshort                          ;<02>Wait for h/w not busy
        memregwrite  mix, cx               ;<02>Set f/g and b/g mixes
                                           ;
;Set up a loop to draw "Count" number of scanlines:

        mov     cx,Count                   ;Make CX our loop counter
        sub     cx, 1                      ;Correct for point containing
                                           ;only Y-coordinate
        jbe     SCEnd                      ;No coords. passed so get out now
        les     di,lpPoints                ;ES:DI points at our point array
        mov     si, es:[di+2]              ;Load y coordinate into si
        mov     sTempYCoord, si            ;and save away in sTempYCoord
        add     di,4                       ;make ES:DI point at the 1st X coord.
                                           ;
SCBrushLoop:
                                           ;
        mov     ax, es:[di]                ;Get starting X
        add     di, 2                      ;
        cmp     ax, 0                      ;If X1 >= 0
        jge     short SCBrushX1OK          ;then leave it alone
        mov     ax, 0                      ;else set X1 = 0
                                           ;
SCBrushX1OK:
        mov     X1, ax                     ;Get ending X
        mov     ax, es:[di]                ;
        add     di, 2                      ;
        cmp     ax, TWOK_PLUS_ONE          ;Is X2 > 2k
        jl      short SCBrushX2OK               ;
        mov     ax, TWOK_PLUS_ONE          ;if so then set X2 = 2k+1
                                           ;
SCBrushX2OK:
                                           ;
        mov     si, ax                     ;SI = delta X
        sub     si, X1                     ;Draw up to, but not including last
                                           ;pel.  HandleBrush will knock one
                                           ;off extent to keep eway happy.
        jle     short SCBrushLoopEnd       ;If SI < 1 then don't draw scanline
                                           ;
                                           ;
        push    cx                         ;Preserve CX round HandleBrush
        push    es                         ;Preserve ES and DI so that
        push    di                         ;I can find next pair of points.
        mov     al,0ffh                    ;Tell 'em not to reset the function
        arg     lpPBrush                   ;
        arg     lpDrawMode                 ;
        arg     1                          ;Destination = map A
        arg     X1                         ;this is DstxOrg
        arg     sTempYCoord                ;this is DstyOrg
        arg     si                         ;this is xExt
        arg     1                          ;this is yExt
        arg     0FFh                       ;I have already set the mix
        arg     BitsPixel                  ;Pass HandleBrush the current bpp
        cCall   HandleBrushFar             ;Call HandleBrush routine to do work
        pop     di                         ;Restore saved values for ES and DI
        pop     es                         ;
        pop     cx                         ;Restore CX value save before call
                                           ;
SCBrushLoopEnd:
                                           ;
        dec     cx                         ;Any more scanlines to draw ?
        jnz     SCBrushLoop                ;Yes, so go do them
        jmp     SCEnd                      ;Nope so get out
                                           ;
SCGetPen:
        cmp     seg_lpPPen,0               ;Is there a pen ?
        je      SCEnd                      ;no, so get out now
;        mov     ax, ds                     ;
;        mov     es, ax                     ;Set ES= DS
        les     di,lpPPen                  ;Get the pen into ES:DI
        mov     ax, es:[di]                ;Get pen style in AL, colour in AH
        mov     sFgColour, ah              ;Save pen colour away
        cmp     al, 0                      ;<03>Is the pen solid?
        je      short SCDoSolidLine        ;<03>If so then go do solid line
        jmp     SCEnd                      ;<03>Otherwise exit
                                           ;
SCDoSolidLine:
                                           ;
;Set up a loop to draw "Count" number of scanlines:
                                           ;
        mov     cx,Count                   ;Make CX our loop counter
        sub     cx, 1                      ;Correct for point containing
                                           ;only Y-coordinate
        jbe     short SCEnd                ;No coords. passed so get out now
                                           ;
;******************************************************************************
; blit  : Background source = Background        (00)
;         Foreground source = foreground        (00)
;         Step              = Pxblt             (1000)
;         Source            = xxxx              (0000)
;         Destination       = Map A or B        (0001) or (0010)
;         Pattern           = foregnd fixed     (1000)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        mov     edx, 008018000h            ;Setup to do solid blit
        or      edx, ScissorEnable         ;<01> Enable mask map if required
                                           ;
        mov     ax, sRop2                  ;<02>Get saved fg/bg mixes
        memregbase                         ;<02>Get base of memory mapped regs
        waitshort                          ;<02>Wait for h/w not busy
        memregwrite  mix, ax               ;<02>Set f/g and b/g mixes
                                           ;
        lds     si,lpPoints                ;DS:SI points at our point array
                                           ;Have finished with data segment so
                                           ;can happily corrupt DS.
        mov     di, [si+2]                 ;Load y coordinate into di
        mov     sTempYCoord, di            ;and save away in sTempYCoord
        add     si,4                       ;make DS:SI point at the 1st X coord.
                                           ;
SCLoop:
                                           ;
        lodsw                              ;Get starting X
        cmp     ax, 0                      ;If X1 >= 0
        jge     short SCX1OK               ;then leave it alone
        mov     ax, 0                      ;else set X1 = 0
                                           ;
SCX1OK:
        mov     X1, ax                     ;
        lodsw                              ;Get ending X
        cmp     ax, TWOK_PLUS_ONE          ;Is X2 > 2k
        jl      short SCX2OK               ;
        mov     ax, TWOK_PLUS_ONE          ;if so then set X2 = 2k+1
                                           ;
SCX2OK:
                                           ;
        mov     di, ax                     ;
        sub     di, X1                     ;DI = delta X
        dec     di                         ;Don't draw last pel and Eway needs
                                           ;length given to be one less than no
                                           ;of pels we want to draw.
        js      short SCLoopEnd            ;If DI < 0 then don't draw scanline
                                           ;
        waitshort                          ;
        memregwrite  dim1, di              ;X extent - 1
        memregwrite  dim2, 0               ;Y extent - 1
        mov     ax, X1                     ;ax = starting X coordinate
        memregwrite  dest_map.xcoord, ax   ;Starting X coord
        mov     ax, sTempYCoord            ;Starting Y coordinate
        memregwrite  dest_map.ycoord, ax   ;
        mov     al, sFgColour              ;Pen colour
        xor     ah, ah                     ;set ah to 0
        memregwrite  fg_colour, ax         ;is set as foreground.
        memregwrite  pixel_op, edx         ;Issue command to draw rectangle.
                                           ;
SCLoopEnd:
        dec     cx                         ;Any more scanlines to draw ?
        jnz     SCLoop                     ;Yes, so go do them
                                           ;
SCEnd:
cEnd

sEnd            OutputSeg
end

