page            ,132
TITLE  Polyline Support for the Expressway WIndows3.0 driver
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*     Polyline.Asm
;/* Description:
;/*     This file contains the code to handle polylines which are drawn onto
;/*     the card.
;/* Entry Points:
;/*     Polylines
;/* Publics:
;/*  ?
;/* Externals:
;/*  ?
;/* Local Routines:
;/*     None
;/* Programmer:
;/*     Michael Coleman  PP Display Adapter Programming ( MCOLEMAN @ WINVMD )
;/* Date:
;/*     24th Nov 1989
;/* Change Activity:
;/*      01    10-Mar-90      MJC       ScissorEnable is now a DWORD
;/*      02    29-Mar-90      MJC       Get out if not passed a pen
;/*      <03<  3/6/90         GT        Fix CoordinateError jump tables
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
createSeg       _OUTPUT,OutputSeg,word,public,CODE
sBegin          OutputSeg
assumes         cs,OutputSeg
assumes         ds,Data

subttl          External Definitions
page +
externNP        SetClip                    ;In Rectngle.asm

.386

subttl          Code for Polyline Support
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
;/*     Polylines
;/* Routine Type:
;/*     Public
;/* Purpose:
;/*     To draw polylines onto the card
;/*
;/* Variables:
;/*     BandFlags
;/*     lpClipRect
;/*     lpPPen
;/*     WriteEnable
;/*     lpDrawMode
;/*     lpPoints
;/*     Count
;/*     ScissorEnable
;/*     X1, Y1, X2, Y2
;/*
;/* Stack Variables:
;/*     sTempXCoord       - temporary storage of X coordinate
;/*     sTempYCoord       - temporary storage of Y coordinate
;/*     sInterpPoint      - interpolation point
;/*
;/* Assumptions:
;/*   There now follows an attemp to explain the interpolation method I have
;/*   adopted to ensure that lines of length > 4k are never attempted.
;/*   The case where one ( or more ) of the coordinates passed to this routine
;/*   is greater than 2560 ( = 2.5k ) will be handled as follows.  We will
;/*   approximate the y coordinate of the line at x = 2560 for the case
;/*   when the given x coordinate is greater than 2560.  Similarly
;/*   we will approximate the x coord at y = 2560 when the supplied y
;/*   coordinate is greater than 2560 we will achieve this using
;/*   simple geometry with the accuracy of our result being dependent only
;/*   pixel granularity as our arithmetic is exact.  When the passed
;/*   coordinates are less than -1535 ( -1.5k + 1 ) we will interpolate them
;/*   to the line X ( or Y ) = -1535.  As both of our interpolation values lie
;/*   well off the screen I do not need to concern myself with the problems
;/*   which occur when one tries to interpolate last pel null lines to the
;/*   point where they cross the edge of the screen.
;/*   The code is well commented but I suggest that anyone trying to
;/*   understand my interpolation code first tries drawing a diagram of what
;/*   is going on - failing that come and find me.
;/*
;/*----------------------------------------------------------------------

page+
cProc           Polylines, <NEAR, PUBLIC>


cBegin

        push    ds                         ;Save DS.
        cmp     BandFlags, DONTCLIP        ;Is this the outline of a filled
                                           ;polygon or rectangle?
        je      short PLGetPen             ;Yes - no need to set scissor
        cmp     seg_lpClipRect, 0          ;Have we been passed a scissor rect
        je      short PLGetPen             ;If not then don't set h/w clip
        les     di, lpClipRect             ;Clip Rect into ES:DI
        cCall   SetClip                    ;Go set the hardware scissor
        jc      PLEnd                      ;If no intersect then get out now
                                           ;
Public PLGetPen
PLGetPen:
                                           ;
        cmp     seg_lpPPen, 0              ;<02>Have we been passed a pen ?
        je      PLEnd                      ;<02>If not then get out now
        les     di, lpPPen                 ;Get the pen into ES:DI
        mov     ax, es:[di]                ;AH contains pen colour
                                           ;AL contains pen style
        cmp     al, NULLPEN                ;Do we have a null pen ?
        je      PLEnd                      ;Yes so get out now
                                           ;
        and     ah, [WriteEnable]          ;mask off top 4 bits if at 4bpp
        mov     al, ah                     ;copy colour into al - can do this as
                                           ;assume style = solid-> don't need al
        xor     ah, ah                     ;set ah to 0
        memregbase                         ;Set base for memory mapped registers
        waitshort                          ;Wait for h/w not busy
        memregwrite  fg_colour, ax         ;then set fg colour on card
                                           ;
        les     si, lpDrawMode             ;drawmode into ES:SI
        mov     di, es:[si]                ;ROP into DI
        dec     di                         ;make DI an offset from zero
        mov     al, Rop2TranslateTable[di] ;convert ROP code into hardware mix
        memregwrite  mix.foreground, al    ;set fg mix on card

;Now set up the polyline loop

        mov     cx, Count                  ;make CX the point loop counter
        sub     cx, 1                      ;decrement as n+1 pts => n lines
        jbe     PLEnd                      ;If no lines to draw get out
                                           ;
        mov     ax, ds                     ;Set ES = DS as we want to corrupt
        mov     es, ax                     ;value of DS to enable us to use
                                           ;LODSW to access our points array.
        lds     si,lpPoints                ;DS:SI points at our point array

;Process each line in turn calculating the Bresenham parameters and passing
;them to the hardware to draw the required line.
;We will set the pixel op code value to 05018020h
;Bg source         = Bg colour
;Fg source         = Fg colour
;Step fn           = line draw write
;Source pixel map  = not set
;Dest pixel map    = Map A
;Pattern pixel map = fg ( fixed )
;Mask map          = disabled
;Drawing Mode      = Last pel null
;Octant            = 0  ( we will set this, if necessary, later )

Public PLLoop
PLLoop:

        push    cx                         ;Save loop counter
        mov     ecx, PIXOP_LINEDRAW        ;Set ECX to required pixel op code
        or      ecx, es:[ScissorEnable]    ;<01> Enable mask map if required
                                           ;
        lodsw                              ;get starting X
        mov     X1, ax                     ;into X1
        lodsw                              ;get starting Y
        mov     Y1, ax                     ;into Y1
        mov     ax, word ptr [si]          ;Load ending X and Y coords into
        mov     X2, ax                     ;X2 and Y2 respectively
        mov     ax, word ptr [si+2]        ;We must 'look ahead' to get them
        mov     Y2, ax                     ;as we will need to lodsw them next
                                           ;time round the loop.
                                           ;
        cmp     X2, INTERP_LOW             ;Ending x < INTERP_LOW ?
        jl      X2Negative                 ;
        cmp     X1, INTERP_LOW             ;Starting x < INTERP_LOW ?
        jl      X1Negative                 ;
                                           ;
Public XCoordsInterpolated                       ;Jump back to here if successfull
XCoordsInterpolated:                       ;Jump back to here if successfully
                                           ;interp'd XCoord's < -1535
        cmp     Y2, INTERP_LOW             ;Ending y < INTERP_LOW ?
        jl      Y2Negative                 ;
        cmp     Y1, INTERP_LOW             ;Starting y < INTERP_LOW ?
        jl      Y1Negative                 ;
                                           ;
Public NegCoordsOK                               ;This is the return point from th
NegCoordsOK:                               ;This is the return point from the
                                           ;code to handle negative coords
                                           ;
                                           ;INTERP_HIGH= 2560 ( = 2.5k )
        cmp     X1, INTERP_HIGH            ;Starting x > INTERP_HIGH ?
        jg      CoordinateError            ;
        cmp     X2, INTERP_HIGH            ;Ending x > INTERP_HIGH ?
        jg      CoordinateError            ;
        cmp     Y1, INTERP_HIGH            ;Starting y > INTERP_HIGH ?
        jg      CoordinateError            ;
        cmp     Y2, INTERP_HIGH            ;Ending y > INTERP_HIGH ?
        jg      CoordinateError            ;

;This is the point where we will return from the error processing if we have
;a line to draw after interpolation to bring the coordinates down to size.

Public CoordinatesOK
CoordinatesOK:

        xor     dx, dx                     ;Initial error term for line draw
        mov     di, X2                     ;
        sub     di, X1                     ;DI = delta X
        jns     short DeltaXPositive       ;If DI < 0
        or      cl, oct_dx_bit             ;THEN Set octant information
        neg     di                         ;make DI positive

Public DeltaXPositive
DeltaXPositive:

        mov     ax, Y2                     ;
        sub     ax, Y1                     ;AX = delta Y
        jns     short DeltaYPositive       ;IF AX < 0
        or      cl, oct_dy_bit             ;THEN set octant information
        mov     dx, MINUS_ONE              ; - set initial error term to -1
        neg     ax                         ; - and make AX positive

Public DeltaYPositive
DeltaYPositive:

        cmp     di, ax                     ;Is Y the major axis?
        jae     short XIsMajor             ;No so continue
        or      cl, oct_dz_bit             ;Update octant information
        xchg    di, ax                     ;

Public XIsMajor                                  ;DI contains major axis, AX mino
XIsMajor:                                  ;DI contains major axis, AX minor

        shl     ax, 1                      ;Double minor axis
        waitshort                          ;
        memregwrite  bres_k1, ax           ;Copy into K1 parameter register
        sub     ax, di                     ;Subtract major from twice minor
        add     dx, ax                     ;Add to the error term
        memregwrite  bres_error, dx        ;Copy into error term register
        sub     ax, di                     ;Now AX = 2 * ( minor - major )
        memregwrite  bres_k2, ax           ;Copy into K2 parameter register
        memregwrite  dim1, di              ;Copy major axis into steps register
        mov     ax, X1                     ;
        mov     dx, Y1                     ;
        memregwrite  dest_map.xcoord, ax   ;Set starting coords on card
        memregwrite  dest_map.ycoord, dx   ;
        memregwrite  pixel_op, ecx         ;Send out the pixel op and draw line

Public NoLineToDraw
NoLineToDraw:

        pop     cx                         ;Restore loop counter
        dec     cx                         ;
        jnz     PLLoop                     ;If more lines to draw go do them
        jmp     PLEnd                      ;otherwise get out

;------------------------------------------------------------------------------

Public X2Negative
X2Negative:
        mov     ax, X2                     ;Here X2 < -1
        cmp     X1, ax                     ;If X1 <= X2 < -1
        jle     short NoLineToDraw         ;then we can get out now
        cCall   SwapCoords                 ;otherwise swap X1 and X2
                                           ;
Public X1Negative                                ;Here we know that X1 <= X
X1Negative:                                ;Here we know that X1 <= X2
        cmp     X2, INTERP_LOW             ;If X2 < -1 have no line to draw
        jl      short NoLineToDraw         ;so get out now
        mov     sInterpPoint, INTERP_LOW   ;otherwise interpolate to X1
        mov     ax, X1                     ;
        mov     sTempXCoord, ax            ;Preserve original X1 Y1
        mov     ax, Y1                     ;in case we wish to restore them
        mov     sTempYCoord, ax            ;
        cCall   InterpolateInX             ;with -1 as the interpolation point
                                           ;( to ensure that last pell null
                                           ;lines are drawn correctly )
        cmp     Y1, INTERP_LOW             ;
        jge     short AcceptXInterp        ;If Y1 was < -1 before the
        cmp     sTempYCoord, INTERP_LOW    ;interpolation and has remained
        jge     short AcceptXInterp        ;< -1 despite the interpolation we
        mov     ax, sTempXCoord            ;must restore the original coords
        mov     X1, ax                     ;and interpolate in Y instead.
        mov     ax, sTempYCoord            ;This removes the possibility of an
        mov     Y1, ax                     ;unnecessary double interpolation.
                                           ;
Public AcceptXInterp
AcceptXInterp:
        jmp     XCoordsInterpolated        ;Return with interpolated X coords.
                                           ;
Public Y2Negative
Y2Negative:                                ;
        mov     ax, Y2                     ;Here Y2 < -1
        cmp     Y1, ax                     ;If Y1 <= Y2 < -1
        jle     short NoLineToDraw         ;then we can get out now
        cCall   SwapCoords                 ;otherwise swap Y1 and Y2
                                           ;
Public Y1Negative                                ;Here we know that Y1 <= Y
Y1Negative:                                ;Here we know that Y1 <= Y2
        cmp     Y2, INTERP_LOW             ;If Y2 < -1 have no line to draw
        jl      short NoLineToDraw         ;so get out now
        mov     sInterpPoint, INTERP_LOW   ;otherwise interpolate Y1
        cCall   InterpolateInY             ;with -1 as the interpolation point
                                           ;
        jmp     NegCoordsOK                ;Go back to main code having dealt
                                           ;with negative coordinates.

;------------------------------------------------------------------------------


; <03< MJC WAS trying to access these through the data segment, which he
; <03< didn't have access to. I've copied these into the code segment
; <03< because no one else uses them anyhow!!

CoordErrorTransTable  db   0, 4, 3, 0, 2, 6, 8, 0, 1, 7, 5, 0, 0, 0, 0, 0
                                                                        ; <03<
;Indexes into the above table will specify entries in the following table
                                                                        ; <03<
ErrorJumpTable        label word                                        ; <03<
                      dw   Offset NothingToDo     ;0                    ; <03<
                      dw   Offset JustX1          ;1                    ; <03<
                      dw   Offset JustX2          ;2                    ; <03<
                      dw   Offset JustY1          ;3                    ; <03<
                      dw   Offset JustY2          ;4                    ; <03<
                      dw   Offset X1andY1         ;5                    ; <03<
                      dw   Offset X2andY2         ;6                    ; <03<
                      dw   Offset X1andY2         ;7                    ; <03<
                      dw   Offset X2andY1         ;8                    ; <03<

Public CoordinateError
CoordinateError:

        mov     sInterpPoint, INTERP_HIGH  ;Set interp point to INTERP_HIGH
        xor     di, di                     ;DI will be index into error table
        cmp     X1, INTERP_HIGH            ;Starting x > INTERP_HIGH ?
        jle     short TestX2               ;if not go and test X2
        or      di, 1000b                  ;set bit to indicate X1 too big

Public TestX2
TestX2:
        cmp     X2, INTERP_HIGH            ;Ending x > INTERP_HIGH ?
        jle     short TestY1               ;if not go and test Y1
        or      di, 0100b                  ;Set bit to indicate X2 too big

Public TestY1
TestY1:
        cmp     Y1, INTERP_HIGH            ;Starting y > INTERP_HIGH ?
        jle     short TestY2               ;if not go and test Y2
        or      di, 0010b                  ;Set bit to indicate Y1 too big

Public TestY2
TestY2:
        cmp     Y2, INTERP_HIGH            ;Ending y > INTERP_HIGH ?
        jle     short TestingDone          ;if not we have finished testing
        or      di, 0001b                  ;Set bit to indicate Y2 too big

Public TestingDone
TestingDone:

;At this stage we have encoded which of the coordinates have exceeded the upper
;interpolation limit.  We now use a translate table to jump to the appropriate
;piece of code to deal with these excessive coordinates.

       movzx    eax, cs:CoordErrorTransTable[di]                ; <03<
       mov      di,  cs:[ ErrorJumpTable + eax * 2 ]            ; <03<
       jmp      di                         ;Go execute relevant error code

;The following nine labels are called by the above jump table.

Public NothingToDo                               ;Here all of the line lies outsid
NothingToDo:                               ;Here all of the line lies outside
                                           ;the area we can draw into so we
       jmp      NoLineToDraw               ;just get out now.

;------------------------------------------------------------------------------

Public JustX2                                   ;All we need to do is interp. X
JustX2:                                    ;All we need to do is interp. X2
                                           ;
        cCall   SwapCoords                 ;( X1, Y1 ) <-> ( X2, Y2 )
                                           ;
Public JustX1                                    ;All we need to do is interp. X
JustX1:                                    ;All we need to do is interp. X1
                                           ;
        cCall   InterpolateInX             ;Do the interpolation
        jmp     CoordinatesOK              ;Go and draw line with new coords

;------------------------------------------------------------------------------

Public JustY2                                    ;All we need to do is interp. Y
JustY2:                                    ;All we need to do is interp. Y2
                                           ;
        cCall   SwapCoords                 ;( X1, Y1 ) <-> ( X2, Y2 )
                                           ;
Public JustY1                                    ;All we need to do is interp. Y
JustY1:                                    ;All we need to do is interp. Y1
                                           ;
        cCall   InterpolateInY             ;Go do the interpolation
        jmp     CoordinatesOK              ;Go draw the line with new coords

;------------------------------------------------------------------------------

Public X2andY2                                   ;Need to interp. both X2 and Y
X2andY2:                                   ;Need to interp. both X2 and Y2
                                           ;
        cCall   SwapCoords                 ;( X1, Y1 ) <-> ( X2, Y2 )
                                           ;
Public X1andY1                                   ;Need to interp. both X1 and Y
X1andY1:                                   ;Need to interp. both X1 and Y1
                                           ;
        mov     ax, X1                     ;
        mov     sTempXCoord, ax            ;Save X1, Y1 in case we need to do
        mov     ax, Y1                     ;two interpolations.
        mov     sTempYCoord, ax            ;
        cCall   InterpolateInX             ;Interpolate in X direction
        cmp     Y1, INTERP_HIGH            ;Are we done yet? - if interpolated
                                           ;Y is > INTERP_HIGH then we need to
                                           ;interp. in Y instead of X.
        jle     short DoneInterpolatingX1Y1;
        mov     ax, sTempXCoord            ;No first attempt didn't work
        mov     X1, ax                     ;so restore original coords
        mov     ax, sTempYCoord            ;and interp. once more
        mov     Y1, ax                     ;
        cCall   InterpolateInY             ;Do interp. in Y direction

Public DoneInterpolatingX1Y1
DoneInterpolatingX1Y1:

        jmp     CoordinatesOK              ;Go draw line with new coords

;------------------------------------------------------------------------------

Public X1andY2                                   ;Need to interp both X1 and Y
X1andY2:                                   ;Need to interp both X1 and Y2
                                           ;
        mov     ax, X1                     ;
        mov     sTempXCoord, ax            ;Save X1, Y1 in case we need to do
        mov     ax, Y1                     ;two interpolations.
        mov     sTempYCoord, ax            ;
        cCall   InterpolateInX             ;Interpolate in X direction
        cmp     Y1, INTERP_HIGH            ;Are we done yet? - if interpolated
                                           ;Y is > INTERP_HIGH then we can
        ja      NoLineToDraw               ;give up now and get out.
                                           ;Here X1, Y1 contain interp. values
        mov     ax, sTempXCoord            ;
        xchg    ax, X2                     ;Shuffle values to ensure that
        xchg    ax, X1                     ;next interpolation is done wrt
        mov     sTempXCoord, ax            ;the original X1,Y1 and X2,Y2
        mov     ax, sTempYCoord            ;but being careful to store the
        xchg    ax, Y2                     ;already interpolated values in
        xchg    ax, Y1                     ;the temporary variables.
        mov     sTempYCoord, ax            ;
        cCall   InterpolateInY             ;Do interp. in Y direction
        mov     ax, sTempXCoord            ;
        mov     X2, ax                     ;Restore result of first interp.
        mov     ax, sTempYCoord            ;into X2 and Y2 before returning
        mov     Y2, ax                     ;to draw the line.
                                           ;
        jmp     CoordinatesOK              ;Go draw line with new coords

;------------------------------------------------------------------------------

Public X2andY1                                   ;Need to interp. both X2 and Y
X2andY1:                                   ;Need to interp. both X2 and Y1
                                           ;
        mov     ax, X1                     ;
        mov     sTempXCoord, ax            ;Save X1, Y1 in case we need to do
        mov     ax, Y1                     ;two interpolations.
        mov     sTempYCoord, ax            ;
        cCall   InterpolateInY             ;Interpolate in Y direction
        cmp     X1, INTERP_HIGH            ;Are we done yet ? - if interpolated
                                           ;X is > INTERP_HIGH then we can
        ja      NoLineToDraw               ;give up now and get out.
                                           ;Here X1, Y1 contain interp. values
        mov     ax, sTempXCoord            ;
        xchg    ax, X2                     ;Shuffle values to ensure that
        xchg    ax, X1                     ;next interpolation is done wrt
        mov     sTempXCoord, ax            ;the original X1,Y1 and X2,Y2
        mov     ax, sTempYCoord            ;but being careful to store the
        xchg    ax, Y2                     ;already interpolated values in
        xchg    ax, Y1                     ;the temporary variables.
        mov     sTempYCoord, ax            ;
        cCall   InterpolateInX             ;Do interp. in Y direction
        mov     ax, sTempXCoord            ;
        mov     X2, ax                     ;Restore result of first interp.
        mov     ax, sTempYCoord            ;into X2 and Y2 before returning
        mov     Y2, ax                     ;to draw the line.
                                           ;
        jmp     CoordinatesOK              ;Go draw line with new coords

;------------------------------------------------------------------------------

Public PLEnd
PLEnd:

        pop     ds                         ;Restore data segment
;        mov     ScissorEnable, 0           ;Reset scissor enable flag
cEnd

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*      SwapCoords
;/* Routine Type:
;/*      private
;/* Purpose:
;/*     To exchange ( X1, Y1 ) with ( X2, Y2 )
;/*     Furthermore if we were drawing 'last pell null' we must now draw
;/*     'first pel null'.  To achieve this we simply XOR CL ( which currently
;/*     holds the bottom 8 bits of the pixel operation with 30h which will
;/*     flip the state.
;/* Variables:
;/*     X1, X2, Y1, Y2
;/* Stack Variables:
;/*     None
;/* Assumptions:
;/*     None
;/*
;/*----------------------------------------------------------------------
cProc   SwapCoords
cBegin

        mov     ax, X1                     ;
        xchg    ax, X2                     ;
        mov     X1, ax                     ;Put point to be interpolated into
        mov     ax, Y1                     ;X1, Y1
        xchg    ax, Y2                     ;
        mov     Y1, ax                     ;
        xor     cl, 30h                    ;Flip first/last pell null flag

cEnd


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*      InterpolateInX
;/* Routine Type:
;/*      Local
;/* Purpose:
;/*     To interpolate in X direction
;/* Variables:
;/*     X1, X2, Y1, Y2
;/* Stack Variables:
;/*     None
;/* Assumptions:
;/*             This procedure assumes that the point to be interpolated
;/*             is specified by ( X1, Y1 ) and that the interpolation
;/*             point is given by sInterpPoint.
;/*
;/*----------------------------------------------------------------------
cProc   InterpolateInX
cBegin

        push    ecx                        ;Preserve PixOp value as we need to
                                           ;use the ECX register
        movsx   edi, Y1                    ;
        movsx   eax, Y2                    ;
        sub     edi, eax                   ;edi contains deltaY
        movsx   eax, X1                    ;
        sub     eax, sInterpPoint          ;EAX = X1 - ( sInterpPoint )
        imul    edi                        ;edx:eax=( X1-sInterpPoint )(deltaY)
        movsx   edi, X1                    ;
        movsx   ecx, X2                    ;
        sub     edi, ecx                   ;edi contains delta X
        idiv    edi                        ;divide EDX:EAX by deltaX
        shl     edx, 1                     ;EDX = 2 * remainder
        test    edx, 80000000h             ;Test to see if remainder is +ve
        jns     short RemainderPositiveX   ;if so then do nothing
        neg     edx                        ;otherwise negate remainder
                                           ;
RemainderPositiveX:
        test    edi, 80000000h             ;Test to see if divisor is +ve
        jns     short DivisorPositiveX     ;if so then do nothing
        neg     edi                        ;otherwise negate divisor
                                           ;
DivisorPositiveX:
        cmp     edx, edi                   ;If ( 2*remainder ) < divisor
        jb      short RoundDownX           ;THEN don't do anything
                                           ;
        test    eax, 80000000h             ;ELSE
        jns     short QuotientPositiveX    ;  IF EAX < 0
        sub     eax, 1                     ;  Then sub 1 to inc eax's modulus
        jmp     short RoundDownX           ;  and go update X1, Y1
                                           ;
QuotientPositiveX:
        add     eax, 1                     ;  else add one to inc eax's modulus
                                           ;
RoundDownX:
        sub     Y1, ax                     ;set Y1 to interpolated value
        mov     eax, sInterpPoint          ;
        mov     X1, ax                     ;set X1 to sInterpPoint which can
                                           ;only be a 16 bit value
        pop     ecx                        ;Restore PixelOp value

cEnd


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*      InterpolateInY
;/* Routine Type:
;/*
;/* Purpose:
;/*     To interpolate in Y direction
;/* Variables:
;/*     X1, X2, Y1, Y2
;/* Stack Variables:
;/*     None
;/* Assumptions:
;/*             This procedure assumes that the point to be interpolated
;/*             is specified by ( X1, Y1 ) and that the interpolation
;/*             point is given in sInterpPoint.
;/*
;/*----------------------------------------------------------------------
cProc   InterpolateInY
cBegin

        push    ecx                        ;Preserve PixOp value as we need to
                                           ;use the ECX register
        movsx   edi, X1                    ;
        movsx   eax, X2                    ;
        sub     edi, eax                   ;edi contains deltaX
        movsx   eax, Y1                    ;
        sub     eax, sInterpPoint          ;EAX = Y1 - ( sInterpPoint )
        imul    edi                        ;edx:eax=( Y1-sInterpPoint )(deltaX)
        movsx   edi, Y1                    ;
        movsx   ecx, Y2                    ;
        sub     edi, ecx                   ;edi contains deltaY
        idiv    edi                        ;divide EDX:EAX by deltaY
        shl     edx, 1                     ;EDX = 2 * remainder
        test    edx, 80000000h             ;Test to see if remainder is +ve
        jns     short RemainderPositiveY   ;if so then do nothing
        neg     edx                        ;otherwise negate remainder
                                           ;
RemainderPositiveY:
        test    edi, 80000000h             ;Test to see if divisor is +ve
        jns     short DivisorPositiveY     ;if so then do nothing
        neg     edi                        ;otherwise negate divisor
                                           ;
DivisorPositiveY:
        cmp     edx, edi                   ;If ( 2*remainder ) < divisor
        jb      short RoundDownY           ;THEN don't do anything
                                           ;
        test    eax, 80000000h             ;ELSE
        jns     short QuotientPositiveY    ;  IF EAX < 0
        sub     eax, 1                     ;  Then sub 1 to inc eax's modulus
        jmp     short RoundDownY           ;  and go update X1, Y1
                                           ;
QuotientPositiveY:
        add     eax, 1                     ;  else add 1 to inc eax's modulus
                                           ;
RoundDownY:
        sub     X1, ax                     ;set X1 to interpolated value
        mov     eax, sInterpPoint          ;
        mov     Y1, ax                     ;set Y1 to sInterpPoint which can
                                           ;only be a 16 bit value
        pop     ecx                        ;Restore PixelOp value

cEnd

sEnd            OutputSeg
end
