page            ,132
TITLE  Polygon Support for the Expressway WIndows3.0 driver
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*     Polygon.Asm
;/* Description:
;/*     This file contains the code to draw polygons direct to the screen
;/*     for the Windows 2 driver.  It is not used ( for performance reasons )
;/*     in the windows 3 driver.
;/*
;/* Entry Points:
;/*     Polygon
;/* Publics:
;/*  ?
;/* Externals:
;/*  ?
;/* Local Routines:
;/*
;/* Programmer:
;/*     Michael Coleman
;/* Date:
;/*     08th Mar 1990
;/* Change Activity:
;/*
;/*   25/04/90  MJC    <P006>    Fix problems with expansion of mono and
;/*                              hatched brushes at 4/8 bpp.
;/*   30/04/90  MJC    <P034>    Performance of polygons which hang off the edge
;/*                              of the screen is too slow.  Fixed by checking
;/*                              that polygon is on the screen and letting
;/*                              Windows break it down into scanlines if it
;/*                              isn't.  This also fixes a problem which
;/*                              would have occured with polygons whose bounding
;/*                              rectangle was > 4k in either dimension.
;/*  01/05/90  MJC     <P042>    Not setting ScreenBitmapSaved flag to false if
;/*                              going to corrupt data from SaveScreen call.
;/*                              Autoclose not working correctly.
;/***************************************************************************

.286

.xlist
include         CMACROS.INC
include         XGDIDEFS.INC
include         XEQU.INC
include         XDATA.INC
.list

;<P006>
sBegin          Data

PGColourTable label byte
           db 0
           db 0
           db 0
           db 0

sEnd            Data
;<P006>

subttl          Code Area
page +
createSeg       _OUTPUT,OutputSeg,word,public,CODE
sBegin          OutputSeg
assumes         cs,OutputSeg
assumes         ds,Data

.386

externNP        Polylines               ;in POLYLINE.ASM
externNP        SetClip                 ;in RECTNGLE.ASM

subttl          Code for Polygon Support
page +
cProc           OutputDummy,<FAR>

.xlist
include         OUTPUT.INC              ;contains stack definitions
include         XMAC.INC
.list

cBegin          <nogen>

;This routine exists so that we set up a stack frame which is correct for
;our common Output stack frame.  It's never called but allows us to make
;near calls to Output routines.

cEnd            <nogen>

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*     Polygon
;/* Routine Type:
;/*     Public
;/* Purpose:
;/*     To draw polygons onto the card
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/* 1. If the last coordinate in the passed array of points is not the same as
;/*    the first coordinate ( ie figure is not closed ) then I will autoclose
;/*    the figure for windows.  NOTE that it is possible that Windows will have
;/*    already ensured that the figures are closed so this may be a
;/*    pointless exercise.
;/* 2. I will obey the scissor rectangle if one is passed.
;/* 3. I will use the passed coordinates to draw the outline of the figure into
;/*    an area fill buffer and then get Expressway to fill the interior.  This
;/*    will result in the figure being drawn with top and left boundaries being
;/*    included and bottom and right being excluded which is convenient as this
;/*    is the result that Microsoft require.  Having filled the inside I will
;/*    then use the passed pen ( assuming there is one ) to redraw the outline.
;/*    This is going to be prone to strange results as it will be drawing onto
;/*    the original background for the bottom and right of the figure but onto
;/*    the new inside for top and left.  This will result in the potential for
;/*    the outline of the figure to change colour as you go round it.
;/*    Obviously, all will be well if the user selects an overpaint mix - here's
;/*    hoping they do. NOTE that this does have another worrying consequence;
;/*    namely, it will be possible to obtain different results by drawing a
;/*    rectangle using the polygon call as opposed to using the rectangle call.
;/* 4. I will assume that in the vast majority of cases I will be passed a valid
;/*    brush.  This means that I will, for the sake of convenience, perform some
;/*    calculations early on in the code which will prove superfluous if the
;/*    brush turns out to be invalid ( or indeed non existent ).
;/* 5. I will assume that if a pen has been passed to me that it is solid.
;/*    I do not know what windows will do if you ask it to draw a filled
;/*    polygon when the current pen is patterned but I suspect that it will
;/*    make a call to polyline to draw the outline ( with the styled pen )
;/*    and then make repeated calls to scanline to draw the interior.
;/*<P034> 6. If polygon requested is not completely on the screen then we will
;/*<P034>    fail and get Windows to break the polygon down into scanlines.
;/*----------------------------------------------------------------------
page +
cProc           Polygon,<NEAR,PUBLIC>

cBegin

        mov     sClosed, TRUE              ;Initially assume figure is closed
        mov     cx, Count                  ;Get number of points in array
        dec     cx                         ;Is there anything to do ?
        jle     PGExit                     ; - if not then get out
        les     di, lpPoints               ;ES:DI points to point array
        push    di                         ;Am about to corrupt CX and DX
        push    cx                         ;so save them for later use
        shl     cx, 2                      ;CX = offset to last coord pair
        mov     ax, es:[di]                ;AX = First X coord
        mov     bx, es:[di+2]              ;BX = First Y coord
        add     di, cx                     ;ES:DI points to last coord pair
        mov     dx, es:[di]                ;DX = Last X coord
        mov     si, es:[di+2]              ;SI = Last Y coord
        cmp     ax, dx                     ;Are start and end X's the same?
        jne     short PGNotClosed          ;No - so go set Autoclose flag
        cmp     bx, si                     ;Are start and end Y's the same ?
        je      short PGAutocloseSet       ;Yes - so all's well
                                           ;
PGNotClosed:
                                           ;
        mov     sClosed, FALSE             ;Need to close polygon ourselves
                                           ;
PGAutocloseSet:
                                           ;
;Now we must find the bounding rectangle for our polygon - ie the smallest
;rectangle which completely encloses our polygon subject to the restraint
;that it must not exceed the screen size.
;I will do this by looping through the coordinate array twice once for X
;and once for Y. The current largest coord will be in dx and the current
;smallest coord in bx.
                                           ;
        pop     cx                         ;Am going to use first pt as initial
        pop     di                         ;Max and Min
                                           ;
        push    di                         ;Save DI for later use
        push    cx                         ;Similarly save CX for later
        mov     bx, ax                     ;Initially set min X to start X
        mov     dx, ax                     ;Initially set Max X to start X
        add     di, 4                      ;Set pointer to next X coord
                                           ;
PGTestPixelLoopX:
                                           ;
        mov     ax, es:[di]                ;Get next coord
        add     di, 4                      ;Incrememt di to point to next coord
        cmp     ax, bx                     ;Is this a new minimum ?
        jge     short PGTryForMaxX         ;No, so see if new Max
        mov     bx, ax                     ;Yes, so set bx to this new value
        jmp     short PGPixelLoopEndX      ;and move on as can't be max aswell!
                                           ;
PGTryForMaxX:
                                           ;
        cmp     ax, dx                     ;Is this a new max ?
        jle     short PGPixelLoopEndX      ;No, so see if have any more to check
        mov     dx, ax                     ;Yes, so set dx to this new value
                                           ;
PGPixelLoopEndX:
                                           ;
        dec     cx                         ;Do we have more points to check ?
        jnz     PGTestPixelLoopX           ;Yes, so go do it
                                           ;
        mov     sRectPoints.coord1.xcoord, bx ;Save min X
        mov     sRectPoints.coord2.xcoord, dx ;Save max X
                                           ;
        pop     cx                         ;Restore CX
        pop     di                         ;Similarly restore DI
        add     di, 2                      ;ES:DI points to first Y coord
        mov     bx, es:[di]                ;Initially set min Y to start Y
        mov     dx, bx                     ;Initially set Max Y to start Y
        add     di, 4                      ;Set pointer to next Y coord
                                           ;
PGTestPixelLoopY:
                                           ;
        mov     ax, es:[di]                ;Get next coord
        add     di, 4                      ;Incrememt di to point to next coord
        cmp     ax, bx                     ;Is this a new minimum ?
        jge     short PGTryForMaxY         ;No, so see if new Max
        mov     bx, ax                     ;Yes, so set bx to this new value
        jmp     short PGPixelLoopEndY      ;and move on as can't be max aswell !
                                           ;
PGTryForMaxY:
                                           ;
        cmp     ax, dx                     ;Is this a new max ?
        jle     short PGPixelLoopEndY      ;No, so see if have any more to check
        mov     dx, ax                     ;Yes, so set dx to this new value
                                           ;
PGPixelLoopEndY:
                                           ;
        dec     cx                         ;Do we have more points to check ?
        jnz     PGTestPixelLoopY           ;Yes, so go do it
                                           ;
        mov     sRectPoints.coord1.ycoord, bx ;Save min Y
        mov     sRectPoints.coord2.ycoord, dx ;Save max Y
                                           ;
        mov     cx, 1                      ;<P034>Set CX to indicate error - for
                                           ;<P034>use if want polygon broken
                                           ;<P034>down into Scanlines.
        cmp     dx, 0                      ;<P034>If bot < 0 then nothing to do
        jl      PGExit                     ;<P034>make a good exit ( sets cx=0 )
        cmp     bx, ScreenHeight           ;<P034>If top >= ScreenHeight then
        jge     PGExit                     ;<P034>get out now setting cx = 0
                                           ;
        cmp     bx, 0                      ;<P034>If bounding rect overflows
        jl      PGErrorExit                ;<P034>the screen get out now
        cmp     dx, ScreenHeight           ;<P034>leaving cx = 1
        jg      PGErrorExit                ;<P034>
                                           ;
        mov     bx, sRectPoints.coord1.xcoord;<P034>Get min X
        mov     dx, sRectPoints.coord2.xcoord;<P034>Get max X
        cmp     dx, 0                      ;<P034>If rhs < 0 then nothing to do
        jl      PGExit                     ;<P034>make good exit ( cx=0 )
        cmp     bx, ScreenWidth            ;<P034>If lhs >= ScreenWidth then get
        jge     PGExit                     ;<P034>out now ( cx = 0 )
                                           ;
        cmp     bx, 0                      ;<P034>If bounding rect overflows
        jl      PGErrorExit                ;<P034>the screen get out now
        cmp     dx, ScreenWidth            ;<P034>leaving cx = 1
        jg      PGErrorExit                ;<P034>
                                           ;
        cmp     seg_lpClipRect, 0          ;Have we been passed a scissor rect
        je      short PGNoClip             ;If not then don't set h/w clip
        les     di, lpClipRect             ;Clip Rect into ES:DI
        cCall   SetClip                    ;Go set the hardware scissor
        jc      PGExit                     ;If no intersect then get out now
                                           ;
PGNoClip:
                                           ;
        mov     eax, ScissorEnable         ;Get local copy of ScissorEnable
        mov     sLocalScissorEnable, eax   ;in sLocalScissorEnable
        mov     eax, lpPPen                ;Get local copy of ptr to pen
        mov     sLocalPointer, eax         ;into sLocalPointer
        mov     sLocalPen, 0100h           ;Set up local pen to solid colour 1
        lea     si, sLocalPen              ;Get address of local pen
        mov     off_lpPPen, si             ;Set lpPPen to point to it
        mov     seg_lpPPen, ss             ;
        les     si, lpDrawMode             ;Drawmode into ES:SI
        mov     di, es:[si]                ;ROP into DI
        dec     di                         ;Make DI an offset from zero
        mov     al, Rop2TranslateTable[di] ;Convert ROP code into hardware mix
        mov     sRop2.foreground, al       ;and store in sRop2
        cmp     seg_lpPBrush, 0            ;Have we been passed a brush
        je      PGDrawOutline              ;If not then go do outline
        les     di, lpPBrush               ;Load the passed brush
        mov     ah, es:[di]                ;Get the brush style into ah
        cmp     ah, 1                      ;Have we been passed a null brush
        je      PGDrawOutline              ; - if so then go do outline
        mov     BrushStyle, ah             ; - otherwise save BrushStyle
                                           ;   and press on with the polygon
                                           ;Now we must clear our VRAM work
                                           ;buffer ( ie inside of bound rect )
        mov     ScreenBitmapSaved, FALSE   ;<P042>As we are going to trash any
                                           ;<P042>data saved by SaveScreen set
                                           ;<P042>flag to false.
        mov     eax, dword ptr VramBase    ;Get address of start of VRAM
        add     eax, VramAreaFillOffset    ;Add on offset to area fill buffer
        mov     cx, ScreenWidth            ;Set cx = screen width -1
        dec     cx                         ;
        mov     dx, ScreenHeight           ;Set dx = screen height -1
        dec     dx                         ;
        memregbase                         ;Set up gs:bx
        waitshort                          ;Wait for the h/w not busy
        memregwrite   pi_map_index, mapc   ;Set to Map C
        memregwrite   pi_map_base_ptr, eax ;
        memregwrite   pi_map_width, cx     ;Set map width to ScreenWidth - 1
        memregwrite   pi_map_height, dx    ;Set map height to ScreenHeight - 1
        memregwrite   pi_map_format, one_bit_per_pixel ;Set format to 1bpp
                                           ;
        mov     ax, sRectPoints.coord2.xcoord ;Get x coord of rhs of bound rect
        mov     cx, sRectPoints.coord1.xcoord ;Get x coord of lhs of bound rect
        memregwrite   dest_map.xcoord, cx  ;Set start of blit to top left
        sub     ax, cx                     ;Get width of bounding rect
        memregwrite   dim1, ax             ;Set as width of blit
        mov     xExt, ax                   ;Save X extent for later
        mov     ax, sRectPoints.coord2.ycoord ;Get y coord of bot of bound rect
        mov     cx, sRectPoints.coord1.ycoord ;Get y coord of top of bound rect
        memregwrite   dest_map.ycoord, cx  ;Set start of blit to top left
        sub     ax, cx                     ;Get height of bounding rect
        mov     yExt, ax                   ;Save Y extent for later
        memregwrite   dim2, ax             ;Set as height of blit
        memregwrite   mix, 0               ;Force result to 0's
                                           ;
;******************************************************************************
; blit  : Background source = Background        (00)
;         Foreground source = foreground        (00)
;         Step              = Pxblt             (1000)
;         Source            = Map C             (0011)   Keep E'way happy
;         Destination       = Map C             (0011)
;         Pattern           = foregnd fixed     (1000)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        memregwrite   pixel_op, 008338000h ;Go do our solid blit to initialise
                                           ;relevant part of map C to 0's
        mov     BandFlags, DONTCLIP        ;Tell polyline not to set clip for us
        mov     ScissorEnable, 000030030h  ;Set ScissorEnable to ensure that
                                           ;polyline draws an area outline into
                                           ;Map C without using the scissor
        mov     eax, lpDrawMode            ;Get local copy of ptr to DrawMode
        mov     sLocalDrawMode, eax        ;into sLocalDrawMode
        mov     sLocalRop, 7               ;Set sLocalRop to XOR so that we get
                                           ;correct result when drawing outline
        lea     si, sLocalRop              ;Get address of sLocalRop
        mov     off_lpDrawMode, si         ;Set lpDrawMode to point to it
        mov     seg_lpDrawMode, ss         ;
        cCall   Polylines                  ;Go draw outline.
        cmp     sClosed, TRUE              ;Are we already a closed figure ?
        je      short PGDoInside           ; - if so we have finished
                                           ; - else we must close the figure
        les     di, lpPoints               ;Get pointer to point array
        mov     ax, es:[di]                ;Get first X coord
        mov     bx, es:[di+2]              ;Get first Y coord
        mov     sRectPoints.coord4.xcoord, ax ;<P042>Save as our line end X
        mov     sRectPoints.coord4.ycoord, bx ;<P042>Save as our line end Y
        mov     cx, Count                  ;Get size of array
        dec     cx                         ;Get offset of last coord pair
        shl     cx, 2                      ;from start of array into CX
        add     di, cx                     ;ES:DI points to last point
        mov     ax, es:[di]                ;Get last X coord
        mov     bx, es:[di+2]              ;Get last Y coord
        mov     sRectPoints.coord3.xcoord, ax ;<P042>Save as our line start X
        mov     sRectPoints.coord3.ycoord, bx ;<P042>Save as our line start Y
        push    Count                      ;Save current count value
        mov     Count, 2                   ;Set count to draw our line
        push    lpPoints                   ;<P042>Save pointer to point array
        lea     di, sRectPoints.coord3     ;<P042>Get address on stack of our
                                           ;<P042>two points
        mov     off_lpPoints, di           ;<P042>Make lpPoints point to these
        mov     seg_lpPoints, ss           ;<P042>two coordinates.
        cCall   Polylines                  ;Call polyline routine to do line
        pop     lpPoints                   ;<P042>Restore pointer to point array
        pop     Count                      ;Restore original count
                                           ;
PGDoInside:
                                           ;
        mov     eax, sLocalDrawMode        ;Restore lpDrawMode to its former
        mov     lpDrawMode, eax            ;selfas have finished outline
        cmp     BrushStyle, 0              ;Is brush solid ?
        jne     short PGBrushNotSolid      ; - no so lets try something else
        lds     si, lpPBrush               ;DS:SI points to brush structure
        xor     ch, ch                     ;Zero CH
        mov     cl, [si].bnFgColour        ;Get solid brush colour into AH
        mov     al, sRop2.foreground       ;AL = h/w rop code
        mov     dx, xExt                   ;DX = X extent of bound rect
        mov     di, yExt                   ;DI = Y extent of bound rect
        waitshort                          ;Wait for not busy
        memregwrite  mix.foreground, al    ;Set fg mix on card
        memregwrite  mix.background, leave_alone_mix ;Set bg mix on card
        memregwrite  fg_colour, cx         ;Set fg colour on card
        memregwrite  dim1, dx              ;Set X extent of blit
        memregwrite  dim2, di              ;Set Y extent of blit
        mov     cx, sRectPoints.coord1.xcoord ;Get x coord of lhs of bound rect
        memregwrite  dest_map.xcoord, cx   ;Set start of blit to top left corner
        memregwrite  patt_map.xcoord, cx   ;in both dest and pattern maps
        mov     cx, sRectPoints.coord1.ycoord ;Get y coord of top of bound rect
        memregwrite  dest_map.ycoord, cx   ;Set start of blit to top left corner
        memregwrite  patt_map.ycoord, cx   ;in both dest and pattern maps
                                           ;
;******************************************************************************
; blit  : Background source = Background        (00)
;         Foreground source = foreground        (00)
;         Step              = Area fill PxBlt   (1010)
;         Source            = xxxx              (0000)
;         Destination       = Map A             (0001)
;         Pattern           = Map C             (0011)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        mov     sPixelOp, 00A013000h       ;Set sPixelOp to do a solid Area
                                           ;PxBlt with map C as pattern mask
        jmp     PGPerformBlit              ;Go and do the blit
                                           ;
PGBrushNotSolid:                           ;Here brush is either:- colour
                                           ;patterned, mono or hatched.
                                           ;
;******************************************************************************
; blit  : Background source = Source pixel map  (10)
;         Foreground source = Source pixel map  (10)
;         Step              = Area fill PxBlt   (1010)
;         Source            = Map B             (0010)
;         Destination       = Map A             (0001)
;         Pattern           = Map C             (0011)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        mov     sPixelOp, 0AA213000h       ;Set sPixelOp to do a solid Area
                                           ;PxBlt with map C as pattern mask
        les     di, lpPBrush               ;ES:DI points to brush struct
        waitshort                          ;Wait for h/w not busy
        mov     al, VramBrushWindow        ;Set up window to 1st page
        ioregwrite   pc_vram_indx, al      ;of off screen vram.
                                           ;
        memregwrite  mix.background, leave_alone_mix ;set bg mix to leave alone
                                           ;
        mov     cx, sRectPoints.coord1.xcoord ;Get x coord of lhs of bound rect
        memregwrite  dest_map.xcoord, cx   ;Set start of blit to top left corner
        memregwrite  patt_map.xcoord, cx   ;Set start of blit to top left corner
        sub     cx, word ptr es:[di].bnPatX;get the pattern origin X from brush
        and     cx, 07h                    ;find initial offset into brush
        memregwrite  src_map.xcoord, cx    ;Set source map start in h/w
                                           ;
        mov     cx, sRectPoints.coord1.ycoord ;Get y coord of top of bound rect
        memregwrite  dest_map.ycoord, cx   ;Set start of blit to top left corner
        memregwrite  patt_map.ycoord, cx   ;Set start of blit to top left corner
        sub     cx, word ptr es:[di].bnPatY; get the pattern origin Y from brush
        and     cx,07h                     ;find initial offset into brush
        memregwrite  src_map.ycoord, cx    ;Set source map start in h/w
                                           ;
        mov     cx, xExt                   ;CX = X extent of bound rect
        memregwrite  dim1, cx              ;Set X extent of blit
        mov     cx, yExt                   ;CX = Y extent of bound rect
        memregwrite  dim2, cx              ;Set Y extent of blit
                                           ;
        memregwrite  pi_map_index, mapb    ;We want to use Map B for source data
        mov     eax, dword ptr VramBrushBase ;Get base of area in VRAM
        memregwrite  pi_map_base_ptr, eax  ;and set in h/w
        memregwrite  pi_map_width, BRUSHSIZE  ;Set map width = brush width
        memregwrite  pi_map_height, BRUSHSIZE ;Set map height = brush height
                                           ;
        cmp     BrushStyle, 4              ;Is brush colour patterned ?
        je      PGColourPatterned          ;Yes so skip mono brush code
                                           ;No - have a mono or hatched brush
        les     di, lpDrawMode             ;ES:DI points to drawmode
        cmp     es:[di].bkMode, 0          ;Are we opaque?  ( 0 -> transparent)
        jne     short PGOpaque             ;Yes - so press on
                                           ;No - we must do an extra blit
                                           ;First copy brush data to map B
        memregwrite  pi_map_format, one_bit_per_pixel; Brush data is at 1bpp
        mov     al, one_bit_per_pixel + motorola ;Set memory access mode=1bpp
        ioregwrite   mem_access_mode, al   ;Moto. format, VRAM defaults to Intel
                                           ;Now we copy the brush data into VRAM
        mov     ax, VramWindow             ;Get the address of our window
        mov     es, ax                     ;Load the vram window seg
        mov     eax, VramBrushBase         ;
        mov     di, ax                     ;Get offset in the Vram window
        lds     si, lpPBrush               ;DS:SI points at brush
        add     si, bnBrushData            ;DS:SI points at 1bpp brush data
        mov     cx, 2                      ; 8 bytes to transfer
rep     movsd                              ; copy the brush to off-screen Vram
        push    fs                         ;Restore DS
        pop     ds                         ;
                                           ;
        memregwrite  mix.foreground, overpaint_mix  ;Set fg mix to overpaint
                                           ;
;******************************************************************************
; blit  : Background source = Source pixel map  (10)
;         Foreground source = Source pixel map  (10)
;         Step              = Area fill PxBlt   (1010)
;         Source            = Map B             (0010)
;         Destination       = Map C             (0011)
;         Pattern           = Map C             (0011)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
                                           ;
        memregwrite  pixel_op, 0AA233000h  ;Do the blit
                                           ;When we have expanded the brush data
                                           ;we will need to do a straight
                                           ;forward blit so reset sPixelOp now
;******************************************************************************
; blit  : Background source = Source pixel map  (10)
;         Foreground source = Source pixel map  (10)
;         Step              = PxBlt             (1000)
;         Source            = Map B             (0010)
;         Destination       = Map A             (0001)
;         Pattern           = Map C             (0011)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
                                           ;
        mov     sPixelOp, 0A8213000h       ;Set up Pixel op and fall through to
                                           ;brush expansion code.
                                           ;
PGOpaque:
                                           ;We must now expand the brush up to
                                           ;full colour using the approptiate
                                           ;fg and bg colours.
        cmp     BrushStyle, 3              ;Have we got a hatched brush ?
        je      short PGHatchedBrush       ;Yes - set colours from brush struct
                                           ;Brush is mono so set colours from
                                           ;Drawmode structure.
        les     di, lpDrawMode             ;ES:DI points to drawmode struct
        mov     al, byte ptr es:[di].TextColor ;Load current fg colour
        mov     sFgColour, al              ;and save it for later use
        mov     al, byte ptr es:[di].bkColor   ;Load current bg colour
        mov     sBgColour, al              ;and save it for later use
                                           ;
        jmp     short PGExpand             ;Now go expand the brush into map B
                                           ;
PGHatchedBrush:
                                           ;
        les     di, lpPBrush               ;ES:DI points to brush structure
        mov     al, byte ptr es:[di].bnFgColour ;Load hatch fg colour
        mov     sFgColour, al              ;and save it for later use
        mov     al, byte ptr es:[di].bnBgColour ;Load hatch bg colour
        mov     sBgColour, al              ;and save it for later use
                                           ;
PGExpand:
                                           ;Now we can expand the brush.
                                           ;Prepare Map B for expanded brush
        mov     al, CardBitsPixel          ;What is our destination bpp ?
        memregwrite  pi_map_format, al     ;Put it out to H/W ( 0,1,2,3,4 )
        or      al, motorola               ;Set memory access mode to Motorola
        ioregwrite   mem_access_mode, al   ;format VRAM defaults to Intel
                                           ;Now we copy the brush data into VRAM
        mov     ax, VramWindow             ;Get the address of our window
        mov     es, ax                     ;Load the vram window seg
        mov     eax, VramBrushBase         ;
        mov     di, ax                     ;Get offset in the Vram window
        lds     si, lpPBrush               ;DS:SI points at brush
        add     si, bnBrushData            ;Set ds:si to point to the brush data
                                           ;So, DS:SI points at unexpanded brush
                                           ;data and es:di points at map B
        mov     dx, 8                      ;We have 8 rows to expand
        push    bx                         ;<P006>Save BX for h/w access
                                           ;<P006>
        cmp     fs:CardBitsPixel, 2        ;<P006>Are we at 4 bpp ?
        je      short PG4BppExpand         ;<P006>If so then go do 4bpp expand
                                           ;
        mov     al, sFgColour              ;<P006>Get fg colour into AL
        mov     fs:PGColourTable[0], al    ;<P006>Save fg as first entry
        mov     al, sBgColour              ;<P006>Get bg colour in AL
        mov     fs:PGColourTable[1], al    ;<P006>Save bg as 2nd entry
        xor     bx, bx                     ;<P006>Going to use bx as index
                                           ;<P006>DX = no of bytes to expand
                                           ;<P006>
PG8BppExpandOuterLoop:
                                           ;DS:SI points at row to expand
        mov     cx, 8                      ;We have 8 bytes per row to set up
        lodsb                              ;Get brush data into al
        mov     ah, al                     ;<P006>Duplicate colour in top half
                                           ;
PG8BppExpandInnerLoop:
                                           ;<P006>
        mov     bl, ah                     ;<P006>get next bit and shift it
        shr     bl, 07h                    ;<P006>down to form index
                                           ;<P006>
        mov     al, fs:PGColourTable[bx]   ;<P006>get fg or bg colour from table
        stosb                              ;<P006>save expanded pixel
        shl     ah, 1                      ;<P006>get next bit to expand
        dec     cx                         ;<P006>Have we finished this row ?
        jnz     short PG8BppExpandInnerLoop;<P006> - no so go expand more data
        dec     dx                         ;<P006>Have we finished brush data ?
        jnz     short PG8BppExpandOuterLoop;<P006> - no so go do next row
        pop     bx                         ;<P006>Restore h/w access
                                           ;All done so now we go and display
        jmp     short PGSetRemainingRegisters ;the polygon
                                           ;
PG4BppExpand:
                                           ;<P006>Do 4bpp expansion
        mov     al, sFgColour              ;<P006>Get fg colour into AL
        and     al, 0fh                    ;<P006>Mask off top half ( 4bpp )
        mov     ah, al                     ;<P006>Replicate in AH
        shl     ah, 4                      ;<P006>Fg colour in high nibble
        mov     bl, sBgColour              ;<P006>Get bg colour in BL
        and     bl, 0fh                    ;<P006>Mask off top half ( 4bpp )
        mov     bh, bl                     ;<P006>Replicate in BH
        shl     bh, 4                      ;<P006>Bg colour in high nibble
        or      al, ah                     ;<P006>AL = fg fg
        mov     fs:PGColourTable[0], al    ;<P006>Save fgfg as first entry
        xor     al, ah                     ;<P006>AL = 0 fg
        or      ah, bl                     ;<P006>AH = fg bg
        mov     fs:PGColourTable[1], ah    ;<P006>Save fgbg as 2nd entry
        or      al, bh                     ;<P006>AL = bg fg
        mov     fs:PGColourTable[2], al    ;<P006>Save bgfg as 3rd entry
        or      bh, bl                     ;<P006>BH = bg bg
        mov     fs:PGColourTable[3], bh    ;<P006>Save bgbg as 4th entry
        xor     bx, bx                     ;<P006>Going to use bx as index
                                           ;<P006>DX = no of bytes to expand
PG4BppExpandOuterLoop:
                                           ;<P006>
        lodsb                              ;<P006>Get 1st byte of brush pattern
        mov     ah, al                     ;<P006>Ready to expand
        mov     cx, 4                      ;<P006>Expanded brush width ( bytes )
                                           ;<P006>
PG4BppExpandInnerLoop:
                                           ;<P006>
        mov     bl, ah                     ;<P006>get next two bits and shift
        shr     bl, 06h                    ;<P006>them down to form index
                                           ;<P006>
        mov     al, fs:PGColourTable[bx]   ;<P006>get fg and bg combination
        stosb                              ;<P006>save two expanded pixels
        shl     ah,2                       ;<P006>get next two bits to expand
        dec     cx                         ;<P006>Have we finished this row ?
        jnz     short PG4BppExpandInnerLoop;<P006> - no so go expand more data
        dec     dx                         ;<P006>Have we finished brush data ?
        jnz     short PG4BppExpandOuterLoop;<P006> - no so go do next row
        pop     bx                         ;<P006>Restore h/w access
                                           ;<P006>All done so we go and display
        jmp     short PGSetRemainingRegisters;<P006>the polygon.
                                           ;<P006>
                                           ;
                                           ;
PGColourPatterned:
                                           ;Now need to copy brush data into
                                           ;Map B.
        mov     al, CardBitsPixel          ;What is our destination bpp ?
        memregwrite  pi_map_format, al     ;Put it out to H/W ( 0,1,2,3,4 )
                                           ;
        or      al, motorola               ;Set memory access mode to Motorola
        ioregwrite   mem_access_mode, al   ;format VRAM defaults to Intel
                                           ;Now we copy the brush data into VRAM
        mov     ax, VramWindow             ;Get the address of our window
        mov     es, ax                     ;Load the vram window seg
        mov     eax, VramBrushBase         ;
        mov     di, ax                     ;Get offset in the Vram window
        mov     cx, 16                     ;We have 64 bytes to transfer
        lds     si, lpPBrush               ;DS:SI points at brush
        add     si, bnBrushData            ;Now DS:SI points at brush data
rep     movsd                              ;Copy the brush into off-screen Vram
                                           ;
PGSetRemainingRegisters:
                                           ;
        mov     al, sRop2.foreground       ;Get passed rop code ( translated )
        memregwrite   mix.foreground, al   ;and set it in the hardware
                                           ;
PGPerformBlit:
                                           ;
        mov     eax, sPixelOp              ;Set eax to the required blit
        or      eax, sLocalScissorEnable   ;OR in the scissor - if any
        memregwrite   pixel_op, eax        ;Perform the blit - polygon should
                                           ;now appear in all its glory !
                                           ;
PGDrawOutline:
                                           ;Here we will assume that a valid
                                           ;pen has been passed.  If this is
                                           ;not the case then polyline will
                                           ;just not do anything.
        push    fs                         ;Restore DS
        pop     ds                         ;
        mov     eax, sLocalPointer         ;Restore lpPPen to point to passed
        mov     lpPPen, eax                ;pen structure.
        mov     eax, sLocalScissorEnable   ;Set ScissorEnable to its original
        mov     ScissorEnable, eax         ;value.
        cCall   Polylines                  ;Go draw the outline
        cmp     sClosed, TRUE              ;Are we already a closed figure ?
        je      short PGExit               ; - if so we have finished
                                           ; - else we must close the figure
        les     di, lpPoints               ;Get pointer to point array
        mov     ax, es:[di]                ;Get first X coord
        mov     bx, es:[di+2]              ;Get first Y coord
        mov     sRectPoints.coord4.xcoord, ax ;<P042>Save as our line end X
        mov     sRectPoints.coord4.ycoord, bx ;<P042>Save as our line end Y
        mov     cx, Count                  ;Get size of array
        dec     cx                         ;Get offset of last coord pair
        shl     cx, 2                      ;from start of array into CX
        add     di, cx                     ;ES:DI points to last point
        mov     ax, es:[di]                ;Get last X coord
        mov     bx, es:[di+2]              ;Get last Y coord
        mov     sRectPoints.coord3.xcoord, ax ;<P042>Save as our line start X
        mov     sRectPoints.coord3.ycoord, bx ;<P042>Save as our line start Y
        push    Count                      ;Save current count value
        mov     Count, 2                   ;Set count to draw our line
        push    lpPoints                   ;<P042>Save pointer to point array
        lea     di, sRectPoints.coord3     ;<P042>Get address on stack of our
                                           ;<P042>two points
        mov     off_lpPoints, di           ;<P042>Make lpPoints point to these
        mov     seg_lpPoints, ss           ;<P042>two coordinates.
        cCall   Polylines                  ;Call polyline routine to do line
        pop     lpPoints                   ;<P042>Restore pointer to point array
        pop     Count                      ;Restore original count
                                           ;
PGExit:
                                           ;<P034>If we have drawn requested
        xor     cx, cx                     ;<P034>polygon then we must set CX=0
                                           ;
PGErrorExit:                               ;<P034>Else exit with CX = 1 as set
                                           ;<P034>earlier in the code.

cEnd
sEnd            OutputSeg
end
