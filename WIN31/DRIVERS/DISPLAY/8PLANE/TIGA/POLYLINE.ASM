;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: POLYLINE.ASM                                                    ;
;                                                                        ;
;  This module contains functions associated with graphics output.       ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  OutputDummy()            -                                            ;
;  Polylines()              -                                            ;
;  MemoryPolyline()         -                                            ;
;  ColourMemoryLineDraw_8() -                                            ;
;  ColourMemoryLineDraw_4() -                                            ;
;  MonoMemoryLineDraw()     -                                            ;
;  MemoryOutputClip()       - Create a clipping rect for memory draws    ;
;------------------------------------------------------------------------;
;  03/07/91 - Changed refs to Rop2 to lRop                         JGL   ;
;  03/27/91 - Scrapped OUTPUT segment                              MAD   ;
;  04/04/91 - Reset cliprect in abort cases of polygon             MDA   ; 
;  09/12/91 - Pen style changed to index -                         J.Ort ;
;  09/17/91 - Draw Mode table logic modification                   GBS   ;
;  09/24/91 - Reuse PenStyle/StyleToggle within polylines          WSE   ;
;------------------------------------------------------------------------;
make_clip_inclusive     equ     1
exclude_last_point      equ     0
do_extra_clip   equ     0
preserve_dir_flag       equ     1
do_preclip      equ     1
debug_asym      equ     0
break_wdeb386   equ     0

FIX_FOR_DMT     equ     0       ; (0 = fix is in)


page            ,132
title           Polylines Support for TIGA Windows
.286c
;
;
.xlist
include         cmacros.inc
include         tiga.inc
include         externs.inc
include         debug.inc
.list
;
;
left    equ     0
top     equ     2
right   equ     4
bottom  equ     6

if      FIX_FOR_DMT
externFP    FreeSelector
externFP    AllocCSToDSAlias
endif
;
;
;
subttl          Code Area
page +
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
externW         DrawModeTbl                     ;in DRAWMODE.ASM
externB         RotatingBitTable                ;in PIXEL.ASM
externB         PenTranslateTable
;
;
subttl          Code for Polyline Support
page +
cProc           OutputDummy,<FAR>
;
;
include         OUTPUT.INC                      ;contains stack definitions
;
;
cBegin          <nogen>
;
;This routine exists so that we set up a stack frame which is correct for
;our common Output stack frame.  It's never called but allows us to make
;near calls to Output routines.
;
cEnd            <nogen>
;
;
page +
cProc           Polylines,<NEAR,PUBLIC>
;
cBegin
;
;First, check to see if poly vertices will fit into TIGA's command buffer.
;If not, an alternate method will be used.
;
if      debug_asym
        push    ax
        mov     ax,0e31h
        int     10h
        pop     ax
endif


        mov     ax,Count                        ;get nbr of vertices
        cmp     ax,1000/4                       ;at most 256 vertices will 
                                                ; fit into min TIGA comm buffer
        jbe     no_overflow                     ;it will fit, use comm buffer
        call    UseOffscreenBuffer              ;otherwise, use offscreen mem
        jmp     PLExit

PLExitRestoreCliprect:
        push    -1
        sub     sp,6
        push    4                       ;send argument length = 4
        push    SetClippingRect         ;send command
        cCall   _dm_cmd                 
        add     sp,12                   ;fix the stack
        jmp     PLExit

no_overflow:
;
;Next, get our pen and see if it's valid:
;
        lds     si,lpPPen                       ;get the pen into DS:SI
        mov     ax,ds                           ;
        or      ax,si                           ;is there a pen?
        jz      PLExitRestoreCliprect           ;nope, get out now
        lodsb                                   ;get the pen style
        cmp     al,5
        jz      PLExitRestoreCliprect           ;yes, get out now
        mov     bh,al                           ;save the pen style
;
;Next, send the pointer to the polyline vertices:
;
        push    seg_lpPoints                    ;
        push    off_lpPoints                    ;
        mov     ax,Count                        ;get nbr of vertices
        shl     ax,2                            ;get nbr of bytes in array
        push    ax                              ;send this to board
        push    1                               ;send nbr of long pointers = 1
;
;Set our colours and pen (DS:SI points to the pen foreground colour)
;
        push    BackgroundColour                ;
        push    [si]                            ;send the foreground colour
        mov     bl,BrushPenFlags                ;get the flags into position
        push    bx                              ;send the flags and pen style
        push    lRop2                           ;send the Rop
        push    4                               ;send nbr of fixed params = 4
        push    OutputPolyline                  ;
        cCall   _dm_pcmd                        ;
        add     sp,20                           ;fix the stack
;
public  PLExit
PLExit:
if      debug_asym
        push    ax
        mov     ah,0eh
        mov     al,46
        int     10h
        pop     ax
endif
cEnd

UseOffscreenBuffer  proc    NEAR
;
        Push    di
        Push    es
        mov     ax,ds
        mov     es,ax                           ;set es = ds
        lds     si,lpPPen                       ;get the pen into DS:SI
        mov     ax,ds                           ;
        or      ax,si                           ;is there a pen?
        jz      UOBExitRestoreCliprect          ;nope, get out now
        lodsb                                   ;get the pen style
        cmp     al,5
        jz      UOBExitRestoreCliprect          ;yes, get out now
        mov     ah,al        
        mov     di,ax                           ;save the pen style
;
;Next, send the polyline vertices to the GSP's offscreen buffer:
;
        mov     ax,Count                        ;get nbr of vertices
        shl     ax,2                            ;get nbr of bytes in array
        push    ax                              ;save #bytes for later
        push    0                               ;no swizzle
        push    ax                              ;send #bytes 
        push    word ptr es:OffScreenAddr+2     ;send address to start of
        push    word ptr es:OffScreenAddr       ; offscreen memory
        push    seg_lpPoints                    ;send address of 
        push    off_lpPoints                    ; polyline vertices
        call    _synchronize                    ;make sure GSP is done with
                                                ; offscreen memory
        cCall   _host2gsp                       ;send the polygon vertices
        add     sp,12                           ;fix up the stack
;
;Set our colours and pen (DS:SI points to the pen foreground colour)
;NOTE: Count is already pushed on the stack
;
        push    BackgroundColour                ;
        push    [si]                            ;send the foreground colour
        mov     bx,di                           ;restore the pen style
        mov     bl,BrushPenFlags                ;get the flags into position
        push    bx                              ;send the flags and pen style
        push    lRop2                           ;send the Rop
        push    5                               ;send fixed params words = 5
        push    OutputPolyline                  ;
        cCall   _dm_cmd                         ;
        add     sp,14                           ;fix the stack
;
UOBExit:
        Pop     es        
        Pop     di
        ret

UOBExitRestoreCliprect:
        push    -1
        sub     sp,6
        push    4                       ;send argument length = 4
        push    SetClippingRect         ;send command
        cCall   _dm_cmd                 
        add     sp,12                   ;fix the stack

        Pop     es        
        Pop     di
        ret

UseOffscreenBuffer  endp

;
;
subttl          Main Memory Polyline Draws
page +
cProc           MemoryPolyline,<NEAR,PUBLIC>
;
cBegin
;
;       Our memory polyline drawing routine is going to be a very simple
;Bresenham Algorithm, a "Differential Data Analyzer" as described in the
;book "Microcomputer Displays, Graphics, and Animation" by Bruce Artwick
;(published by Prentice-Hall 1984,85).  Since this algorithm is used only
;occasionaly (ie: "Calculator" uses it to draw the frames around the buttons),
;we are not going to special case horizontal or vertical lines.
;
;Exit:
;       DS is destroyed.
;
PenStyle        equ     [dssave]            ;make a nicer sounding equate
;
if      debug_asym
        push    ax
        mov     ah,0eh
        mov     al,32h
        int     10h
        pop     ax
endif

if      break_wdeb386
        int     1
endif
        lds     si,lpPPen                       ;now DS:SI --> pen data struct
        assumes ds,nothing
        mov     ax,ds                           ;is there a pen?
        or      ax,si                           ;
        jz      MPLLeave                        ;there's no pen, get out now
        lodsb                                   ;now AL has the pen style mask
        mov     bx,CodeOFFSET PenTranslateTable
        xlat    cs:PenTranslateTable	;now AL has the 8 bit line pattern
        xor     ah,ah                           ;initialize style toggle
        mov     PenStyle,ax                     ;save style mask and toggle
        or      al,al                           ;is it a hollow pen?
        jnz     MPLGetPenColour                 ;nope, continue
;
MPLLeave:
;
;There is no pen, or the pen is hollow, this is an exit point.
;
        jmp     MPLExit                         ;no, get out now
;
public  MPLGetPenColour
MPLGetPenColour:
        lodsw                                   ;get the pen's colour
        mov     ForegroundColour,ax             ;save it as the foreground
;
;Now get the background colour and opaque parameters from the DrawMode:
;
        lds     si,lpDrawMode                   ;get pointer to DrawMode
        mov     al,[si+2]                       ;get the opaque flag
        mov     BrushPenFlags,al                ;save this
        mov     ax,[si+4]                       ;get the background colour
        mov     BackgroundColour,ax             ;save it
;
;Now, we must retrieve the raster operation and plug its code into our
;respective drawing routines.
;
        mov     bx,[si+0]                       ;get Rop2
        dec     bx                              ;make it offset from 0
        shl     bx,1                            ;and make it a word offset
                                                ;into DrawMode table
        add     bx,OFFSET DrawModeTbl           ;add on base of table
        mov     ax,cs:[bx]                      ;make DS:SI --> Rop handler
        mov     lRop2,ax                        ;we use it here for mono
if      FIX_FOR_DMT
        cmp     DstColourFormat,1               ;is it monochrome?
        je      MPLGetPDevice                   ;yes, we've got the address
;
MPL4PlaneRop:
;
; get a data alias for our code segment

        mov     ax,cs
        cCall   AllocCSToDSAlias,<ax>   ;Must generate an alias for the CS.
        mov     es,ax

;Now determine which routine we must insert the Rop drawing code into:
;
        cmp     DstColourFormat,4               ;is it 4 bpp?
        jne     MPL8PlaneRop                    ;nope, it's 8 plane
        mov     di,OFFSET CMLDRop2_4            ;
        jmp     short MPLRopCommon              ;
;
MPL8PlaneRop:
        mov     di,OFFSET CMLDRop2_8   ;
;
MPLRopCommon:
        mov     ax,cs                           ;
        mov     ds,ax                           ;
        mov     si,lRop2                        ;restore saved pointer to Rop
        movsw                                   ;move in 8 bytes of Rop code
        movsw                                   ;
        movsw                                   ;
        movsw                                   ;

        cCall   FreeSelector,<es>       ;And free up the alias.
endif
MPLGetPDevice:
;
;Get the pointer to the bitmap data structure and save some salient
;parameters:
;
        lds     si,lpDstDev                     ;get the bitmap's PDevice
        mov     ax,[si+22]                      ;get huge bitmap flag
        mov     HugeBitmapFlag,ax               ;
        mov     ax,[si+24]                      ;get nbr of lines per segment
        mov     ScanlinesPerSegment,ax          ;
        mov     ax,[si+6]                       ;get nbr of bytes per line
        mov     BytesPerLine,ax                 ;
        mov     di,ds                           ;make ES:DI --> Bitmap
        mov     es,di                           ;
        mov     di,si                           ;
        cCall   MemoryOutputClip                ;create a clipping rectangle
        jnc     can_draw
        jmp     MPLExit
can_draw:
        lds     si,lpPoints                     ;DS:SI points at our point array
        mov     cx,Count                        ;make CX a point loop counter
        dec     cx                              ;but correct for extra point
                                                ;(since points are connected)
;
public  MPLLoop
MPLLoop:
;
;At this point:
;       DS:SI points at the next polyline to do.
;       ES:DI points to the BITMAP data structure.
;       CX contains our loop counter.
;
;We always want to assure that we draw in terms of increasing Y.  Thus, check
;the coordinates and switch 'em if necesary so that Y1 <= Y2
;
        push    cx                              ;save line loop counter
        push    di                              ;save the pointer to BITMAP
        push    es                              ;
        mov     LineError,0                     ;init the error tracker
        les     di,es:[di+10]                   ;get pointer to bitmap bits
                                                ;into ES:DI
        mov     StartingBitmapSeg,es            ;save the starting segment
        lodsw                                   ;get starting X-coordinate in DX
        mov     dx,ax                           ;
        lodsw                                   ;get starting Y-coordinate in CX
        push    si                              ;save pointer to next line
        mov     cx,ax                           ;
        mov     bx,[si]                         ;get ending X-coordinate in BX
        mov     ax,[si+2]                       ;get ending Y-coordinate in AX
ife     do_preclip
        cmp     cx,ax                           ;is starting-Y <= ending-Y?
        jle     MPLSaveCoordinates              ;yes, go save the coordinates
        xchg    cx,ax                           ;otherwise, exchange the
        xchg    dx,bx                           ;X & Y coordinates
endif
;
public  MPLSaveCoordinates
MPLSaveCoordinates:
        mov     X1,dx                           ;save starting X
        mov     X2,bx                           ;save ending X
        mov     Y1,cx                           ;save starting Y
        mov     Y2,ax                           ;save ending Y

if      do_preclip
        call    CliptoRect
        jc      MPLEndLoop
        mov     dx,X1
        mov     cx,Y1
        mov     ax,Y2
        mov     bx,X2
        cmp     cx,ax                           ;is starting-Y <= ending-Y?
        jle     chk_dest_format                 ;yes, go save the coordinates
        xchg    cx,ax                           ;otherwise, exchange the
        xchg    dx,bx                           ;X & Y coordinates
        mov     X1,dx                           ;save starting X
        mov     X2,bx                           ;save ending X
        mov     Y1,cx                           ;save starting Y
        mov     Y2,ax                           ;save ending Y
endif

if      do_extra_clip
        cmp     cx,0                            ;preclip y1 cause
        jl      MPLEndLoop                      ;of the horrible clipping and
        cmp     dx,0                            ;preclip x1 cause
        jl      MPLEndLoop                      ;of the horrible clipping and
endif
chk_dest_format:
        cmp     DstColourFormat,1               ;is bitmap monochrome?
        jne     MPLCalcStartingByteOffset       ;nope, we're in colour
        mov     ax,dx                           ;copy starting X into AX
        shr     dx,3                            ;get byte offset of starting X
        and     al,07h                          ;get starting X's bit offset
        mov     bx,OFFSET RotatingBitTable
        xlat    cs:RotatingBitTable             ;
        mov     RunningBitMask,al               ;save this bitmask
        jmp     short MPLSaveStartingByteOffset ;go save the byte offset
;
MPLCalcStartingByteOffset:
        cmp     DstColourFormat,4               ;is this a 4 plane bitmap?
        jne     MPLSaveStartingByteOffset       ;nope, continue
        shr     dx,1                            ;now DX has the starting byte
                                                ;which contains our start nibble
;
MPLSaveStartingByteOffset:
        add     di,dx                           ;now ES:DI points at the byte
                                                ;offset in line
;
;At this point, CX has Y1.  Calculate the segment that Y1 is in:
;
        mov     ax,cx                           ;get starting-Y into AX
        cmp     HugeBitmapFlag,0                ;is this a huge bitmap?
        je      MPLDraw                         ;nope, just continue
;
public  MPLHugeBitmap
MPLHugeBitmap:
        xor     dx,dx                           ;zero DX for word length divide
        div     ScanlinesPerSegment             ;AX will have the segment nbr
                                                ;of the starting Y and DX will
                                                ;have the scanline nbr within
                                                ;the segment
        mov     bx,dx                           ;save data in DX
        mul     HugeBitmapFlag                  ;now AX has adder to correct
                                                ;segment containing starting Y
        mov     cx,es                           ;
        add     cx,ax                           ;now CX has the correct segment
        mov     es,cx                           ;now ES:DI points to the correct
                                                ;segment
        mov     ax,bx                           ;now AX has starting scanline
                                                ;within correct segment
;
MPLDraw:
        mul     BytesPerLine                    ;now AX has offset of line start
                                                ;from start of segment
        add     di,ax                           ;now ES:DI points to line
                                                ;containing the first point
        cmp     DstColourFormat,1               ;is this a mono bitmap?
        jne     MPLDispatch_4                   ;nope, try 4 bits per pixel
        cCall   MonoMemoryLineDraw              ;
        jmp     short MPLEndLoop                ;
;
MPLDispatch_4:
        cmp     DstColourFormat,4               ;is this a 4 plane bitmap?
        jne     MPLDispatch_8                   ;nope
        call    ColourMemoryLineDraw_4  ;
        jmp     short MPLEndLoop                ;
;
MPLDispatch_8:
        call    ColourMemoryLineDraw_8  ;
;
public  MPLEndLoop
MPLEndLoop:
        pop     si                              ;restore pointer to next line
        pop     es                              ;restore pointer to start of
        pop     di                              ;BITMAP data structure
                                                ;
        pop     cx                              ;restore save loop counter
        dec     cx                              ;perform a loop maneuver
        jz      MPLExit                         ;
        jmp     MPLLoop                         ;go loop for next line
;
public  MPLExit
MPLExit:
if      debug_asym
        push    ax
        mov     ah,0eh
        mov     al,46
        int     10h
        pop     ax
endif
cEnd
;
;
if      FIX_FOR_DMT
CMLDRop2_8              label   near
        dw      4 dup(0)
endif
;
;
cProc           ColourMemoryLineDraw_8,<NEAR,PUBLIC>
;
cBegin          <nogen>
;
;Entry:
;       ES:DI points at the first point in this line.
;       X1, X2, Y1, Y2, and LineError are initialised for this line.
;       Our Pen & Background colours are in their respective variables.
;
;First, calculate delta-X:
;
        mov     cx,1                            ;assume we're going left->right
        mov     bx,X2                           ;get ending X
        sub     bx,X1                           ;now BX has delta-X
        jns     CMLD8SaveDeltaX                 ;delta-X is positive, continue
        neg     bx                              ;negate delta-X
        neg     cx                              ;set this for right->left
;
public  CMLD8SaveDeltaX
CMLD8SaveDeltaX:
        mov     deltaX,bx                       ;save it
;
public  CMLD8CalculateDeltaY
CMLD8CalculateDeltaY:
;
;Since we always move down, our delta-Y must be (Y2 - Y1).
;
        mov     dx,Y2                           ;get ending Y
        sub     dx,Y1                           ;now DX has delta-Y
        mov     deltaY,dx                       ;save it
;
;Now see if the delta-X is 0, inferring a vertical line.  If it is 0, set
;the LineError to -1 (FFFFH).
;
        or      bx,bx                           ;is DeltaX = 0?
        jnz     CMLD8SetupLineLoop              ;nope, continue
        dec     bx                              ;otherwise, set LineError to
                                                ;FFFFH (= -1)
        mov     LineError,bx                    ;
;
CMLD8SetupLineLoop:
        mov     bx,PenStyle                     ;get the rotating pen in BL
                                                ;    and style toggle in BH
public  CMLD8LineLoop
CMLD8LineLoop:
;
;Now we're ready to begin the DDA loop.  We loop until X1 = X2 and Y1 = Y2.
;First, check to see if this Y-coordinate is clipped:
;
ife     do_preclip
        mov     ax,Y1                           ;get our Y-coordinate
        xor     si,si                           ;assume we're clipped
        cmp     ax,word ptr RectPoints+2        ;are we too low?
        jl      CMLD8XLoop                      ;yes, we're clipped
        cmp     ax,word ptr RectPoints+6        ;are we too high?
        jg      CMLD8XLoop                      ;yes, we're clipped
        inc     si                              ;otherwise, we're not clipped
;
endif

public  CMLD8XLoop
CMLD8XLoop:
;

ife     do_preclip
;See if we're clipped in X or Y:
;
        or      si,si                           ;clipped in Y?
        jz      CMLD8XLUpdateDDA                ;yep, skip the draw
        mov     ax,X1                           ;get our point to draw
        cmp     ax,word ptr RectPoints          ;too low?
        jl      CMLD8XLUpdateDDA                ;yep, we're clipped
        cmp     ax,word ptr RectPoints+4        ;too high?
        jg      CMLD8XLUpdateDDA                ;yep, we're clipped
endif
;
;We are to draw the point, get the pen, determine the style mask and do
;the Rop2 operation:
;
        mov     al,byte ptr ForegroundColour    ;assume we're foreground
        mov     ah,es:[di]                      ;get the destination byte
        or      bl,bl                           ;is sign bit set?
        js      CMLD8XDoRop2                    ;yes, go do the Rop2
        mov     al,byte ptr BackgroundColour    ;assume we're opaque
        cmp     BrushPenFlags,2                 ;are we opaque?
        jne     CMLD8XLUpdateDDA                ;nope, skip the draw
;
CMLD8XDoRop2:
if      FIX_FOR_DMT       
        call    CMLDRop2_8                      ;perform the Rop2
else
        call    lRop2
endif
        mov     es:[di],al                      ;plot the point
;
public  CMLD8XLUpdateDDA
CMLD8XLUpdateDDA:
;
;See if we're done:
;
        mov     ax,X1                           ;get X1 for compare
        cmp     ax,X2                           ;is X1 = X2?
        jnz     CMLD8AdjustStyleMask            ;nope, go do another point
        mov     ax,Y1                           ;get Y1 for compare
        cmp     ax,Y2                           ;is X1 = X2 and Y1 = Y2?
        jz      CMLD8Done                       ;yes! we're done drawing!
;
public  CMLD8AdjustStyleMask
CMLD8AdjustStyleMask:
;
;Adjust the style mask.  If the toggle becomes negative, rotate the
;mask:
;
        dec     bh                              ;toggle the style toggle
        jz      CMLD8GetNextPoint               ;don't adjust the mask
        rol     bl,1                            ;oops, adjust the mask
        neg     bh                              ;and reset the toggle
;
public  CMLD8GetNextPoint
CMLD8GetNextPoint:
        mov     ax,LineError                    ;get the line error into AX
        or      ax,ax                           ;set the sign bit
        js      CMLD8NextY                      ;if error is negative, we need
                                                ;to bump the Y-coordinate
;
public  CMLD8NextX
CMLD8NextX:
;
;AX has the LineError.
;
        sub     ax,deltaY                       ;update the line error
        mov     LineError,ax                    ;and save it for next time
        add     X1,cx                           ;bump to next coordinate
        add     di,cx                           ;bump to next coordinate in
                                                ;bitmap
if      exclude_last_point
        mov     ax,X1                           ;get X1 for compare
        cmp     ax,X2                           ;is X1 = X2?
        jnz     draw_more_x                     ;nope, go do another point
        mov     ax,Y1                           ;get Y1 for compare
        cmp     ax,Y2                           ;is X1 = X2 and Y1 = Y2?
        jz      CMLD8Done                       ;yes! we're done drawing!
draw_more_x:
endif

        jmp     CMLD8XLoop                      ;do the next point
;
public  CMLD8NextY
CMLD8NextY:
;
;AX has the LineError.
;
        add     ax,deltaX                       ;update the line error
        mov     LineError,ax                    ;and save it for next time
        inc     Y1                              ;bump the Y
        cmp     HugeBitmapFlag,0                ;have we a huge bitmap?
        je      CMLD8AddLineIncrement           ;nope, continue normally
        mov     ax,Y1                           ;get the Y coordinate
        xor     dx,dx                           ;zero DX for word length divide
        div     ScanlinesPerSegment             ;AX will have the segment nbr
                                                ;of the starting Y and DX will
                                                ;have the scanline nbr within
                                                ;the segment
        push    dx                              ;save the data in DX
        mul     HugeBitmapFlag                  ;now AX has adder to correct
                                                ;segment containing starting Y
        add     ax,StartingBitmapSeg            ;and on the original starting
                                                ;segment of this bitmap
        mov     es,ax                           ;now ES:DI points to the correct
                                                ;segment
        pop     ax                              ;now AX has starting scanline
                                                ;within correct segment
        mul     BytesPerLine                    ;now AX has offset into segment
                                                ;of start of line
        mov     di,ax                           ;now ES:DI points at start of
                                                ;line
        add     di,X1                           ;now ES:DI points at correct
                                                ;byte in line
        jmp     short check_end                 ;go plot the next point
;
public  CMLD8AddLineIncrement
CMLD8AddLineIncrement:
        add     di,BytesPerLine                 ;now ES:DI points to next point
                                                ;to plot
check_end:
if      exclude_last_point
        mov     ax,Y1                           ;get X1 for compare
        cmp     ax,Y2                           ;is X1 = X2?
        jnz     draw_more_y                     ;nope, go do another point
        mov     ax,X1                           ;get Y1 for compare
        cmp     ax,X2                           ;is X1 = X2 and Y1 = Y2?
        jz      CMLD8Done                       ;yes! we're done drawing!
draw_more_y:
endif
        jmp     CMLD8LineLoop                   ;go plot this point
;
public  CMLD8Done
CMLD8Done:
        mov     PenStyle,bx                     ;save the rotating pen
                                                ;   and style toggle
        ret
;
cEnd            <nogen>
;
;
;
if              FIX_FOR_DMT
CMLDRop2_4              label   near
        dw      4 dup(0)
endif
;
;
cProc           ColourMemoryLineDraw_4,<NEAR,PUBLIC>
;
cBegin          <nogen>
;
;Entry:
;       ES:DI points at the first point in this line.
;       X1, X2, Y1, Y2, and LineError are initialised for this line.
;       Our Pen & Background colours are in their respective variables.
;
;First, calculate delta-X:
;
        mov     cx,1                            ;assume we're going left->right
        mov     bx,X2                           ;get ending X
        sub     bx,X1                           ;now BX has delta-X
        jns     CMLDSaveDeltaX                  ;delta-X is positive, continue
        neg     bx                              ;negate delta-X
        dec     cx                              ;set this for right->left
;
public  CMLDSaveDeltaX
CMLDSaveDeltaX:
        mov     deltaX,bx                       ;save it
;
public  CMLDCalculateDeltaY
CMLDCalculateDeltaY:
;
;Since we always move down, our delta-Y must be (Y2 - Y1).
;
        mov     dx,Y2                           ;get ending Y
        sub     dx,Y1                           ;now DX has delta-Y
        mov     deltaY,dx                       ;save it
;
;Now see if the delta-X is 0, inferring a vertical line.  If it is 0, set
;the LineError to -1 (FFFFH).
;
        or      bx,bx                           ;is DeltaX = 0?
        jnz     CMLDSetupLineLoop               ;nope, continue
        dec     bx                              ;otherwise, set LineError to
                                                ;FFFFH (= -1)
        mov     LineError,bx                    ;
;
CMLDSetupLineLoop:
        mov     bx,PenStyle                     ;get the rotating pen in BL
                                                ;    and style toggle in BH
;
public  CMLDLineLoop
CMLDLineLoop:
;
;Now we're ready to begin the DDA loop.  We loop until X1 = X2 and Y1 = Y2.
;First, check to see if this Y-coordinate is clipped:
;
ife     do_preclip
        mov     ax,Y1                           ;get our Y-coordinate
        xor     si,si                           ;assume we're clipped
        cmp     ax,word ptr RectPoints+2        ;are we too low?
        jl      CMLDXLoop                       ;yes, we're clipped
        cmp     ax,word ptr RectPoints+6        ;are we too high?
        jg      CMLDXLoop                       ;yes, we're clipped
        inc     si                              ;otherwise, we're not clipped
endif
;
public  CMLDXLoop
CMLDXLoop:

ife     do_preclip
;
;See if we're clipped in X or Y:
;
        or      si,si                           ;clipped in Y?
        jz      CMLDXLUpdateDDA                 ;yep, skip the draw
        mov     ax,X1                           ;get our point to draw
        cmp     ax,word ptr RectPoints          ;too low?
        jl      CMLDXLUpdateDDA                 ;yep, we're clipped
        cmp     ax,word ptr RectPoints+4        ;too high?
        jg      CMLDXLUpdateDDA                 ;yep, we're clipped
endif
;
;We are to draw the point, get the pen, determine the style mask and do
;the Rop2 operation:
;
        mov     al,byte ptr ForegroundColour    ;assume we're foreground
        mov     ah,es:[di]                      ;get the destination byte
        or      bl,bl                           ;is sign bit set?
        js      CMLD4XDoRop2                    ;yes, go do the Rop2
        mov     al,byte ptr BackgroundColour    ;assume we're opaque
        cmp     BrushPenFlags,2                 ;are we opaque?
        jne     CMLDXLUpdateDDA                 ;nope, skip the draw
;
CMLD4XDoRop2:
if      FIX_FOR_DMT       
        call    CMLDRop2_4                      ;perform the Rop2
else
        call    lRop2
endif
;
;Now mask the correct pixel.  We look at X1 to determine which nibble to
;mask:
;
        mov     ah,byte ptr X1                  ;get X-coordinate of point
        and     ah,01h                          ;is it an even nibble?
        mov     ah,0f0h                         ;(assume an even nibble)
        jz      CMLDXDoMask                     ;it's even, continue
        not     ah                              ;make mask for top nibble
;
public  CMLDXDoMask
CMLDXDoMask:
;
;If we're an even pixel, the nibble mask is now set to F0H in order to protect
;the original high nibble of the byte.  Vice-versa for an odd pixel.
;
        and     es:[di],ah                      ;mask leaving unaffected nibble
        not     ah                              ;now make mask for affected nbl
        and     al,ah                           ;mask the new pixel
        or      es:[di],al                      ;set or clear current bit
;
public  CMLDXLUpdateDDA
CMLDXLUpdateDDA:
;
;See if we're done:
;
        mov     ax,X1                           ;get X1 for compare
        cmp     ax,X2                           ;is X1 = X2?
        jnz     CMLDAdjustStyleMask             ;nope, go do another point
        mov     ax,Y1                           ;get Y1 for compare
        cmp     ax,Y2                           ;is X1 = X2 and Y1 = Y2?
        jz      CMLDDone                        ;yes! we're done drawing!
;
public  CMLDAdjustStyleMask
CMLDAdjustStyleMask:
;
;Adjust the style mask.  If the toggle becomes negative, rotate the
;mask:
;
        dec     bh                              ;toggle the style toggle
        jz      CMLDGetNextPoint                ;don't adjust the mask
        rol     bl,1                            ;oops, adjust the mask
        neg     bh                              ;and reset the toggle
;
public  CMLDGetNextPoint
CMLDGetNextPoint:
        mov     ax,LineError                    ;get the line error into AX
        or      ax,ax                           ;set the sign bit
        js      CMLDNextY                       ;if error is negative, we need
                                                ;to bump the Y-coordinate
;
public  CMLDNextX
CMLDNextX:
;
;AX has the LineError.
;
        sub     ax,deltaY                       ;update the line error
        mov     LineError,ax                    ;and save it for next time
        jcxz    CMLDNextXDec                    ;go do decrementing stuff if
                                                ;CX = 0
;
CMLDNextXInc:
        inc     X1                              ;bump to next X coordinate
        mov     al,byte ptr X1                  ;now, check whether we change
        and     al,01h                          ;the address in bitmap
        jnz     CMLDXLoop                       ;we didn't switch bytes,
                                                ;just continue
        inc     di                              ;otherwise, get another byte
        jmp     CMLDXLoop                       ;and continue
;
;
CMLDNextXDec:
        dec     X1                              ;bump to next X coordinate
        mov     al,byte ptr X1                  ;now, check whether we change
        and     al,01h                          ;the address in bitmap
        jz      CMLDXLoop                       ;we didn't switch bytes,
                                                ;just continue
        dec     di                              ;otherwise, get another byte
        jmp     CMLDXLoop                       ;and continue
;
public  CMLDNextY
CMLDNextY:
;
;AX has the LineError.
;
        add     ax,deltaX                       ;update the line error
        mov     LineError,ax                    ;and save it for next time
        inc     Y1                              ;bump the Y
        cmp     HugeBitmapFlag,0                ;have we a huge bitmap?
        je      CMLDAddLineIncrement            ;nope, continue normally
        mov     ax,Y1                           ;get the Y coordinate
        xor     dx,dx                           ;zero DX for word length divide
        div     ScanlinesPerSegment             ;AX will have the segment nbr
                                                ;of the starting Y and DX will
                                                ;have the scanline nbr within
                                                ;the segment
if      preserve_dir_flag
        push    dx
else
        mov     cx,dx                           ;save the data in DX
endif
        mul     HugeBitmapFlag                  ;now AX has adder to correct
                                                ;segment containing starting Y
        add     ax,StartingBitmapSeg            ;and on the original starting
                                                ;segment of this bitmap
        mov     es,ax                           ;now ES:DI points to the correct
                                                ;segment
if      preserve_dir_flag
        pop     ax
else
        mov     ax,cx                           ;now AX has starting scanline
endif
                                                ;within correct segment
        mul     BytesPerLine                    ;now AX has offset into segment
                                                ;of start of line
        mov     di,ax                           ;now ES:DI points at start of
                                                ;line
        mov     ax,X1                           ;get starting X
        shr     ax,1                            ;there are 2 nibbles per byte
        add     di,ax                           ;now ES:DI points at correct
                                                ;byte in line
        jmp     CMLDLineLoop                    ;go plot the next point
;
public  CMLDAddLineIncrement
CMLDAddLineIncrement:
        add     di,BytesPerLine                 ;now ES:DI points to next point
                                                ;to plot
        jmp     CMLDLineLoop                    ;go plot this point
;
public  CMLDDone
CMLDDone:
        mov     PenStyle,bx                     ;save the rotating pen
                                                ;   and style toggle
        ret                                     
cEnd            <nogen>
;
;
;
cProc           MonoMemoryLineDraw,<NEAR,PUBLIC>
;
cBegin
;
;Entry:
;       ES:DI points at the byte containing the first point in this line.
;       X1, X2, Y1, Y2, and LineError are initialised for this line.
;       Our Pen & Background colours are in their respective variables.
;
;First, calculate delta-X:
;
        xor     cx,cx                           ;assume we're going left->right
        mov     bx,X2                           ;get ending X
        sub     bx,X1                           ;now BX has delta-X
        jns     MMLDSaveDeltaX                  ;delta-X is positive, continue
        neg     bx                              ;negate delta-X
        dec     cx                              ;set this for right->left
;
public  MMLDSaveDeltaX
MMLDSaveDeltaX:
        mov     deltaX,bx                       ;save it
;
public  MMLDCalculateDeltaY
MMLDCalculateDeltaY:
;
;Since we always move down, our delta-Y must be (Y2 - Y1).
;
        mov     dx,Y2                           ;get ending Y
        sub     dx,Y1                           ;now DX has delta-Y
        mov     deltaY,dx                       ;save it
;
;Now see if the delta-X is 0, inferring a vertical line.  If it is 0, set
;the LineError to -1 (FFFFH).
;
        or      bx,bx                           ;is DeltaX = 0?
        jnz     MMLDSetupLineLoop               ;nope, continue
        dec     bx                              ;otherwise, set LineError to
                                                ;FFFFH (= -1)
        mov     LineError,bx                    ;
;
MMLDSetupLineLoop:
        mov     bx,PenStyle                     ;get the rotating pen in BL
                                                ;    and style toggle in BH
;
public  MMLDLineLoop
MMLDLineLoop:
;
;Now we're ready to begin the DDA loop.  We loop until X1 = X2 and Y1 = Y2.
;First, check to see if this Y-coordinate is clipped:
;
ife     do_preclip
        mov     ax,Y1                           ;get our Y-coordinate
        xor     si,si                           ;assume we're clipped
        cmp     ax,word ptr RectPoints+2        ;are we too low?
        jl      MMLDXLoop                       ;yes, we're clipped
        cmp     ax,word ptr RectPoints+6        ;are we too high?
        jg      MMLDXLoop                       ;yes, we're clipped
        inc     si                              ;otherwise, we're not clipped
endif
;
public  MMLDXLoop
MMLDXLoop:
;
;See if we're clipped in X or Y:
;
ife     do_preclip
        or      si,si                           ;clipped in Y?
        jz      MMLDXLUpdateDDA                 ;yep, skip the draw
        mov     ax,X1                           ;get our point to draw
        cmp     ax,word ptr RectPoints          ;too low?
        jl      MMLDXLUpdateDDA                 ;yep, we're clipped
        cmp     ax,word ptr RectPoints+4        ;too high?
        jg      MMLDXLUpdateDDA                 ;yep, we're clipped
endif
;
;We are to draw the point, get the pen, determine the style mask and do
;the Rop2 operation:
;
        mov     al,byte ptr ForegroundColour    ;assume we're foreground
        mov     ah,es:[di]                      ;get the destination byte
        or      bl,bl                           ;is sign bit set?
        js      MMLDXDoRop2                     ;yes, go do the Rop2
        mov     al,byte ptr BackgroundColour    ;assume we're opaque
        cmp     BrushPenFlags,2                 ;are we opaque?
        jne     MMLDXLUpdateDDA                 ;nope, skip the draw
;
MMLDXDoRop2:
        call    lRop2                           ;call the drawmode code
;
;Now mask the correct pixel:
;
        mov     ah,RunningBitMask               ;get the bit mask
        not     ah                              ;make protect mask
        and     es:[di],ah                      ;mask leaving unaffected bits
        not     ah                              ;now make mask for affected bit
        and     al,ah                           ;isolate the proper bit in AL
        or      es:[di],al                      ;set or clear current bit
;
public  MMLDXLUpdateDDA
MMLDXLUpdateDDA:
;
;See if we're done:
;
        mov     ax,X1                           ;get X1 for compare
        cmp     ax,X2                           ;is X1 = X2?
        jnz     MMLDAdjustStyleMask             ;nope, go do another point
        mov     ax,Y1                           ;get Y1 for compare
        cmp     ax,Y2                           ;is X1 = X2 and Y1 = Y2?
        jz      MMLDDone                        ;yes! we're done drawing!
;
public  MMLDAdjustStyleMask
MMLDAdjustStyleMask:
;
;Adjust the style mask.  If the toggle becomes negative, rotate the
;mask:
;
        dec     bh                              ;toggle the style toggle
        jz      MMLDGetNextPoint                ;don't adjust the mask
        rol     bl,1                            ;oops, adjust the mask
        neg     bh                              ;and reset the toggle
;
public  MMLDGetNextPoint
MMLDGetNextPoint:
        mov     ax,LineError                    ;get the line error into AX
        or      ax,ax                           ;set the sign bit
        js      MMLDNextY                       ;if error is negative, we need
                                                ;to bump the Y-coordinate
;
public  MMLDNextX
MMLDNextX:
;
;AX has the LineError.
;
        sub     ax,deltaY                       ;update the line error
        mov     LineError,ax                    ;and save it for next time
        jcxz    MMLDNextXInc                    ;go do incrementing stuff if
                                                ;CX = 0
;
MMLDNextXDec:
        dec     X1                              ;bump to next X coordinate
        shl     RunningBitMask,1                ;shift bit mask to next X
        jnz     MMLDXLoop                       ;if there's still bits left in
                                                ;byte, just continue
        dec     di                              ;otherwise, get another byte
        mov     RunningBitMask,1                ;and start the bitmask over
        jmp     MMLDXLoop                       ;and continue
;
MMLDNextXInc:
        inc     X1                              ;bump to next X coordinate
        shr     RunningBitMask,1                ;shift bit mask to next X
        jnz     MMLDXLoop                       ;if there's still bits left in
                                                ;byte, just continue
        inc     di                              ;otherwise, get another byte
        mov     RunningBitMask,80h              ;and start the bitmask over
        jmp     MMLDXLoop                       ;and continue
;
public  MMLDNextY
MMLDNextY:
;
;AX has the LineError.
;
        add     ax,deltaX                       ;update the line error
        mov     LineError,ax                    ;and save it for next time
        inc     Y1                              ;bump the Y
        cmp     HugeBitmapFlag,0                ;have we a huge bitmap?
        je      MMLDAddLineIncrement            ;nope, continue normally
        push    bx                              ;save style toggle and pen
        mov     ax,Y1                           ;get the Y coordinate
        xor     dx,dx                           ;zero DX for word length divide
        div     ScanlinesPerSegment             ;AX will have the segment nbr
                                                ;of the starting Y and DX will
                                                ;have the scanline nbr within
                                                ;the segment
        mov     bx,dx                           ;save the data in DX
        mul     HugeBitmapFlag                  ;now AX has adder to correct
                                                ;segment containing starting Y
        add     ax,StartingBitmapSeg            ;and on the original starting
                                                ;segment of this bitmap
        mov     es,ax                           ;now ES:DI points to the correct
                                                ;segment
        mov     ax,bx                           ;now AX has starting scanline
                                                ;within correct segment
        mul     BytesPerLine                    ;now AX has offset into segment
                                                ;of start of line
        mov     di,ax                           ;now ES:DI points at start of
                                                ;line
        mov     ax,X1                           ;get X1 for start byte calc
        mov     dx,ax                           ;
        shr     dx,3                            ;get byte offset of starting X
        and     al,07h                          ;get starting X's bit offset
        mov     bx,OFFSET RotatingBitTable
        xlat    cs:RotatingBitTable             ;
        mov     RunningBitMask,al               ;save this bitmask
        add     di,dx                           ;now ES:DI points at the byte
                                                ;offset in line
        pop     bx                              ;restore saved pen and style
                                                ;toggle
        jmp     MMLDLineLoop                    ;go plot the next point
;
public  MMLDAddLineIncrement
MMLDAddLineIncrement:
        add     di,BytesPerLine                 ;now ES:DI points to next point
                                                ;to plot
        jmp     MMLDLineLoop                    ;go plot this point
;
public  MMLDDone
MMLDDone:
        mov     PenStyle,bx                     ;save the rotating pen
                                                ;   and style toggle
cEnd
;
;
subttl          Create A Clipping Rectangle for Memory Draws
page +
cProc           MemoryOutputClip,<NEAR,PUBLIC>
;
cBegin
;
;Entry:
;       DS:SI (and ES:DI) point to the bitmap data structure.
;Exit:
;       A clipping rectangle is defined in the RectPoints array.
;       DS, SI, AX, BX, CX, & DX are wrecked.
;
;First, calculate a clipping rectangle based on the limits of the bitmap.
;
        xor     ax,ax                           ;starting X & Y are 0
        xor     bx,bx                           ;
        mov     cx,[si+2]                       ;this is ending X 
if      make_clip_inclusive
        dec     cx
endif
        mov     dx,[si+4]                       ;
if      make_clip_inclusive
        dec     dx
endif
;
;Now we have a clipping rectangle which is equal to the size of the entire
;bitmap.  Now, intersect it with any passed clipping rectangle:
;
        cmp     seg_lpClipRect,0                ;any passed clipping rect?
        je      MOCSaveClipRect                 ;nope, go save the full bitmap
                                                ;clipping rectangle
        lds     si,lpClipRect                   ;otherwise, get the passed
                                                ;clipping rectangle
        cmp     ax,[si]                         ;minimize starting X
        jge     MOCMinimizeStartingY            ;
        mov     ax,[si]                         ;
;
public  MOCMinimizeStartingY
MOCMinimizeStartingY:
        cmp     bx,[si+2]                       ;
        jge     MOCMinimizeEndingX              ;
        mov     bx,[si+2]                       ;
;
public  MOCMinimizeEndingX
MOCMinimizeEndingX:
        cmp     cx,[si+4]                       ;
if      make_clip_inclusive
        jl      MOCMinimizeEndingY              ;
else
        jle     MOCMinimizeEndingY              ;
endif
        mov     cx,[si+4]                       ;
if      make_clip_inclusive
        dec     cx
endif
;
public  MOCMinimizeEndingY
MOCMinimizeEndingY:
        cmp     dx,[si+6]                       ;
if      make_clip_inclusive
        jl      MOCSaveClipRect                 ;
else
        jle     MOCSaveClipRect                 ;
endif
        mov     dx,[si+6]                       ;
if      make_clip_inclusive
        dec     dx
endif
;
public  MOCSaveClipRect
MOCSaveClipRect:
        mov     word ptr RectPoints,ax          ;
        mov     word ptr RectPoints+2,bx        ;
        mov     word ptr RectPoints+4,cx        ;
        mov     word ptr RectPoints+6,dx        ;
;
MOCValidateClipRect:
        cmp     ax,cx                           ;is there anything to draw in X?
if      make_clip_inclusive
        jg      MOCNoDraw                       ;nope, continue
else
        jge     MOCNoDraw                       ;nope, continue
endif
        cmp     bx,dx                           ;anything to draw in Y?
if      make_clip_inclusive
        jg      MOCNoDraw                       ;nope
else
        jge     MOCNoDraw                       ;nope
endif
        clc                                     ;return good
        jmp     short MOCExit                   ;
;
MOCNoDraw:
        stc                                     ;
;
MOCExit:
cEnd
;
if      do_preclip

CliptoRect      proc    

        xor     al,al
        mov     iflag,al
        mov     ax,X2
        sub     ax,X1
        jne     not_vertical_line

        inc     iflag

not_vertical_line:

        mov     ax,Y2
        sub     ax,Y1
        jne     horizontal_set
        or      iflag,2

horizontal_set:


cohens_loop:
        call    check_visibility
        mov     al,visible
        or      al,al
        jnz     check_invisibility
        jmp     line_is_visible
check_invisibility:
        jns     line_is_partial
        jmp     line_is_invisible
line_is_partial:
        mov     al,sum1
        test    al,0ch
        jz      check_y_clip

;             Y1 += ((Y2-Y1)*(window_edge[al]-X1))/(X2-X1);
;             X1=window_edge[al];

        test    al,8
        jz      use_right_edge
        mov     bx,RectPoints.left
        jmp     short edge_set
use_right_edge:
        mov     bx,RectPoints.right
edge_set:
        mov     si,X1
        mov     X1,bx
        test    iflag,2                 ;is line horizontal ?
        jnz     cohens_loop
        mov     cx,Y1
        mov     ax,Y2
        sub     ax,cx
        sub     bx,si
        imul    bx
        mov     bx,X2
        sub     bx,si
        idiv    bx
        add     cx,ax
        mov     Y1,cx
        jmp     short cohens_loop

check_y_clip:
        test    al,2
        jz      use_bottom_edge
        mov     bx,RectPoints.top
        jmp     short edge_set1
use_bottom_edge:
        mov     bx,RectPoints.bottom
edge_set1:
;             X1 += ((X2-X1)*(window_edge[al]-Y1))/(Y2-Y1);
;             Y1=window_edge[al];

        mov     si,Y1
        mov     Y1,bx
        test    iflag,1
        jnz     cohens_loop
        mov     cx,X1
        mov     ax,X2
        sub     ax,cx
        sub     bx,si
        imul    bx
        mov     bx,Y2
        sub     bx,si
        idiv    bx
        add     cx,ax
        mov     X1,cx
next_i:
        jmp     short cohens_loop

line_is_visible:
        clc
        jmp     short cohen_exit

line_is_invisible:
        stc

cohen_exit:
        ret

CliptoRect      endp
;
check_visibility        proc    near

        mov     ax,X1
        mov     bx,Y1
        call    build_code
        mov     sum1,cl
        mov     ax,X2
        mov     bx,Y2
        call    build_code
        mov     sum2,cl
        or      cl,sum1
        jnz     check_invisible
        mov     visible,0
        ret
check_invisible:
        mov     cl,sum1
        test    cl,sum2
        jz      is_partial
        mov     visible,0ffh
        ret
is_partial:
        mov     visible,1
        or      cl,cl
        jnz     p1_ok
        mov     ax,X1
        mov     bx,X2
        mov     X2,ax
        mov     X1,bx
        mov     ax,Y1
        mov     bx,Y2
        mov     Y2,ax
        mov     Y1,bx
        mov     al,sum1
        mov     ah,sum2
        mov     sum1,ah
        mov     sum2,al
p1_ok:
        ret
check_visibility        endp


build_code      proc    near

        xor     cl,cl
        cmp     ax,RectPoints.left
        jge     left_checked
        or      cl,8
left_checked:
        cmp     ax,RectPoints.right
        jle     right_checked
        or      cl,4
right_checked:
        cmp     bx,RectPoints.top
        jge     top_checked
        or      cl,2
top_checked:
        cmp     bx,RectPoints.bottom
        jle     bottom_checked
        or      cl,1
bottom_checked:
        ret
build_code      endp
   
endif             
;
sEnd            Code
end
