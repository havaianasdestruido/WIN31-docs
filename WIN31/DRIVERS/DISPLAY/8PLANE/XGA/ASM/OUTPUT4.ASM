page            ,132
TITLE  Lines into memory bitmaps on the Expressway Windows3.0 driver
SUBTTL IBM Confidential

;/***************************************************************************
;/*    This code is based almost entirely on the code written by Mark Taylor
;/* to handle polylines and scanlines drawn into main memory.
;/***************************************************************************
;/*
;/***************************************************************************
;/* Module Name:
;/*     Output4.Asm
;/* Description:
;/*     This file contains the code to handle polylines which are
;/*     drawn into either 4 or 1bpp PC bitmaps
;/* Entry Points:
;/*     MemoryPolyline4
;/* Publics:
;/*  ?
;/* Externals:
;/*  ?
;/* Local Routines:
;/*     None
;/* Programmer:
;/*     Michael Coleman  PP Display Adapter Programming ( MCOLEMAN @ WINVMD )
;/* Date:
;/*     15th Feb 1990
;/* Change Activity:
;/*
;/*    <01>  MJC  26/03/90    Added compression of pens going into mono bitmaps
;/*    <02>  MJC  27/03/90    Cope with negative X and Y coords
;/*    <03>  MJC  28/03/90    Bodge to fix segment problems pending proper fix
;/*                           from Mark
;/*    <04>  MJC  29/03/90    Get out if not passed a pen
;/*    <05>  MJC  10/04/90    Integrate latest changes from Mark Taylor to
;/*                           prevent protection violations
;/*    <06>  MJC  10/04/90    Set data segment access via FS
;/*  <P052>  PRH  17/05/90    Move pen expansion to ColourMemoryLineDraw so
;/*                           that mono compression will work properly.
;/*  <P139>  MJC  10/07/90    Compression of pens into mono bitmaps altered
;/*                           to fit in with text.
;/*  <P154>  RJN  20/07/90    Fix for Pagemaker hang found in W2 System test
;/*
;/***************************************************************************

.286

.xlist
include cmacros.inc
include xgdidefs.inc
include xequ.inc
include xdata.inc                       ;<06>
.list

MEMBITSPIXEL    equ  4

createSeg   _DFOUR, DynamicFour, word, public, CODE
sBegin      DynamicFour

assumes cs, DynamicFour
assumes ds, nothing

subttl          External Definitions
page +

.386

subttl          Code for Memory Polyline support
page +
cProc           OutputStackDummy,<FAR>

.xlist
include         OUTPUT.INC                      ;contains stack definitions
include         XMAC.INC
include         OUTTABLE.INC
.list

cBegin          <nogen>

cEnd            <nogen>

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*     MemoryPolyline4
;/* Routine Type:
;/*     Public
;/* Purpose:
;/*     To draw polylines into 4bpp memory bitmaps
;/*
;/* Variables:
;/*
;/* Stack Variables:
;/*
;/* Assumptions:
;/*
;/*----------------------------------------------------------------------
cProc   MemoryPolyline4,<FAR,PUBLIC>

;localB        sAdjustY                  ;<03>

cBegin  <nogen>                         ;Both parameters and local vars have
                                        ;already been allowed for on the stack

;Microsoft claim that this routine is rarely used
;and hence do not special case horizontal or vertical lines.  An application
;called "Calculator" is claimed to be the only application that uses mono
;memory polylines.

        mov     ax, seg BitsPixel       ;<06> FS points to data segment
        mov     fs, ax                  ;<06>
        mov     ds, ax                  ;<P154>
        cmp     seg_lpPPen, 0           ;<04>Have we been passed a pen ?
        je      MPLExit                 ;<04>If not then get out now.
        les     di,lpPPen               ;first, get our pen
        mov     ax,es:[di]
        or      al,al                   ;is it a solid pen?
        jz      short MPLSavePenColour  ;yes, continue
        jmp     MPLExit                 ;no, get out now
                                        ;
MPLSavePenColour:
                                        ;
        mov     PenColour,ah            ;<P052> save pen colour
        les     di,lpDrawMode           ;get pointer to DrawMode
;       mov     bl, byte ptr es:[di].bkColor ;<P139><01> get background colour
;       mov     sBgColour, bl           ;<P139><01>save incase need to compress
        mov     bx,es:[di+0]            ;get Rop2
        dec     bx                      ;make it offset from 0
        shl     bx,1                    ;and make it a word offset
                                        ;into DRAWMODE table
        add     bx,DynamicFourOFFSET DrawModeTbl ;add on base of table
        mov     ax,cs:[bx]              ;now AX has offset of raster
                                        ;op drawing code
        mov     sRop2,ax                ;and save it
        les     di,lpDstDev             ;make ES:DI point at destination
        mov     al, es:[di].bmBitsPixel ;Get bpp of destination
        mov     ColourFormat, al        ;
                                        ;
        cmp     ColourFormat, MEMBITSPIXEL;<P139>If at 4bpp then don't compress
        je      short MPLNoCompress     ;<P139>
        mov     al, PenColour           ;<P139>Get the pen index
        and     al, 0fh                 ;<P139>Mask as index in range 0 - 15
        or      al,al                   ;<P139>Is the pen Black? ( index 0 )
        jz      short MPLDoubleUp       ;<P139>yes, so don't need to compress
        cmp     al, 0fh                 ;<P139>Is the pen White? ( index 0F )
        je      short MPLDoubleUp       ;<P139>Yes so no need to compress
                                        ;
;<P139> We must now map our index to black or white using the algorithm from the
;<P139> DDK 'RGB - Logical Color Specification'. The weighted average of the
;<P139> RGB corresponding to the passed index is computed.
;<P139> (Average = ((5*G + 3*R + B) + 4) / 8). If the average is > 128 then
;<P139> the index is returned as FF, otherwise it is returned as 00.
                                        ;
        push    fs                      ;<P139>
        pop     ds                      ;<P139>Get access to our Data Segment
        xor     ah, ah                  ;<P139>Convert byte index to word
        mov     bx, DataOFFSET Palette  ;<P139>get base of system palette
        add     bx, ax                  ;<P139>there are three bytes per entry
        add     bx, ax                  ;<P139>
        add     bx, ax                  ;<P139>entry = [(3 * index) + base]
        mov     ax, [bx]                ;<P139>AL = Red, AH = Green
        movzx   dx, [bx+2]              ;<P139>DX = 16-bit Blue
                                        ;<P139>
        movzx   bx, ah                  ;<P139>BX = 16-bit Green
                                        ;<P139>
        add     dx, bx                  ;<P139>DX = G + B
        shl     bx, 2                   ;<P139>BX = 4*G
        add     dx, bx                  ;<P139>DX = 5*G + B
                                        ;<P139>
        xor     ah, ah                  ;<P139>AX = 16-bit Red
        add     dx, ax                  ;<P139>
        add     dx, ax                  ;<P139>
        add     dx, ax                  ;<P139>DX = 5*G + 3*R + B
                                        ;<P139>
        add     dx, 4                   ;<P139>
        shr     dx, 3                   ;<P139>DX = ((5*G + 3*R + B) + 4) >> 3
                                        ;<P139>
        xor     al, al                  ;<P139>Set return index to zero
        cmp     dx, 128                 ;<P139>Is the weighted average < 128?
        jb      short MPLPenCompressed  ;<P139>yes, leave index at 00 (Black)
        not     al                      ;<P139>else set index to FF (White)
                                        ;
MPLPenCompressed:                       ;<P139>
                                        ;
        mov     PenColour, al           ;<P139>Save compressed pen index
        jmp     short MPLNoCompress     ;<P139>Go and draw line
                                        ;<P139>
MPLDoubleUp:                            ;<P139>
                                        ;<P139>As we are at 4bpp we need to
        mov     ah, al                  ;<P139>double up the colour index into
        shl     al, 4                   ;<P139>the top nibble. Note that at this
        or      al, ah                  ;<P139>stage al = masked colour index
        mov     PenColour, al           ;<P139>
                                        ;<P139>
MPLNoCompress:                          ;<P139>
                                        ;
        cCall   MemoryOutputClip        ;create a clipping rectangle
        mov     ax,es:[di].bmSegmentIndex ;get huge bitmap flag
        mov     HugeBitmapFlag,ax
        mov     ax,es:[di].bmScanSegment  ;get nbr of lines per segment
        mov     ScanlinesPerSegment,ax
        mov     ax,es:[di].bmWidthBytes   ;get nbr of bytes per line
        mov     BytesPerLine,ax
        lds     si,lpPoints             ;DS:SI points at our point array
        mov     cx,Count                ;make CX a point loop counter
        dec     cx                      ;but correct for extra point
                                        ;(since points are connected)
MPLLoop:

;At this point, DS:SI points at the next polyline to do.
;CX contains our loop counter.
;We always want to assure that we draw in terms of increasing Y.  Thus, check
;the coordinates and switch 'em if necesary so that Y1 <= Y2

        push    cx                      ;save line loop counter
        push    di                      ;save the pointer to BITMAP
        push    es
;        mov     sAdjustY, FALSE         ;<03>
        mov     DrawLastPel,0           ;initialise the last-pel-null flag
        les     di,es:[di+10]           ;get pointer to bitmap bits into ES:DI
        mov     StartingBitmapSeg,es    ;save the starting segment
        mov     SegmentToUse, es        ;<05>save the segment we will use
        lodsw                           ;get starting X-coordinate in DX
        mov     dx,ax
        lodsw                           ;get starting Y-coordinate in CX
        mov     cx,ax
        mov     bx,[si]                 ;get ending X-coordinate in BX
        mov     ax,[si+2]               ;get ending Y-coordinate in AX
        cmp     cx,ax                   ;is starting-Y <= ending-Y?
        jle     short MPLSaveCoordinates;yes, go save the coordinates
        xchg    cx,ax                   ;otherwise, exchange the
        xchg    dx,bx                   ;X & Y coordinates
        mov     DrawLastPel,1           ;invert the last-pel-null flag

MPLSaveCoordinates:
                                        ;
        cmp     cx, word ptr sRectPoints+6 ;<05>IF start Y >= scissor bottom
        jge     short MPLEndLoop        ;<05>   Ignore this line segment

        mov     X1,dx                   ;save starting X
        mov     X2,bx                   ;save ending X
        mov     Y1,cx                   ;save starting Y
        mov     Y2,ax                   ;save ending Y

        cmp     ColourFormat, MEMBITSPIXEL ;4 or 1 bpp ?
        je      short MPLDoFourBPPStuff ;If 4bpp go do 4bpp calcs
                                        ;
        mov     ax,dx                   ;copy starting X into AX
        sar     dx,3                    ;<02>get byte offset of starting X
        and     al,07h                  ;get starting X's bit offset
        mov     bx,DynamicFourOFFSET rot_bit_tbl1 ;get the actual bit mask for
        xlat    cs:rot_bit_tbl1         ;the starting X into AL
        mov     RunningBitMask,al       ;save this bitmask
                                        ;
        jmp     short MPLSaveStartingByteOffset
                                        ;
MPLDoFourBPPStuff:
        mov     NibbleMask, 0f0h
        sar     dx, 1                   ;<02>
        jnc     short MPLSaveStartingByteOffset
        not     NibbleMask

MPLSaveStartingByteOffset:
        add     di,dx                   ;now ES:DI points at the byte
                                        ;offset in line

;At this point, CX has Y1.  Calculate the segment that Y1 is in:

        mov     OutlinePlane, 0         ;assume we're clipped
        mov     ax, sRectPoints[2]      ;AX: combined clip-rect.top
        cmp     cx, ax                  ;is the starting Y above the top
        jl      short MPLWeAreClipped   ;yes, all regs. and vars are okay
        inc     OutlinePlane            ;indicate no clipping needed
MPLWeAreClipped:
        mov     ax,cx                   ;<02>get starting-Y into AX
        cmp     HugeBitmapFlag,0        ;is this a huge bitmap?
        je      short MPLDraw           ;nope, just continue

MPLHugeBitmap:
        xor     dx,dx                   ;zero DX for word length divide
        div     ScanlinesPerSegment     ;AX will have the segment nbr
                                        ;of the starting Y and DX will
                                        ;have the scanline nbr within
                                        ;the segment
        mov     bx, dx                  ;save data in DX
        mul     HugeBitmapFlag          ;now AX has adder to correct
                                        ;segment containing starting Y
        mov     cx,es
        add     cx,ax                   ;now CX has the correct segment
        mov     SegmentToUse, cx        ;<05>now [SegmentToUse]:DI points to the
                                        ;<05>correct segment
        mov     ax, bx                  ;now AX has starting scanline
                                        ;within correct segment
MPLDraw:
        mul     BytesPerLine            ;now AX has offset of line start
                                        ;from start of segment
        add     di,ax                   ;now ES:DI points to line
                                        ;containing the first point
        cmp     ColourFormat, MEMBITSPIXEL ;4 or 1 bpp ?
        je      short MPLDrawColourLine ;If 4bpp go do colour line
                                        ;
        cCall   MonoMemoryLineDraw      ;If 1bpp go do mono line
        jmp     short MPLEndLoop        ;
                                        ;
MPLDrawColourLine:
                                        ;
        cCall   ColourMemoryLineDraw    ;go draw the line
                                        ;
MPLEndLoop:
        pop     es                      ;restore pointer to start of
        pop     di                      ;BITMAP data structure
        pop     cx                      ;restore save loop counter
        dec     cx                      ;
        jnz     MPLLoop                 ;go loop for next line
public MPLExit
MPLExit:
        retf
cEnd    <nogen>
;
;-------------------------------------------------------------------------
;               Adjust Y Pointer By One Line (4 or 1 bpp)
;-------------------------------------------------------------------------
;
;This routine makes the Colour Memory Polylines routine much more
;readable. It adjusts the pointer into the bitmap by one line in
;the positive direction. If the bitmap is 'huge', the new pointer
;is only calculated if the current coordinate is greater than the
;top scissor boundary. This simple test saves some time when a
;large amount of a line is above the scissor region.
;
; On entry:     X1,Y1   Current position in bitmap
;<05>               [SegmentToUse]:di   Current pointer (for <64K bitmaps)
;
;<05> On exit:      [SegmentToUse]:di   Points to X1,Y1 in bitmap
;
AdjustY4Pointer proc near

        cmp     HugeBitmapFlag,0        ;have we a huge bitmap?
        je      short AYP4AddLineIncrement  ;nope, continue normally
        cmp     OutlinePlane,0          ;are we clipped off?
        jne     short AYP4LineNotClipped;nope
        mov     ax,sRectPoints[2]
        cmp     Y1,ax                   ;are we going to get out of the clip
        jl      short AYP4DontUpdateFlag;region?
        inc     OutlinePlane            ;yes!
        jmp     short AYP4LineNotClipped;<05>
AYP4DontUpdateFlag:
        ret                             ;we don't need to update any ptrs
AYP4LineNotClipped:
        mov     ax,Y1                   ;get the Y coordinate
        xor     dx,dx                   ;zero DX for word length divide
        div     ScanlinesPerSegment     ;AX will have the segment nbr
                                        ;of the starting Y and DX will
                                        ;have the scanline nbr within
                                        ;the segment
        mov     di,dx                   ;save the data in DX
        mul     HugeBitmapFlag          ;now AX has adder to correct
                                        ;segment containing starting Y
        add     ax,StartingBitmapSeg    ;and on the original starting
                                        ;segment of this bitmap
        mov     SegmentToUse, ax        ;<05>now [SegmentToUse]:DI points to the
                                        ;<05>correct segment
        mov     ax,di                   ;now AX has starting scanline
                                        ;within correct segment
        mul     BytesPerLine            ;now AX has offset into segment
                                        ;of start of line
        mov     di,ax                   ;now ES:DI points at start of line
        mov     ax,X1                   ;get current x coordinate
                                        ;
        cmp     ColourFormat, MEMBITSPIXEL ;4 or 1 bpp ?
        jne     short AYP4OneBitPerPixel;If 1bpp go do 1bpp calculations
        sar     ax,1                    ;<02>convert to byte offset
        add     di,ax                   ;now ES:DI points at correct
                                        ;byte in line.
        jmp     short AYP4PlotNextPoint ;
                                        ;
AYP4OneBitPerPixel:
                                        ;Do 1bpp calcs
        mov     dx,ax                   ;
        sar     dx,3                    ;<02>get byte offset of starting X
        and     al,07h                  ;get starting X's bit offset
        mov     bx,DynamicFourOFFSET rot_bit_tbl1 ;get the actual bit mask for
        xlat    cs:rot_bit_tbl1          ;the starting X into AL
        mov     RunningBitMask,al       ;save this bitmask
        add     di,dx                   ;now ES:DI points at the byte
                                        ;offset in line
AYP4PlotNextPoint:
                                        ;
        ret                             ;go plot the next point
                                        ;
AYP4AddLineIncrement:
                                        ;
        add     di,BytesPerLine         ;now ES:DI points to next point to plot
        ret                             ;go plot this point

AdjustY4Pointer endp
;
;-------------------------------------------------------------------------
;               Colour Memory Polyline Draws
;-------------------------------------------------------------------------
;
; This line drawing routine is a straightforward implementation of
; Bresenhams algorithm. It draws 'simple DDA' lines, whereby one of
; the two axes is always incremented and the other may be incremented,
; depending on the error term calculated. Lines are drawn with the
; last pel null. All lines are drawn from top to bottom, which means
; that some lines are drawn first pel null. Scissoring is simplistic,
; using only a couple of tricks to save processing time and to exit
; early. Only solid, one pel wide lines are catered for.
;
;Entry:
;<05>   [SegmentToUse]:DI points at the first point in this line.
;       X1, X2, Y1, Y2, and LineError are initialised for this line.
;       Our Pen & Background colours are in their respective variables.
;
cProc           ColourMemoryLineDraw,<NEAR>

cBegin

;First, calculate delta-X:

        mov     X_Step,1                ;assume we're going left->right
        mov     bx,X2                   ;get ending X
        sub     bx,X1                   ;now BX has delta-X
        jns     short CMLDCalcdDeltaX   ;delta-X is positive, continue
        neg     bx                      ;negate delta-X
        mov     X_Step,-1               ;set this for right->left

CMLDCalcdDeltaX:

;Since we always move down, our delta-Y must be (Y2 - Y1).

        mov     dx,Y2                   ;get ending Y
        sub     dx,Y1                   ;now DX has delta-Y

;MCT
;First check to make sure that there are at least two points
;in the line. If both deltas are zero, the length of the line
;is one pel. Since we are using a last-pel-null algorithm,
;the single pel is the last and therefore null. Exit from routine.

        mov     ax,dx
        or      ax,bx                   ;check for both deltas = 0
        jnz     short CMLDCarryOn
        jmp     CMLDDone                ;IF line length = 1, EXIT this routine
CMLDCarryOn:

;We now check to see which direction is the major and
;calculate the increments and the error term start value
;accordingly.

        mov     X_major,0               ;clear X-major flag
        cmp     dx,bx                   ;check for deltaY < deltaX
        jge     short CMLDCalculateTerms;IF deltaY < deltaX THEN
        inc     X_major                 ;   set X-major flag
        xchg    dx,bx                   ;   swap deltas so that increment calculations
                                        ;   are correct
CMLDCalculateTerms:                     ;ENDIF

;The increments and error term start value for an Y-major line
;are as follows (for X-major, swap dY and dX):
; Incr1 = 2*dX
; Incr2 = 2*dX - 2*dY
; ErrorStart = 2*dX - dY
; Number of points in major direction = dY

                                        ;(assuming bx=dX, dx=dY)
        shl     bx,1                    ;
        mov     Incr1,bx                ;Incr1 = 2*dX
        sub     bx,dx                   ;
        mov     ErrorTerm,bx            ;ErrorTermStart = 2*dX - dY
        sub     bx,dx                   ;
        mov     Incr2,bx                ;Incr2 = 2*dX - 2*dY
        mov     cx,dx                   ;Line length = dY

        mov     bh, NibbleMask
        mov     ax,DrawLastPel
        add     cx,ax                   ;If line was reversed, include last pel
        cmp     ax,1                    ;and don't draw the first one
        je      short CMLDXLUpdateDDA   ;
;MCT END

CMLDLineLoop:                           ;REPEAT

;Now we're ready to begin the DDA loop.  We loop for each pel in the line.
;See if we're clipped in X or Y:

        mov     ax,Y1                   ;   get our Y-coordinate
        cmp     ax,word ptr sRectPoints+2;   are we too low?
        jl      short CMLDXLUpdateDDA   ;   yes, we're clipped
        cmp     ax,word ptr sRectPoints+6;   are we too high?
        jl      short CMLDContinue
        jmp     CMLDDone                ;   yep, we're clipped

CMLDContinue:
        mov     ax,X1                   ;   get our point to draw
        sub     ax,word ptr sRectPoints  ;   too left?
        jge     short CMLDCheckRight    ;   yes, can we exit though?
        and     ax,X_Step               ;   are we stepping to left
        jns     short CMLDXLUpdateDDA   ;   no, may enter draw area, continue
        jmp     CMLDDone                ;   yes, get out!
CMLDCheckRight:                         ;
        mov     ax,X1                   ;   get current X again
        sub     ax,word ptr sRectPoints+4;   too right?
        jl      short CMLDDrawPoint     ;   no, draw point
        or      ax,X_Step               ;   are we stepping left
        js      short CMLDXLUpdateDDA   ;   yep, we're clipped
        jmp     CMLDDone                ;   no, we can exit!
CMLDDrawPoint:

;We are to draw the point, get the pen and do the Rop2 operation:

        mov     es,SegmentToUse         ;<05>   load up segment register
        mov     al,PenColour            ;<P052>   get our pen colour
        and     al, 0fh                 ;<P052>(because we are working at 4bpp
        mov     ah, al                  ;<P052> we need to duplicate the low 4
        shl     al, 4                   ;<P052> bits in the upper half of the
        or      al, ah                  ;<P052> colour byte)
        mov     ah,es:[di]              ;   get the destination byte
        mov     dx, ax                  ;   save for after operation

;Now, treat the pen with the Rop2 value:

        call    sRop2                   ;   AL will have the Rop2 treated
                                        ;   pixel upon return
        and     al, bh                  ;   mask out the treated pixel and
        not     bh                      ;   the saved other pixel and
        and     dh, bh                  ;   combine the two
        or      al, dh                  ;
        mov     es:[di],al              ;   plot the point
        not     bh                      ;   restore nibble mask to original

CMLDXLUpdateDDA:
;MCT
        mov     al,X_major              ;   get X-major flag
        and     al,al
        jz      short CMLDYmajorLine    ;   IF X-major line THEN
        mov     ax,X_Step               ;      get step direction
        add     X1,ax                   ;      bump x to next coordinate
        not     bh                      ;      invert NibbleMask
        or      ah,ah                   ;      get step direction
        jns     short CMLD1IncrX        ;      IF right-to-left THEN
        or      bh,bh                   ;         check new nibble mask
        js      short CMLD1XIncd        ;         IF masking lower nibble THEN
        dec     di                      ;            bump pointer down 1
        jmp     short CMLD1XIncd        ;         ENDIF
CMLD1IncrX:                             ;      ELSE left-to-right
        or      bh,bh                   ;         check new nibble mask
        jns     short CMLD1XIncd        ;         IF masking upper nibble THEN
        inc     di                      ;            bump to next coordinate
CMLD1XIncd:                             ;         ENDIF
                                        ;      ENDIF
        mov     ax,ErrorTerm            ;      get last error term
        cmp     ax,0                    ;      and compare with 0
        jle     short CMLD1NoYInc       ;      IF error term > 0 THEN
        add     ax,Incr2                ;         ET = ET + (2*dY - 2*dX)
        mov     ErrorTerm,ax            ;         save new error term
        inc     Y1                      ;         increment y coordinate
;        mov     sAdjustY, TRUE          ;<03>
        call    AdjustY4Pointer         ;         adjust y by 1 line
        jmp     short CMLDCheck4Last    ;
CMLD1NoYInc:                            ;      ELSE
        add     ax,Incr1                ;         ET = ET + 2*dY
        mov     ErrorTerm,ax            ;         save new error term
        jmp     short CMLDCheck4Last    ;      ENDIF
                                        ;
CMLDYmajorLine:                         ;   ELSE (Y-major line)
        mov     ax,ErrorTerm            ;      get last error term
        cmp     ax,0                    ;      and compare with 0
        jle     short CMLD2NoYInc       ;      IF error term > 0 THEN
        add     ax,Incr2                ;         ET = ET + (2*dY - 2*dX)
        mov     ErrorTerm,ax            ;         save new error term
        mov     ax,X_Step               ;         get step direction
        add     X1,ax                   ;         bump x to next coordinate
        not     bh                      ;         invert NibbleMask
        or      ah,ah                   ;         get step direction
        jns     short CMLD2IncrX        ;         IF right-to-left THEN
        or      bh,bh                   ;            check new nibble mask
        js      short CMLD2XIncd        ;            IF masks lower nibble THEN
        dec     di                      ;               bump pointer down 1
        jmp     short CMLD2XIncd        ;            ENDIF
CMLD2IncrX:                             ;         ELSE left-to-right
        or      bh,bh                   ;            check new nibble mask
        jns     short CMLD2XIncd        ;            IF masks upper nibble THEN
        inc     di                      ;               bump to next coordinate
CMLD2XIncd:                             ;            ENDIF
        jmp     short CMLDUpdateY       ;         ENDIF
CMLD2NoYInc:                            ;      ELSE
        add     ax,Incr1                ;         ET = ET + 2*dY
        mov     ErrorTerm,ax            ;         save new error term
CMLDUpdateY:                            ;      ENDIF
        inc     Y1                      ;      increment y coordinate
;        mov     sAdjustY, TRUE          ;<03>
        call    AdjustY4Pointer         ;      adjust y by 1 line
                                        ;   ENDIF
CMLDCheck4Last:                         ;
        loop    CMLDLongJump            ;UNTIL all points drawn
        jmp     short CMLDDone
CMLDLongJump:
;        cmp     sAdjustY, TRUE          ;<03>
;        jne     short CMLDDontUpdateY   ;<03>
;        mov     sAdjustY, FALSE         ;<03>
;        call    AdjustY4Pointer         ;<03>
;CMLDDontUpdateY:                        ;<03>
        jmp     CMLDLineLoop

CMLDDone:
cEnd
;
;               Monochome Memory Polyline Draws
;
cProc           MonoMemoryLineDraw,<NEAR>

cBegin
;
;<05>-------------------------------------------------------------------------
;<05>               Mono Memory Polyline Draws
;<05>-------------------------------------------------------------------------
;<05>
;<05> This line drawing routine is a straightforward implementation of
;<05> Bresenhams algorithm. It draws 'simple DDA' lines, whereby one of
;<05> the two axes is always incremented and the other may be incremented,
;<05> depending on the error term calculated. Lines are drawn with the
;<05> last pel null. All lines are drawn from top to bottom, which means
;<05> that some lines are drawn first pel null. Scissoring is simplistic,
;<05> using only a couple of tricks to save processing time and to exit
;<05> early. Only solid, one pel wide lines are catered for.
;<05>
;<05>Entry:
;<05>       [SegmentToUse]:DI points at the first point in this line.
;<05>       X1, X2, Y1, Y2, and LineError are initialised for this line.
;<05>       Our Pen & Background colours are in their respective variables.
;<05>
;
;<P139>                                 ;<01>As we are going into a mono bitmap
;<P139> mov     ah, PenColour           ;<01>we must compress the pen colour
;<P139> mov     al, sBgColour           ;<01>wrt the current background colour
;<P139> mov     PenColour, 0            ;<01>Initially assume <> background
;<P139> cmp     ah, al                  ;<01>
;<P139> jne     short MMLdPenCompressed ;<01>IF <> current bg set to 0
;<P139> mov     PenColour, 0FFh         ;<01>ELSE set to all one's
;<P139>                                 ;<01>
;<P139>MMLdPenCompressed:
                                        ;Now, calculate delta-X:
                                        ;
        xor     cx,cx                   ;assume we're going left->right
        mov     bx,X2                   ;get ending X
        sub     bx,X1                   ;now BX has delta-X
        jns     short MMLDCalcdDeltaX   ;delta-X is positive, continue
        neg     bx                      ;negate delta-X
        dec     cx                      ;set this for right->left

MMLDCalcdDeltaX:
        mov     X_Step,cx               ;save x step direction

;Since we always move down, our delta-Y must be (Y2 - Y1).

        mov     dx,Y2                   ;get ending Y
        sub     dx,Y1                   ;now DX has delta-Y

;MCT
;First check to make sure that there are at least two points
;in the line. If both deltas are zero, the length of the line
;is one pel. Since we are using a last-pel-null algorithm,
;the single pel is the last and therefore null. Exit from routine.

        mov     ax,dx
        or      ax,bx                   ;check for both deltas = 0
        jnz     short MMLDContinue
        jmp     MMLDDone                ;IF line length = 1, EXIT this routine
MMLDContinue:

;We now check to see which direction is the major and
;calculate the increments and the error term start value
;accordingly.

        mov     X_major,0               ;clear X-major flag
        cmp     dx,bx                   ;check for deltaY < deltaX
        jge     short MMLDCalculateTerms;IF deltaY < deltaX THEN
        inc     X_major                 ;   set X-major flag
        xchg    dx,bx                   ;   swap deltas so that increment calculations
                                        ;   are correct
MMLDCalculateTerms:                     ;ENDIF

;The increments and error term start value for an Y-major line
;are as follows (for X-major, swap dY and dX):
; Incr1 = 2*dX
; Incr2 = 2*dX - 2*dY
; ErrorStart = 2*dX - dY
; Number of points in major direction = dY

                                        ;(assuming bx=dX, dx=dY)
        shl     bx,1                    ;
        mov     Incr1,bx                ;Incr1 = 2*dX
        sub     bx,dx                   ;
        mov     ErrorTerm,bx            ;ErrorTermStart = 2*dX - dY
        sub     bx,dx                   ;
        mov     Incr2,bx                ;Incr2 = 2*dX - 2*dY
        mov     cx,dx                   ;Line length = dY

        mov     ax,DrawLastPel
        add     cx,ax                   ;If line was reversed, include last pel
        cmp     ax,1                    ;and don't draw the first one
        je      short MMLDXLUpdateDDA   ;
;MCT END

MMLDLineLoop:                           ;REPEAT

;Now we're ready to begin the DDA loop.  We loop until X1 = X2 and Y1 = Y2.
;First, check to see if this Y-coordinate is clipped:

        mov     ax,Y1                   ;   get our Y-coordinate
        cmp     ax,word ptr sRectPoints+2;   are we too low?
        jl      short MMLDXLUpdateDDA   ;   yes, we're clipped
        cmp     ax,word ptr sRectPoints+6;   are we too high?
        jl      short MMLDClipX1        ;
        jmp     MMLDDone                ;   yep, we're clipped

MMLDClipX1:
        mov     ax,X1                   ;   get our point to draw
        sub     ax,word ptr sRectPoints  ;   too left?
        jge     short MMLDCheckRight    ;   yes, can we exit though?
        and     ax,X_Step               ;   are we stepping to left
        jns     short MMLDXLUpdateDDA   ;   no, may enter draw area, continue
        jmp     MMLDDone                ;   yes, get out!
MMLDCheckRight:                         ;
        mov     ax,X1                   ;   get current X again
        sub     ax,word ptr sRectPoints+4;   too right?
        jl      short MMLDDrawPoint     ;   no, draw point
        or      ax,X_Step               ;   are we stepping left
        js      short MMLDXLUpdateDDA   ;   yep, we're clipped
        jmp     MMLDDone                ;   no, we can exit!
MMLDDrawPoint:

;We are to draw the point, get the pen and do the Rop2 operation:

        mov     es,SegmentToUse         ;<05>   load up segment register
        mov     al,PenColour            ;   get our pen colour
        mov     ah,es:[di]              ;   get the destination byte

;Now, treat the pen with the Rop2 value:

        call    sRop2                   ;   AL will have the Rop2 treated
                                        ;   pixel upon return

;Now mask the correct pixel:

        mov     ah,RunningBitMask       ;   get the bit mask
        and     al,ah                   ;   isolate the proper bit in AL
        jz      short MMLDXLTurnOffPixel;   if isolated bit is 0, go force
                                        ;   it off in the destination
        or      es:[di],al              ;   turn on the bit
        jmp     short MMLDXLUpdateDDA   ;   and continue

MMLDXLTurnOffPixel:
        not     ah                      ;   turn on all bits except the one
                                        ;   that we want to turn off
        and     es:[di],ah              ;   turn off the bit

MMLDXLUpdateDDA:
;MCT
        mov     al,X_major              ;   get X-major flag
        and     al,al
        jz      short MMLDYmajorLine    ;   IF X-major line THEN
        cmp     X_Step,0                ;      get step direction
        jz      short MMLD1NextXInc     ;      IF right to left THEN
                                        ;
MMLD1NextXDec:
        dec     X1                      ;         bump to next X coordinate
        shl     RunningBitMask,1        ;         shift bit mask to next X
        jnz     short MMLD1XBumped      ;         IF mask now empty THEN
        dec     di                      ;            get another byte
        mov     RunningBitMask,1        ;            restart the bitmask
        jmp     short MMLD1XBumped      ;         ENDIF
MMLD1NextXInc:                          ;      ELSE
        inc     X1                      ;         bump to next X coordinate
        shr     RunningBitMask,1        ;         shift bit mask to next X
        jnz     short MMLD1XBumped      ;         IF mask now empty THEN
        inc     di                      ;            get another byte
        mov     RunningBitMask,80h      ;            restart the bitmask
                                        ;         ENDIF
MMLD1XBumped:                           ;      ENDIF
        mov     ax,ErrorTerm            ;      get last error term
        cmp     ax,0                    ;      and compare with 0
        jle     short MMLD1NoYInc       ;      IF error term > 0 THEN
        add     ax,Incr2                ;         ET = ET + (2*dY - 2*dX)
        mov     ErrorTerm,ax            ;         save new error term
        inc     Y1                      ;        increment y coordinate
;        mov     sAdjustY, TRUE          ;<03>
        call    AdjustY4Pointer         ;         adjust y by 1 line
        jmp     short MMLDCheck4Last    ;
MMLD1NoYInc:                            ;      ELSE
        add     ax,Incr1                ;         ET = ET + 2*dY
        mov     ErrorTerm,ax            ;         save new error term
        jmp     short MMLDCheck4Last    ;      ENDIF
                                        ;
MMLDYmajorLine:                         ;   ELSE (Y-major line)
        mov     ax,ErrorTerm            ;      get last error term
        cmp     ax,0                    ;      and compare with 0
        jle     short MMLD2NoYInc       ;      IF error term > 0 THEN
        add     ax,Incr2                ;         ET = ET + (2*dY - 2*dX)
        mov     ErrorTerm,ax            ;         save new error term
        cmp     X_Step,0                ;         get step direction
        jz      short MMLD2NextXInc     ;         IF right to left THEN
                                        ;
MMLD2NextXDec:
        dec     X1                      ;            bump to next X coordinate
        shl     RunningBitMask,1        ;            shift bit mask to next X
        jnz     short MMLDUpdateY       ;            IF mask now empty THEN
        dec     di                      ;               get another byte
        mov     RunningBitMask,1        ;               restart the bitmask
        jmp     short MMLDUpdateY       ;            ENDIF
MMLD2NextXInc:                          ;         ELSE
        inc     X1                      ;            bump to next X coordinate
        shr     RunningBitMask,1        ;            shift bit mask to next X
        jnz     short MMLDUpdateY       ;            IF mask now empty THEN
        inc     di                      ;               get another byte
        mov     RunningBitMask,80h      ;               restart the bitmask
                                        ;            ENDIF
                                        ;         ENDIF
        jmp     short MMLDUpdateY       ;
MMLD2NoYInc:                            ;      ELSE
        add     ax,Incr1                ;         ET = ET + 2*dY
        mov     ErrorTerm,ax            ;         save new error term
MMLDUpdateY:                            ;      ENDIF
        inc     Y1                      ;      increment y coordinate
;        mov     sAdjustY, TRUE          ;<03>
        call    AdjustY4Pointer         ;      adjust y by 1 line
                                        ;   ENDIF
MMLDCheck4Last:                         ;
        loop    MMLDLongJump            ;UNTIL all points drawn
        jmp     short MMLDDone
MMLDLongJump:
;        cmp     sAdjustY, TRUE          ;<03>
;        jne     short MMLDDontUpdateY   ;<03>
;        mov     sAdjustY, FALSE         ;<03>
;        call    AdjustY4Pointer         ;<03>
;MMLDDontUpdateY:                        ;<03>
        jmp     MMLDLineLoop

MMLDDone:
cEnd


;
;               Create A Clipping Rectangle for Memory Draws
;
cProc           MemoryOutputClip,<NEAR>

cBegin

;Entry:
;       ES:DI points at our bitmap data structure.
;Exit:
;       A clipping rectangle is defined in the sRectPoints array.
;       DS, SI, AX, BX, CX, & DX are wrecked.
;
;First, calculate a clipping rectangle based on the limits of the bitmap.

        xor     ax,ax                   ;starting X & Y are 0
        xor     bx,bx
        mov     cx,es:[di+2]            ;this is ending X
        mov     dx,es:[di+4]            ;this is ending Y

;Now we have a clipping rectangle which is equal to the size of the entire
;bitmap.  Now, intersect it with any passed clipping rectangle:

        cmp     seg_lpClipRect,0        ;any passed clipping rect?
        je      short MOCSaveClipRect   ;nope, go save the full bitmap
                                        ;clipping rectangle
        lds     si,lpClipRect           ;otherwise, get the passed
                                        ;clipping rectangle
        cmp     ax,[si]                 ;minimize starting X
        jge     short MOCMinimizeStartingY
        mov     ax,[si]

MOCMinimizeStartingY:
        cmp     bx,[si+2]
        jge     short MOCMinimizeEndingX
        mov     bx,[si+2]

MOCMinimizeEndingX:
        cmp     cx,[si+4]
        jle     short MOCMinimizeEndingY
        mov     cx,[si+4]

MOCMinimizeEndingY:
        cmp     dx,[si+6]
        jle     short MOCSaveClipRect
        mov     dx,[si+6]

MOCSaveClipRect:
        mov     word ptr sRectPoints,ax
        mov     word ptr sRectPoints+2,bx
        mov     word ptr sRectPoints+4,cx
        mov     word ptr sRectPoints+6,dx

cEnd

sEnd    DynamicFour
End
