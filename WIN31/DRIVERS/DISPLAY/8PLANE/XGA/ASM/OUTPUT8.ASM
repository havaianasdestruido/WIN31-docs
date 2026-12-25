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
;/*     Output8.Asm
;/* Description:
;/*     This file contains the code to handle polylines and scanlines which are
;/*     drawn into either 8 or 1bpp PC bitmaps
;/* Entry Points:
;/*     MemoryPolyline8
;/*     MemoryScanlines
;/* Publics:
;/*  ?
;/* Externals:
;/*  ?
;/* Local Routines:
;/*     None
;/* Programmer:
;/*     Michael Coleman  PP Display Adapter Programming ( MCOLEMAN @ WINVMD )
;/* Date:
;/*     19th Feb 1990
;/* Change Activity:
;/*
;/*    <01>   MJC  26/03/90   Added compression of pens into mono bitmaps
;/*    <02>   MJC  27/03/90   Cope with negative X and Y coords
;/*    <03>   MJC  28/03/90   Bodge to fix segment problems pending proper fix
;/*                           from Mark Taylor.
;/*    <04>   MJC  28/03/90   Fixed exit from MemoryScanlines when no brush
;/*                           passed.
;/*    <05>   MJC  29/03/90   Check if we are passed a pen
;/*    <06>   MJC  29/03/90   Check for opaque flag by testing bottom bit.
;/*                           ( 0 = opaq. 1 = transp. )
;/*    <07>   MJC  03/04/90   Allow for fact that if data isn't aligned it will
;/*                           take more than 4k
;/*    <08>   MJC  10/04/90   Integrate the latest changes from
;/*    <09>  MJC  10/04/90    Set data segment access via FS
;/*    <P004>  PRH  18/04/90 PTR HE00004. Use DS:SI at MscGetPen to avoid
;/*                           screwing bitmap pointer in ES:DI
;/*    <P048>  MJC  02/05/90  Memory scanlines were overrunning when banding
;/*                           was involved.  Caused by me doing an extra pass
;/*                           round the banding loop.  Also fixed bug where
;/*                           no allowance was made for initial offset into blit
;/*    <P054>  RJN  16/05/90  Second part of fix P048 caused problems - removed
;/*    <P139>  MJC  10/07/90  Compression of pens into mono bitmaps altered
;/*                           to fit in with text.
;/*    <P154>  RJN  20/07/90  Fix for Pagemaker hang found in W2 System test
;/*    <wet01> WET  02/06/91  Changes to force all "wholly" monochrome scan-
;/*                           lines to execute in software via a new function,
;/*                           dmOutput().
;/***************************************************************************

.286
.xlist
include cmacros.inc
include xgdidefs.inc
include xequ.inc
include xdata.inc
.list

MEMBITSPIXEL    equ  8

externFP        HandleBrushFar             ;In Brush.Asm
externFP        dmOutput                   ; <wet01> in XOUTPUT.ASM

createSeg   _DEIGHT, DynamicEight, word, public, CODE
sBegin      DynamicEight

assumes cs, DynamicEight
assumes ds, Data

subttl          External Definitions
page +

.386

subttl          Code for Memory Polyline support
page +
cProc           OutputStackDummy,<FAR>

.xlist
include         OUTPUT.INC                 ;contains stack definitions
include         XMAC.INC                   ;Macros file
include         OUTTABLE.INC               ;Contains variety of mask tables
.list

cBegin          <nogen>

cEnd            <nogen>

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*     MemoryPolyline8
;/* Routine Type:
;/*     Public
;/* Purpose:
;/*     To draw polylines into 8bpp memory bitmaps
;/*
;/* Variables:
;/*
;/* Stack Variables:
;/*
;/* Assumptions:
;/*
;/*----------------------------------------------------------------------
cProc   MemoryPolyline8,<FAR,PUBLIC>

;localB        sAdjustY                  ;<03>

cBegin  <nogen>                         ;Both parameters and local vars have
                                        ;already been allowed for on the stack

;Since this algorithm is used only
;occasionally (ie: "Calculator" uses it to draw the frames around the buttons),
;we are not going to special case horizontal or vertical lines.

        mov     ax, seg BitsPixel       ;<09> FS points to data segment
        mov     fs, ax                  ;<09>
        mov     ds, ax                  ;<P154>
        cmp     seg_lpPPen, 0           ;<05>Have we been passed a pen ?
        je      MPLExit                 ;<05>If not then get out now.
        les     di,lpPPen               ;first, get our pen
        mov     ax,es:[di]
        or      al,al                   ;is it a solid pen?
        jz      short MPLSavePenColour  ;yes, continue
        jmp     MPLExit                 ;no, get out now

MPLSavePenColour:
        mov     PenColour,ah
        les     di,lpDrawMode           ;get pointer to DrawMode
;       mov     bl, byte ptr es:[di].bkColor ;<P139><01> get background colour
;       mov     sBgColour, bl           ;<P139><01>save incase need to compress
        mov     bx,es:[di+0]            ;get Rop2
        dec     bx                      ;make it offset from 0
        shl     bx,1                    ;and make it a word offset
                                        ;into DRAWMODE table
        add     bx,DynamicEightOFFSET DrawModeTbl ;add on base of table
        mov     ax,cs:[bx]              ;now AX has offset of raster
                                        ;op drawing code
        mov     sRop2,ax                ;and save it
        les     di,lpDstDev             ;make ES:DI point at destination
        mov     al, es:[di].bmBitsPixel ;Get bpp of destination
        mov     ColourFormat, al        ;
                                        ;
        cmp     ColourFormat, MEMBITSPIXEL;<P139>If at 8bpp then don't compress
        je      short MPLNoCompress     ;<P139>
        mov     al, PenColour           ;<P139>Get the pen index
        or      al,al                   ;<P139>Is the pen Black? ( index 0 )
        jz      short MPLNoCompress     ;<P139>yes, so don't need to compress
        inc     al                      ;<P139>Is the pen White? ( index FF )
        jz      short MPLNoCompress     ;<P139>yes, so don't need to compress
        dec     al                      ;<P139>recover the index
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
        mov     SegmentToUse, es        ;<08>save the segment we will use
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

        cmp     cx, word ptr sRectPoints+6 ;<08>IF start Y >= scissor bottom
        jge     short MPLEndLoop        ;<08>   Ignore this line segment

        mov     X1,dx                   ;save starting X
        mov     X2,bx                   ;save ending X
        mov     Y1,cx                   ;save starting Y
        mov     Y2,ax                   ;save ending Y
                                        ;
        cmp     ColourFormat, MEMBITSPIXEL ;8 or 1 bpp ?
        je      short MPLEightBPP       ;If 8bpp then no need to do any calcs
                                        ;
        mov     ax,dx                   ;copy starting X into AX
        sar     dx,3                    ;<02>get byte offset of starting X
        and     al,07h                  ;get starting X's bit offset
        mov     bx,DynamicEightOFFSET rot_bit_tbl1 ;get the actual bit mask for
        xlat    cs:rot_bit_tbl1         ;the starting X into AL
        mov     RunningBitMask,al       ;save this bitmask
                                        ;
MPLEightBPP:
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
                                        ;have the scanline nbr within segment
        mov     bx,dx                   ;save data in DX
        mul     HugeBitmapFlag          ;now AX has adder to correct
                                        ;segment containing starting Y
        mov     cx,es
        add     cx,ax                   ;now CX has the correct segment
        mov     SegmentToUse, cx        ;<08>now [SegmentToUse]:DI points to the
                                        ;<08>correct segment
        mov     ax,bx                   ;now AX has starting scanline
                                        ;within correct segment

MPLDraw:
        mul     BytesPerLine            ;now AX has offset of line start
                                        ;from start of segment
        add     di,ax                   ;now ES:DI points to line
                                        ;containing the first point
        cmp     ColourFormat, MEMBITSPIXEL ;8 or 1 bpp ?
        je      short MPLDrawColourLine ;If 8bpp go do colour line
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
        dec     cx
        jnz     MPLLoop                 ;go loop for next line

MPLExit:
        retf
cEnd    <nogen>
;
;-------------------------------------------------------------------------
;               Adjust Y Pointer By One Line (1 or 8 bpp)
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
;<08>               [SegmentToUse]:di   Current pointer (for <64K bitmaps)
;
;<08> On exit:      [SegmentToUse]:di   Points to X1,Y1 in bitmap
;
AdjustY8Pointer proc near

        cmp     HugeBitmapFlag,0        ;have we a huge bitmap?
        je      short AYP8AddLineIncrement ;nope, continue normally
        cmp     OutlinePlane,0          ;are we clipped off?
        jne     short AYP8LineNotClipped ;nope
        mov     ax, sRectPoints[2]
        cmp     Y1,ax                   ;are we going to get out of the clip
        jl      short AYP8DontUpdateFlag ;region?
        inc     OutlinePlane            ;yes!
        jmp     short AYP8LineNotClipped;<08>
AYP8DontUpdateFlag:
        ret                             ;we don't need to update any ptrs
AYP8LineNotClipped:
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
        mov     SegmentToUse, ax        ;<08>now [SegmentToUse]:DI points to the
                                        ;<08>correct segment
        mov     ax,di                   ;now AX has starting scanline
                                        ;within correct segment
        mul     BytesPerLine            ;now AX has offset into segment
                                        ;of start of line
        mov     di,ax                   ;now ES:DI points at start of line
        mov     ax,X1                   ;get current X coord
                                        ;
        cmp     ColourFormat, MEMBITSPIXEL ;8 or 1 bpp ?
        je      short AYP8EightBPP      ;If 8bpp no need to do any calcs
                                        ;Otherwise do 1bpp calcs
        mov     dx,ax                   ;
        sar     dx,3                    ;<02>get byte offset of starting X
        and     al,07h                  ;get starting X's bit offset
        mov     bx,DynamicEightOFFSET rot_bit_tbl1 ;get the actual bit mask for
        xlat    cs:rot_bit_tbl1          ;the starting X into AL
        mov     RunningBitMask,al       ;save this bitmask
        add     di,dx                   ;now ES:DI points at the byte
                                        ;offset in line
        jmp     short AYP8PlotNextPoint ;
                                        ;
AYP8EightBPP:
                                        ;
        add     di, ax                  ;ES:DI points at correct byte in line
                                        ;
AYP8PlotNextPoint:
                                        ;
        ret                             ;go plot the next point

AYP8AddLineIncrement:
        add     di,BytesPerLine         ;now ES:DI points to next point to plot
        ret                             ;go plot this point

AdjustY8Pointer endp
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
;<08>   [SegmentToUse]:DI points at the first point in this line.
;       X1, X2, Y1, Y2, and LineError are initialised for this line.
;       Our Pen & Background colours are in their respective variables.
;
cProc           ColourMemoryLineDraw,<NEAR>

cBegin

;
;First, calculate delta-X:
;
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
        jnz     short CMLDContinue
        jmp     CMLDDone                ;IF line length = 1, EXIT this routine
CMLDContinue:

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
;are as follows (for X-major, swap dX and dY):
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
        je      short CMLDXLUpdateDDA   ;
;MCT END

CMLDLineLoop:                           ;REPEAT

;Now we're ready to begin the DDA loop.  We loop for each pel in the line.
;See if we're clipped in X or Y:

        mov     ax,Y1                   ;   get our Y-coordinate
        cmp     ax,word ptr sRectPoints+2;   are we too low?
        jl      short CMLDXLUpdateDDA   ;   yes, we're clipped
        cmp     ax,word ptr sRectPoints+6;   are we too high?
        jl      short Skip              ;   yes, we're clipped; Was jge CMDlDone
        jmp     CMLDDone                ;   yes, we're clipped
Skip:
        mov     ax,X1                   ;   get our point to draw
        sub     ax,word ptr sRectPoints  ;   too left?
        jge     short CMLDCheckRight    ;   yes, can we exit though?
        and     ax,X_Step               ;   are we stepping to left
        js      short CMLDDone          ;   yes, get out!
        jmp     short CMLDXLUpdateDDA   ;   no, may enter draw area, continue
CMLDCheckRight:                         ;
        mov     ax,X1                   ;   get current X again
        sub     ax,word ptr sRectPoints+4;   too right?
        jl      short CMLDDrawPoint     ;   no, draw point
        or      ax,X_Step               ;   are we stepping left
        js      short CMLDXLUpdateDDA   ;   yep, we're clipped
        jmp     short CMLDDone          ;   no, we can exit!
CMLDDrawPoint:

;We are to draw the point, get the pen and do the Rop2 operation:
        mov     es,SegmentToUse         ;<08>   load up segment register
        mov     al,PenColour            ;   get our pen colour
        mov     ah,es:[di]              ;   get the destination byte

;Now, treat the pen with the Rop2 value:

        call    sRop2                   ;   AL will have the Rop2 treated
                                        ;   pixel upon return
        mov     es:[di],al              ;   plot the point

CMLDXLUpdateDDA:
;MCT
        mov     al,X_major              ;   get X-major flag
        and     al,al
        jz      short CMLDYmajorLine    ;   IF X-major line THEN
        mov     ax,X_Step               ;      get step direction
        add     X1,ax                   ;      bump x to next coordinate
        add     di,ax                   ;      bump x to next coordinate in bitmap
        mov     ax,ErrorTerm            ;      get last error term
        cmp     ax,0                    ;      and compare with 0
        jle     short CMLD1NoYInc       ;      IF error term > 0 THEN
        add     ax,Incr2                ;         ET = ET + (2*dY - 2*dX)
        mov     ErrorTerm,ax            ;         save new error term
        inc     Y1                      ;         increment y coordinate
;        mov     sAdjustY, TRUE          ;<03>
        call    AdjustY8Pointer         ;         adjust y by 1 line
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
        add     di,ax                   ;         bump x to next coordinate in bitmap
        jmp     short CMLDUpdateY       ;
CMLD2NoYInc:                            ;      ELSE
        add     ax,Incr1                ;         ET = ET + 2*dY
        mov     ErrorTerm,ax            ;         save new error term
CMLDUpdateY:                            ;      ENDIF
        inc     Y1                      ;      increment y coordinate
;        mov     sAdjustY, TRUE          ;<03>
        call    AdjustY8Pointer         ;      adjust y by 1 line
                                        ;   ENDIF
CMLDCheck4Last:                         ;


        loop    CMLDJmp1                ;UNTIL all points drawn
        jmp     short   CMLDDone
CMLDJmp1:
;        cmp     sAdjustY, TRUE          ;<03>
;        jne     short CMLDDontUpdateY   ;<03>
;        mov     sAdjustY, FALSE         ;<03>
;        call    AdjustY8Pointer         ;<03>
;CMLDDontUpdateY:                        ;<03>
        jmp     CMLDLineLoop            ;Take care of out of range loop

CMLDDone:
cEnd

;
;               Monochome Memory Polyline Draws
;
cProc           MonoMemoryLineDraw,<NEAR>

cBegin
;
;<08>-------------------------------------------------------------------------
;<08>               Mono Memory Polyline Draws
;<08>-------------------------------------------------------------------------
;<08>
;<08> This line drawing routine is a straightforward implementation of
;<08> Bresenhams algorithm. It draws 'simple DDA' lines, whereby one of
;<08> the two axes is always incremented and the other may be incremented,
;<08> depending on the error term calculated. Lines are drawn with the
;<08> last pel null. All lines are drawn from top to bottom, which means
;<08> that some lines are drawn first pel null. Scissoring is simplistic,
;<08> using only a couple of tricks to save processing time and to exit
;<08> early. Only solid, one pel wide lines are catered for.
;<08>
;<08>Entry:
;<08>       [SegmentToUse]:DI points at the first point in this line.
;<08>       X1, X2, Y1, Y2, and LineError are initialised for this line.
;<08>       Our Pen & Background colours are in their respective variables.
;<08>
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

        mov     es,SegmentToUse         ;<08>   load up segment register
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
        call    AdjustY8Pointer         ;         adjust y by 1 line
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
        call    AdjustY8Pointer         ;      adjust y by 1 line
                                        ;   ENDIF
MMLDCheck4Last:                         ;
        loop    MMLDLongJump            ;UNTIL all points drawn
        jmp     short MMLDDone
MMLDLongJump:
;        cmp     sAdjustY, TRUE          ;<03>
;        jne     short MMLDDontUpdateY   ;<03>
;        mov     sAdjustY, FALSE         ;<03>
;        call    AdjustY8Pointer         ;<03>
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

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*     MemoryScanlines
;/* Routine Type:
;/*     Public
;/* Purpose:
;/*     To draw scanlines into 1, 4 or 8 bpp memory bitmaps
;/*
;/* Variables:
;/*
;/* Stack Variables:
;/*
;/* Assumptions:
;/*
;/*  1. When reading colours out of the Drawmode structure I have assumed
;/*     that they are already indexes into the relevant palette and so I
;/*     have attempted to translate or realise them.
;/*
;/*  2. The DDK implies that one should always obey the opaque flag whatever
;/*     style of brush you are using.  I shall only obey this flag when doing
;/*     hatched or mono patterned brushes.
;/*
;/*  3. If at any stage in the process of loading the brush I fail then I
;/*     will always go and look for a pen.
;/*
;/*  4. I have assumed that in the vast majority of cases I will actually be
;/*     passed a valid brush ( or failing that pen ) and have therefore
;/*     opted, for the sake of convenience, to leave testing for the existance
;/*     and validity of the brush until well down the code.
;/*
;/*  5. FS will have been set up in output.asm to point to the data segment
;/*
;/*  6. If the opaque flag's bottom bit is 0 I will assume that we are to be
;/*     opaque otherwise I will assume that our drawing mode is transparent.
;/*     NOTE that I will only obey this flag when processing mono or hatched
;/*     brushes - to do any more could lead to strange results.
;/*
;/*----------------------------------------------------------------------
cProc   MemoryScanlines, <FAR, PUBLIC>

cBegin  <nogen>

        mov     ax, seg BitsPixel          ;<09> FS points to data segment
        mov     fs, ax                     ;<09>
        mov     ds, ax                     ;<P154>

        ; <wet01> The only way this function can be called by the caller,
        ;         output(), is for the driver to be focused or the operation
        ;         is "wholly" in monochrome.  So I just check the special
        ;         all mono operation flag.

        cmp     AllMonoOp, OUTALLMONO   ; <wet01> All monochrome?
        jnz     UseBoard                ; <wet01> No, use the board

        ; <wet01> Well its for special processing.  So set up and call
        ;         the s/w only processing

        arg     <lpDstDev, Style,    Count,      lpPoints>
        arg     <lpPPen,   lpPBrush, lpDrawMode, lpClipRect>

        cCall   dmOutput                ; <wet01> yes, call s/w only
        jmp     RtnFromDmOutput         ; <wet01> set return and return

UseBoard:                               ; <wet01> added label

        les     di,lpDstDev                ;Get pointer to bitmap
        mov     al,es:[di].bmBitsPixel     ;Get the colour format


        mov     ColourFormat,al            ;and save it for later use
        lds     si,lpPoints                ;DS:SI points at our point array
        add     si, 2                      ;
        lodsw                              ;get the Y-coordinate
        or      ax, ax                     ;
        js      MScExit                    ;If Y-coord negative then get out now
        mov     off_lpPoints,si            ;Make lpPoints point at the
                                           ;first X-coordinate pair
        mov     yCoordinate, ax            ;Save Y coordinate for later use
        xor     bx,bx                      ;BX must be zero in case we have
                                           ;a standard bitmap
        mov     cx, es:[di].bmSegmentIndex ; are we a > 64K bitmap?
        jcxz    MScStandardBitmap          ;yes, just go do regular calc

;At this point, AX has our Y-coordinate.  We need to calculate in which segment
;of the bitmap this scanline lies.

        mov     dx, es:[di].bmScanSegment  ;Get no of scanlines per segment
                                           ;
MScHugeBitmapLoop:
                                           ;
        add     bx, cx                     ;add segment-to-segment increment
        sub     ax, dx                     ;if AX becomes negative, we
                                           ;have reached the proper 64K
        jns     MScHugeBitmapLoop          ;Not in current segment, try next
        add     ax,dx                      ;AX will now have Y-coordinate
                                           ;within our segment and BX
        sub     bx,cx                      ;will have adder to correct seg.
                                           ;
MScStandardBitmap:
                                           ;
        mul     word ptr es:[di].bmWidthBytes ;now AX has adder to start of
                                           ;our scanline in memory
        add     bx, word ptr es:[di].bmBits[2] ;get correct segment
        mov     di, word ptr es:[di].bmBits[0] ;get offset of bitmap start
        add     di,ax                      ;now DI points to start of
                                           ;our line in memory
        mov     es,bx                      ;now ES has the correct segment
                                           ;
;Here ES:DI points to the correct line in the correct segment !!
;Note that as we are drawing scanlines we never have to concern ourselves
;with the possibility of overunning the end of a segment as only whole
;scanlines exist in any one segment.
                                           ;
        lds     si, lpDrawMode             ;Get pointer to the DrawMode
        xor     bx, bx                     ;Zero BX
        mov     bl, [si]                   ;Get the requested ROP2 value into bl
        dec     bl                         ;Make it offset from 0
        mov     al, fs:[Rop2TranslateTable[bx]] ;Get h/w mix value into AL
        mov     ah, al                     ;Assume opaque draw
        mov     sRop2, ax                  ;save mix in sRop2
        mov     sOpaqueFlag, 0             ;<06>Set local opaque flag to opaque
        mov     ax, [si].bkMode            ;Get opaque flag
        test    al, 01h                    ;<06>Are we transparent ?
        jz      short MScOpaque            ;<06>No
        mov     sOpaqueFlag, 1             ;<06>Yes so set local flag to 1
                                           ;
MScOpaque:
                                           ;
        cmp     seg_lpPBrush,0             ;Have we been passed a brush?
        je      short MScGetPen            ;No - so try for a pen
        lds     si,lpPBrush                ;Yes - so get the brush into DS:SI
        mov     ax, [si]                   ;get brush type in AL and, if solid,
                                           ;colour into AH
        mov     sFgColour, ah              ;Save ah in case brush is solid
        mov     BrushStyle,al              ;save the brush style
        mov     bx, [si].bnPatX            ;Get local copies of pattern X
        mov     sLocalPatX, bx             ;and Y origins.
        mov     bx, [si].bnPatY            ;
        mov     sLocalPatY, bx             ;
        mov     bx, yCoordinate            ;As only move along one line in mem
        sub     [si].bnPatY, bx            ;can set the Y pattern offset now
        cmp     al, 1                      ;Do we have a null brush ?
        je      short MScGetPen            ;If so then go try for a pen.
                                           ;
;<06> If brush style = mono or hatched ( 2 or 3 ) we want to obey the passed
;<06> opaque flag otherwise we want to set to opaque. Need to isolate styles
;<06> 2 and 3 from other possibles ( 0 and 4 ).  To do this we check the
;<06> second bit.
                                           ;
        test    al, 02h                    ;<06>Is the bit set ?
        jnz     MScDone                    ;<06>Yes ( mono / hatched ) so leave
                                           ;<06>sOpaqueFlag alone
        mov     sOpaqueFlag, 0             ;<06>dithered / solid so set flag to
        jmp     MScDone                    ;<06>opaque.
                                           ;
MScGetPen:
                                           ;DS:SI still points to DrawMode
        cmp     seg_lpPPen, 0              ;Have we been passed a pen
        je      MScExit                    ;If not then get out
;       mov     bl, byte ptr [si].bkColor  ;<P139><P004>Get bg col from drawmode
                                           ; in case we have to compress pen

        lds     si, lpPPen                 ;<P004>Load pointer to pen
        mov     ax, [si]                   ;<P004>Pen type -> al
                                           ;    solid colour -> ah
        or      al, al                     ;Is pen solid ?
        jnz     MScExit                    ;If not then get out

;       mov     sBgColour, bl              ;<P139><P004>Save bg colour
        mov     sOpaqueFlag, 0             ;Set mode to opaque
        mov     BrushStyle, 8              ;set style field to non brush value
        mov     sFgColour, ah              ;Set up pen colour into sFgColour
                                           ;
        cmp     ColourFormat, 1            ;<P139>Are we going to 1bpp bmap ?
        jne     short MScDone              ;<P139>If no then don't compres pen
                                           ;
        and     ah, fs:WriteEnable         ;<P139>Mask of any spurious data
        or      ah, ah                     ;<P139>Is the pen Black? ( index 0 )
        jz      short MScDoubleUp          ;<P139>yes, so don't need to compress
        cmp     ah, fs:WriteEnable         ;<P139>Is the pen White?
        je      short MScDoubleUp          ;<P139>yes, so don't need to compress
                                           ;
;<P139> We must now map our index to black or white using the algorithm from the
;<P139> DDK 'RGB - Logical Color Specification'. The weighted average of the
;<P139> RGB corresponding to the passed index is computed.
;<P139> (Average = ((5*G + 3*R + B) + 4) / 8). If the average is > 128 then
;<P139> the index is returned as FF, otherwise it is returned as 00.
                                           ;
        push    fs                         ;<P139>
        pop     ds                         ;<P139>Get access to our Data Segment
        shr     ax, 8                      ;<P139>Convert byte(ah) index to word
        mov     bx, DataOFFSET Palette     ;<P139>get base of system palette
        add     bx, ax                     ;<P139>there are 3 bytes per entry
        add     bx, ax                     ;<P139>
        add     bx, ax                     ;<P139>entry = [(3 * index) + base]
        mov     ax, [bx]                   ;<P139>AL = Red, AH = Green
        movzx   dx, [bx+2]                 ;<P139>DX = 16-bit Blue
                                           ;<P139>
        movzx   bx, ah                     ;<P139>BX = 16-bit Green
                                           ;<P139>
        add     dx, bx                     ;<P139>DX = G + B
        shl     bx, 2                      ;<P139>BX = 4*G
        add     dx, bx                     ;<P139>DX = 5*G + B
                                           ;<P139>
        xor     ah, ah                     ;<P139>AX = 16-bit Red
        add     dx, ax                     ;<P139>
        add     dx, ax                     ;<P139>
        add     dx, ax                     ;<P139>DX = 5*G + 3*R + B
                                           ;<P139>
        add     dx, 4                      ;<P139>
        shr     dx, 3                      ;<P139>DX =((5*G + 3*R + B) + 4) >> 3
                                           ;<P139>
        xor     al, al                     ;<P139>Set return index to zero
        cmp     dx, 128                    ;<P139>Is the weighted average < 128?
        jb      short MScPenCompressed     ;<P139>yes, leave index at 00 (Black)
        not     al                         ;<P139>else set index to FF (White)
                                           ;
MScPenCompressed:                          ;<P139>
                                           ;
        mov     sFgColour, al              ;<P139>Save compressed pen index
        jmp     short MScDone              ;<P139>Go do the scanline
                                           ;<P139>
MSCDoubleUp:                               ;<P139>
                                           ;<P139>As we may be at 4bpp we need
        and     ah, 0Fh                    ;<P139>to make sure that the colour
        mov     al, ah                     ;<P139>index is repeated in the top
        shl     al, 4                      ;<P139>nibble.  As the colour must
        or      al, ah                     ;<P139>be black or white at this
        mov     sFgColour, al              ;<P139>stage we will not adversely
                                           ;<P139>affect the 8bpp.
                                           ;
MScDone:
                                           ;
        mov     cx, Count                  ;Get no of scanlines to draw into cx
        dec     cx                         ;
        jle     MScExit                    ; - if none to do then get out now
        lds     si, lpPoints               ;DS:SI points at first x coord pair
                                           ;
MScScanlineLoop:
                                           ;
        push    es                         ;Save pointer to memory bitmap incase
        push    di                         ;we need to draw another scanline
        push    cx                         ;Save scanline count
        lodsw                              ;Get first X coord
        mov     X1, ax                     ;Store it in X1
        lodsw                              ;Get ending X coord
        push    ds                         ;Save pointer to next set of X coords
        push    si                         ;
        mov     X2, ax                     ;Store it in X2
        sub     ax, X1                     ;Get x extent
        mov     xExt, ax                   ;and save it away for later
        jle     MScLoopEnd                 ;If ext < 1 then don't draw scanline
                                           ;
        movzx   bx, ColourFormat           ;Convert dest bpp into index
        bsf     ax, bx                     ;Set card bits pixel
        mov     sDestCardBitsPixel, al     ;from MS format
        shr     bx, 1                      ;
        mov     cx, fs:[ShiftMaskTable[bx]];Get dest shift/mask data
                                           ;  ch is the mask
                                           ;  cl is the shift factor
          ; Calculations performed:
          ; ^ = NOT       >> x  = Shift right by x
          ; Pixel X offset of data within VRAM buffer = SrceXOrg AND Mask
          ; Aligned RH edge coord + 1 = (SrceXOrg + Width + Mask) AND ^Mask
          ; Aligned LH edge coord     = SrceXOrg AND ^Mask
          ; Aligned pixel width       = (Aligned RH+1) - (Aligned LH)
          ; No. bytes to transfer     = Aligned Pixel >> Shift
                                           ;
        mov     dx, X1                     ;Dest start coord
                                           ;
          ; NB. I want to mask only the least sig. byte: clear the top one
        movzx   ax, dl                     ;Copy it
        and     al, ch                     ;Get offset within buffer
        mov     sTempXCoord, ax            ;Save pel offset
        mov     ax, dx                     ;Copy start coord of destination
        mov     dx, X2                     ;Get end coord
        add     dl, ch                     ;Round up right edge coord
        adc     dh, 0                      ;
        not     ch                         ;Invert the mask
        and     dl, ch                     ;Round RH edge to nearest byte
                                           ;(based on dest Bpp)
        and     al, ch                     ;Align LH edge to nearest byte
                                           ;(based on dest Bpp)
        not     ch                         ;Restore the mask
        sub     dx, ax                     ;Generate aligned width (in pels)
        mov     ax, dx                     ;Copy aligned width
        shr     ax, cl                     ;Get no. bytes to read from dest
        mov     sDestByteWidth, ax         ;Save it
                                           ;
          ;NB. dx = max width in pixels
          ;    cx = DestBpp shift/mask  ALWAYS at this point
                                           ;
        mov     sPixelBufferWidth, dx      ;Save Eway pel buffer width
                                           ;
        push    fs                         ;restore DS
        pop     ds                         ;
                                           ;
        memregbase                         ;Set up access to set H/W registers
        waitshort                          ;Wait for H/W not busy
        memregwrite  pi_map_index, mapb    ;Pixel Map = map B
        mov     al, sDestCardBitsPixel     ;AL = bpp of the destination
        memregwrite  pi_map_format, al     ;Set pixel map B format
        or      al, motorola               ;
        ioregwrite  mem_access_mode, al    ;Set up memory access mode and the
        mov     al, byte ptr VramBufferWindow ;VRAM index register
        ioregwrite   pc_vram_indx, al      ;
        memregwrite  pi_map_width, max_width-1 ;Set width in pixels to 4K - 1
        memregwrite  pi_map_height, 0      ;Set map height
                                           ;
        push    es                         ;Make ds:si point to our area of
        pop     ds                         ;the memory bitmap
        mov     si, di                     ;
        mov     ax, X1                     ;Get start X
        shr     ax, cl                     ;Get start offset of aligned coord
        add     si, ax                     ;ds:si points to aligned start in
                                           ;memory bitmap.
        xor     di, di                     ;Zero DI
        mov     ax, fs:[VramWindow]        ;Get access to VRAM window
        mov     es, ax                     ;ES:DI points to VRAM destination
        push    di                         ;Save pointers to VRAM and PC
        push    si                         ;areas we are interested in
        push    es                         ;
        push    ds                         ;
        push    cx                         ;Save shift/mask for later
        mov     cx, sDestByteWidth         ;Get number of bytes to transfer
        mov     ax, cx                     ;save local copy of line count
        shr     cx, 2                      ;calculate number of dwords
        rep     movsd                      ;move all dwords
        and     ax, 03                     ;get bytes remaining
        mov     cx, ax                     ;
        rep     movsb                      ;Clear up remaining bytes
                                           ;
        push    fs                         ;Restore access to data seg with ds
        pop     ds                         ;
        mov     eax, dword ptr VramBufferBase ;
        mov     sLocalBasePtr, eax         ;Local copy of base ptr for banding
        pop     cx                         ;Restore shift/mask
        mov     sBandingRequired, FALSE    ;Initially assume no banding
        mov     dx, xExt                   ;
;       add     dx, sTempXCoord            ;<P054><P048>Make allowances for
;       mov     xExt, dx                   ;<P054><P048>initial offset if any.
        mov     sWidthToGo, dx             ;Set up total width into local var.
        cmp     dx, max_width-16           ;<07>Is the width > 4k-16 ?
        jle     short MScBandLoop          ;No banding needed so press on
        mov     sBandingRequired, TRUE     ;Else we do need to band
        mov     xExt, max_width-16         ;<07>Set xExt to 4K - 16
        mov     X_Step, max_width-16       ;<07>X_Step = bytes needed to store
        shr     X_Step, cl                 ;<07>4K-16 of pels
                                           ;
MScBandLoop:
                                           ;Incase our scanline is more than
                                           ;4k long we must band horizontally
        waitshort                          ;Wait incase HB blit not finished
        memregwrite  pi_map_base_ptr, eax  ;Set up buffer address
                                           ;
        cmp     BrushStyle, 8              ;Do we have a solid pen
        je      MScDoSolidLine             ;If so then go do it
                                           ;otherwise set up call to HandleBrush
        mov     ax, sRop2                  ;Get passed mix
        cmp     sOpaqueFlag, 1             ;Are we set to transparent
        jne     short MScNotTransparent    ;No, so continue
        memregwrite  mix.foreground, leave_alone_mix ;Reverse the mixes for
        memregwrite  mix.background, al    ;handle brush
        jmp     short MScMixSet            ;and continue
                                           ;
MScNotTransparent:
                                           ;
        memregwrite  mix, ax               ;Set fg and bg mixes
                                           ;
MScMixSet:
                                           ;
        push    bx                         ;Preserve BX round HandleBrush
        push    fs                         ;Preserve FS, DS so can get at data
        push    ds                         ;segment variables
        push    gs                         ;
        les     di, lpPBrush               ;We must alter the pattern offset to
        mov     bx, sLocalPatX             ;ensure that the pattern is correctly
        sub     bx, X2                     ;aligned by HandleBrush. Do this by
        add     bx, sWidthToGo             ;altering pattern origin to allow
        add     bx, sTempXCoord            ;for the fact that we are not feeding
        mov     es:[di].bnPatX, bx         ;Handle Brush the real X cooordinate.
                                           ;
        arg     lpPBrush                   ;
        arg     lpDrawMode                 ;
        arg     mapB                       ;Destination = map B
        arg     sTempXCoord                ;this is DstxOrg
        arg     0                          ;this is DstyOrg
        arg     xExt                       ;this is xExt
        arg     1                          ;this is yExt
        arg     0FFh                       ;I have already set the mix
        arg     ColourFormat               ;Pass HandleBrush the current bpp
        cCall   HandleBrushFar             ;Call HandleBrush routine to do work
        pop     gs                         ;
        pop     ds                         ;Restore DS
        pop     fs                         ;Restore FS
        pop     bx                         ;Restore BX value saved before call
                                           ;
MScBandLoopEnd:
                                           ;
        cmp     sBandingRequired, FALSE    ;If no more bands to do go and
        je      short MScReplaceData       ;copy the data back into memory
        mov     sTempXCoord, 0             ;Next time we don't need an offset
        mov     cx, max_width-16           ;<07>Have processed 4k-16 pixels so
        sub     sWidthToGo, cx             ;adjust number left accordingly
        cmp     sWidthToGo, cx             ;<P048>Do we have >4k -16 left ?
        jg      short MScAnotherBandToDo   ;<07>If so then must do another band
        mov     sBandingRequired, FALSE    ;Else we are on our last band
        mov     cx, sWidthToGo             ;<P048>and extent = width remaining
                                           ;
MScAnotherBandToDo:
                                           ;
        mov     xExt, cx                   ;Set xExt to next extent
        movzx   eax, X_Step                ;Get byte increment for base ptr
        add     sLocalBasePtr, eax         ;Increment base ptr
        mov     eax, sLocalBasePtr         ;and put into eax
        jmp     MScBandLoop                ;Go do next band
                                           ;
;Now we must copy our data back into memory where it came from
                                           ;
MScReplaceData:
                                           ;
        push    fs                         ;Restore DS
        pop     ds                         ;
        waitshort                          ;Reset map as HB may have changed it
        mov     al, sDestCardBitsPixel     ;AL = bpp of the destination
        memregwrite  pi_map_format, al     ;Set pixel map B format
        or      al, motorola               ;
        ioregwrite  mem_access_mode, al    ;Set up memory access mode and the
        mov     al, byte ptr VramBufferWindow ;Reset VRAM index register
        ioregwrite   pc_vram_indx, al      ;
        pop     es                         ;Want to copy from our buffer in
        pop     ds                         ;VRAM back to the PC.  Hence we
        pop     di                         ;must swap DS:SI and ES:DI.  Do this
        pop     si                         ;by pulling them off the stack in a
                                           ;different order to how they went on
        mov     cx, sDestByteWidth         ;Get number of bytes to transfer
        mov     ax, cx                     ;save local copy of line count
        shr     cx, 2                      ;calculate number of dwords
        rep     movsd                      ;move all dwords
        and     ax, 03                     ;get bytes remaining
        mov     cx, ax                     ;
        rep     movsb                      ;Clear up remaining bytes
        jmp     short MScLoopEnd           ;
                                           ;
MScDoSolidLine:
                                           ;
;******************************************************************************
; blit  : Background source = Background        (00)
;         Foreground source = foreground        (00)
;         Step              = Pxblt             (1000)
;         Source            = xxxx              (0000)
;         Destination       = Map B             (0010)
;         Pattern           = foregnd fixed     (1000)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        mov     edx, 008028000h            ;Setup to do solid blit
                                           ;
        mov     ax, xExt                   ;Get X extent
        dec     ax                         ;Knock one off
                                           ;
        memregwrite  dim1, ax              ;X extent - 1
        memregwrite  dim2, 0               ;Y extent - 1
        mov     ax, sTempXCoord            ;ax = starting X coordinate
        memregwrite  dest_map.xcoord, ax   ;Starting X coordinate
        memregwrite  dest_map.ycoord, 0    ;Starting Y coordinate
                                           ;
        movzx   ax, sFgColour              ;Get pen colour

;       cmp     ColourFormat, 1            ;<P139>Are we going to mono bitmap ?
;       jne     short MScColourBitmap      ;<P139>No
;       cmp     al, sBgColour              ;<P139>Are we the current bg colour ?
;       je      short MScBackground        ;<P139>Yes
;       mov     ax, 0                      ;<P139>No so set colour = 1
;       jmp     short MScColourBitmap      ;<P139>Go draw line
;                                          ;<P139>
;MScBackground:                            ;<P139>
;                                          ;<P139>
;       mov     ax, 1                      ;<P139>Colour matches bg so set to 1
;                                          ;<P139>
;MScColourBitmap:                          ;<P139>
                                           ;
        memregwrite  fg_colour, ax         ;set pen colour as foreground.
        mov     ax, sRop2                  ;
        memregwrite  mix, ax               ;Set mix to passed Rop2
        memregwrite  pixel_op, edx         ;Issue command to draw scanline.
                                           ;
        jmp     MScBandLoopEnd             ;Go do next horizontal band
                                           ;
MScLoopEnd:
                                           ;
        pop     si                         ;Restore pointer to X coords
        pop     ds                         ;
        pop     cx                         ;Restore Scanline count
        pop     di                         ;Restore pointer to memory bitmap
        pop     es                         ;
        dec     cx                         ;Any more scanlines to do ?
        jnz     MScScanlineLoop            ;If so then go and do them.
                                           ;Else fall through to MscExit.
                                           ;
MScExit:
                                           ;Now we must restore the brush
                                           ;if we have tampered with it.
        cmp     seg_lpPBrush,0             ;<04>
        je      short MScExitNoBrush       ;<04>If we were passed a brush
        lds     si, lpPBrush               ;then restore it to its
        mov     ax, sLocalPatX             ;original state by
        mov     [si].bnPatX, ax            ;resetting the pattern origins
        mov     ax, sLocalPatY             ;
        mov     [si].bnPatY, ax            ;

        jmp     MScExitNoBrush          ; <wet01> jump around new label

RtnFromDmOutput:                        ; <wet01> added label
        mov     ax, 1                   ; <wet01> always gave 1 before!!

public MScExitNoBrush
MScExitNoBrush:                            ;<04>
                                           ;
        retf
        cEnd < nogen >

sEnd    DynamicEight
End
