;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: OUTPUT.ASM                                                      ;
;                                                                        ;
;  This module contains functions associated with the windows output     ;
;  command. The following routines are defined here:                     ;
;                                                                        ;
;  Output()     -           - Dispatcher for output commands             ;
;  LoadPlane4() -           - Load 4 BPP routines                        ;
;  LoadPlane8() -           - Load 8 BPP routines                        ;
;------------------------------------------------------------------------;
;  03/07/91 - Cleanup - JGL                                              ;
;  03/26/91 - Fixed UAE error - MAD                                      ;
;  03/27/91 - Changed to generic upload_brush           - MAD            ;
;  04/03/91 - Upload brush fix for hatched              - MAD            ;
;  04/03/91 - Fixed Pen to Alter Mono Pen Colors        - MAD            ;
;  04/04/91 - Reset cliprect in abort/null cases of polygon/.......mda   ;
;  04/04/91 - Modified to call ScanLine for Begin&End   - MAD            ;
;  04/10/91 - Moved upload_brush to its own module      - JGL            ;
;  04/10/91 - Pathed to call MemScanline                - MAD            ;
;  04/19/91 - Fixed bug in polygon overflow             - MAD            ;
;------------------------------------------------------------------------;
break_symdeb    equ     0
.286c
;
.xlist
incOutput       equ     0ffh                    ;for GDIDEFS inclusion
incDrawMode     equ     1
include         debug.inc
include         cmacros.inc
incLogical equ  1
include         gdidefs.inc
include         tiga.inc
include         externs.inc
.list

TRANSPARENT     equ     1
externFP TranslateBrush         ;'on-the-fly' translation of brush
externFP TranslatePen           ;'on-the-fly' translation of pen
externFP TranslateTextColor     ;'on-the-fly' translation of textcol

;------------------------------------------------------------------------;
;  LoadPlane4() - Segment load routine. In order to obtain the segment   ;
;  of an item in Plane4Seg, we must call this routine and return its CS  ;
;  in SI.                                                                ;
;------------------------------------------------------------------------;
createSeg _PLANE4,Plane4Seg,word,public,CODE
sBegin  Plane4Seg
cProc   LoadPlane4,<FAR,PUBLIC>
cBegin  <nogen>
        mov     si,cs                   
        retf
cEnd    <nogen>
sEnd    Plane4Seg
;
;------------------------------------------------------------------------;
;  LoadPlane8() - Segment load routine. In order to obtain the segment   ;
;  of an item in Plane8Seg, we must call this routine and return its CS  ;
;  in SI.                                                                ;
;------------------------------------------------------------------------;
createSeg _PLANE8,Plane8Seg,word,public,CODE
sBegin  Plane8Seg
cProc   LoadPlane8,<FAR,PUBLIC>
cBegin  <nogen>
        mov     si,cs                   
        retf
cEnd    <nogen>
sEnd    Plane8Seg
;
sBegin  Code
assumes cs,Code
assumes ds,Data
externB BitSwapTable    ;1BPP swizzle table                
externW         _cstods                         ;in BITBLT.ASM
;
externNP    NewScanline
externNP    MemScanline
externNP    MemoryPolyline                  
externNP    Polylines
externNP    upload_brush

public  Rop2TranslateTable
Rop2TranslateTable      label   byte
            db      03
            db      07
            db      11
            db      15
            db      02
            db      06
            db      10
            db      14
            db      01
            db      05
            db      09
            db      13
            db      00
            db      04
            db      08
            db      12

;------------------------------------------------------------------------;
;  output - This is the main output handler.                             ;
;------------------------------------------------------------------------;
cProc   Output,<FAR,PUBLIC>,<si,di>
include output.inc                      ;include stack definitions
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_output
        int     10h
        pop     ax
endif

if      break_symdeb
	int	1
endif
        mov     eLastOp,OP_OUTPUT

;------------------------------------------------------------------------;
;  If palette has been modified, and the destination bitmap is the       ;
;  screen, then translate brushes and pens. This only occurs at 8 bits   ;
;  per pixel.                                                            ;
;------------------------------------------------------------------------;
        cmp     PaletteModified,0ffh    ;q: was palette modified ?
        jnz     no_translation_needed   ;n: skip color translation
        push    ds                      ;save our ds
        lds     si,lpDstDev             ;get ptr to destination device
        lodsw                           ;get device type
        pop     ds                      ;rstr our ds
        or      ax,ax                   ;q: is destination screen?
        jz      no_translation_needed   ;n: no translation needed
;------------------------------------------------------------------------;
;  Translation required. Do the brush, pen, and drawmode colors          ;
;------------------------------------------------------------------------;
        arg     lpPBrush
        cCall   TranslateBrush          ;translate the brush
        mov     seg_lpPBrush,dx
        mov     off_lpPBrush,ax         ;load the local brush pointer
;
        arg     lpPPen
        cCall   TranslatePen            ;translate the pen
        mov     seg_lpPPen,dx
        mov     off_lpPPen,ax           ;load the local pen pointer
;
        arg     lpDrawMode
        cCall   TranslateTextColor      ;translate fg/bg colors
        mov     seg_lpDrawMode,dx
        mov     off_lpDrawMode,ax       ;load the local pen pointer
no_translation_needed:
        cld                             ;set direction forward
        mov     al,ePSize               ;get PSIZE before DS is wrecked
        mov     LocalBoardColourFormat,al       
        mov     dx,ds                   ;save our DS (= Data)
        lds     si,lpDstDev             ;get destination PDEVICE struct.
        assumes ds,nothing
        mov     ax,word ptr [si].bmType 
        mov     bl,byte ptr [si].bmBitsPixel
        mov     DstColourFormat,bl      ;save it for memory draws
        mov     ds,dx                   ;(restore saved DS)
        assumes ds,Data
;
        or      ax,ax                   ;q: dstbm main memory?
        jnz     BoardOutput             ;n: dstbm is screen
;------------------------------------------------------------------------;
;  Destination bitmap is memory                                          ;
;------------------------------------------------------------------------;
MemoryOutput:
        cmp     Style,OS_SCANLINES
        jz      mscanlines
        cmp     Style,OS_BEGINNSCAN
        jz      mscanlines
        cmp     Style,OS_ENDNSCAN
        jne     not_mscanlines
mscanlines:
        cCall   MemScanline
        mov     ax,1                    ;return success code
        jmp     OutputExit
not_mscanlines:
        cmp     Style,OS_POLYLINE
        jne     not_mpolyline
        cCall   MemoryPolyline          ;go do the polyline
        mov     ax,1                    ;return success code
        jmp     OutputExit
not_mpolyline:
        mov     ax,-1
        jmp     OutputExit
;------------------------------------------------------------------------;
;  Destination bitmap is the screen                                      ;
;------------------------------------------------------------------------;
public  BoardOutput
BoardOutput:
        cmp     Style,OS_SCANLINES
        jz      bscanlines
        cmp     Style,OS_BEGINNSCAN
        jz      bscanlines
        cmp     Style,OS_ENDNSCAN
        jne     not_bscanlines
bscanlines:
        cCall   NewScanline
        mov     ax,1                    ;return success code
        jmp     OutputExit
not_bscanlines:
        cmp     Style,OS_POLYGON        ;don't do anything if not 
        jbe     in_range                ;if not in our support range
        mov     ax,-1
        jmp     OutputExit
in_range:
        cmp     seg_lpClipRect,0        ;q: valid clipping rectangle?
        je      OTBNoCliprect           ;n: don't clip
;------------------------------------------------------------------------;
;  Clipping is enabled, call the engine setcliprect function, which      ;
;  instructs the engine to clip on the next call. 
;------------------------------------------------------------------------;
        push    ds                      ;save our DS
        lds     si,lpClipRect           ;get ptr to clip rect
        lodsw                           
        mov     dx,ax                   ;X1 -> DX    
        lodsw                           
        mov     cx,ax                   ;Y1 -> CX
        lodsw                           
        mov     bx,ax                   ;X2 -> BX
        lodsw                           ;Y2 -> AX
        or      bx,bx                   ;q: X2 zero?
        jz      end_x_ok                ;y: don't adjust
        dec     bx                      ;n: make X2 inclusive
end_x_ok:
        or      ax,ax                   ;q: Y2 zero?
        jz      end_y_ok                ;y: don't adjust
        dec     ax                      ;n: make inclusive
end_y_ok:
        pop     ds                      ;restore saved DS
        cmp     bx,dx                   ;q: X1 > X2?
        jb      OTBExitPoint            ;y: empty cliprect
        cmp     ax,cx                   ;q: Y1 > Y2?
        jb      OTBExitPoint            ;y: empty cliprect
        push    ax                      ;send the clip rectangle
        push    bx                      
        push    cx                      
        push    dx                      
        push    4                       ;send argument length = 4
        push    SetClippingRect         ;send command
        cCall   _dm_cmd                 
        add     sp,12                   ;fix the stack
OTBNoCliprect:
;------------------------------------------------------------------------;
;  Do some common preliminaries, such as setting the ROP and drawmode    ;
;  colors.                                                               ;          
;------------------------------------------------------------------------;
        call    do_prelim
;
        mov     dx,Style                ;get type of figure to draw
        cmp     dl,OS_POLYLINE          ;is it a polyline?
        jne     OTBNotPolylines   
        cCall   Polylines               ;go do polyline
OTBExitPoint:
        jmp     OTBGoodExit             ;and get out
OTBNotPolylines:
        cmp     dl,OS_POLYGON           ;does he want a polygon?
        jne     OTBNotPolygon
        call    Polygon
        jmp     OTBGoodExit             ;and get out
OTBNotPolygon:
        cmp     dl,OS_ELLIPSE           ;does he want an ellipse?
        jne     OTBNotEllipse           ;no
        call    Ellipse
        jmp     OTBGoodExit             ;and get out
OTBNotEllipse:
OTBFailure:
        mov     ax,-1
        jmp     OutputExit

;------------------------------------------------------------------------;
;  Polygon Routine                                                       ;
;------------------------------------------------------------------------;
Polygon proc    near
        mov     ax,Count
        cmp     ax,1000/4               ;at most 256 vertices will 
        jbe     no_overflow             ;it will fit, use comm buffer

        push    -1
        sub     sp,6
        push    4                       ;send argument length = 4
        push    SetClippingRect         ;send command
        cCall   _dm_cmd                 
        add     sp,12                   ;fix the stack

        mov     ax,-1
        add     sp,2
        jmp     OutputExit
no_overflow:        
        push    seg_lpPoints            ;send address of vertices
        push    off_lpPoints            
        shl     ax,2                    ;get nbr of bytes in array
        push    ax                      ;send this
        push    1                       ;send nbr of pointers in cmd
        call    outcommon
        push    6
        mov     dx,OutputPolygon        ;get the command
        push    dx                      ;send it
        cCall   _dm_pcmd                        
        add     sp,24
        ret
Polygon endp

;------------------------------------------------------------------------;
;  Ellipse Routine                                                       ;
;------------------------------------------------------------------------;
public  Ellipse
Ellipse proc near
if      break_symdeb
        int     1
endif
        lds     si,lpPoints             ;DS:SI points to point array
        assumes ds,nothing
        lodsw                           ;get DstxOrg
        mov     dx,ax                   ;into DX
        lodsw                           ;get DstyOrg
        mov     cx,ax                   ;into CX
;------------------------------------------------------------------------;
;  Ending X & Y are one larger than desired. So don't inc for the extent ;
;------------------------------------------------------------------------;
        lodsw                           ;get xExt into AX
        sub     ax,dx                   
        mov     bx,ax                   ;into BX
        lodsw                           ;get yExt into AX
        sub     ax,cx                   
        push    ax                      ;send yExt to board
        push    bx                      ;send xExt to board
        push    cx                      ;send DstyOrg to board
        push    dx                      ;send DstxOrg to board
        call    outcommon
        push    10
        mov     dx,OutputEllipse        ;get the command
        push    dx                      ;send it
        cCall   _dm_cmd                 
        add     sp,24
        ret
Ellipse endp

;--------------------------------------------------------/----------------;
;  Routine to send all the common parameters associated with filled      ;
;  figures.                                                              ;
;------------------------------------------------------------------------;
outcommon    proc    near
        pop     ax
        mov     OutputFillParamSize,ax  ;save ret address     
        lds     si,lpPBrush             ;get the brush into DS:SI
        mov     ax,ds                   
        or      ax,si                   ;is there a brush?
        jz      OutputNoBrush           ;nope, continue
        les     di,lpDstDev
        mov     cx,ForegroundColour
        mov     dx,BackgroundColour
        call    upload_brush
        mov     bh,bl
        shl     bh,1
        or      BrushPenFlags,bh
OutputNoBrush:
        push    dx                      ; push background color
        push    cx                      ; push foreground color
OutputFilledPenSetup:
        mov     bl,BrushPenFlags        ;get the flags
        xor     bh,bh                   ;assume no pen
        lds     si,lpPPen               ;get the pen into DS:SI
        mov     ax,ds                   
        or      ax,si                   ;is there any pen?
        jz      OFPSSendPen             ;nope, just go send nonesense
        lodsb                           ;get the pen's pattern
        mov     bh,al                   
        mov     cx,BackgroundColour     ;CX = Background
        mov     ax,ds:[si]              ;AX = Foreground
        test    bl,DEST_NOT_MONO        ;If dest is not mono
        jnz     OFPSSendPen             ;    then no color games
        or      ax,ax                   ;If pen is solid black
        jz      fcolor_black            ;    then no color games
        mov     ax,-1                   ;Change pen to white
fcolor_black:
        or      cx,cx                   ;If Background is solid black
        jz      OFPSSendPen             ;    then no color games
        mov     cx,-1                   ;Change it to white
OFPSSendPen:
        push    cx                      ;send background
        push    ax                      ;send foreground
        push    bx                      ;send flags and pen style
        push    lRop2                    
        mov     ax,OutputFillParamSize  ;get return address
        push    ax                      ;restore it on stack
        ret 
outcommon  endp

public  OTBGoodExit
OTBGoodExit:
        assumes ds,nothing
        mov     ax,1                    ;return success code
OutputExit:
;At this point, AX has either 1 (success code) or -1 if a failure.
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd

;------------------------------------------------------------------------;
;  do_prelim() - do some common preliminaries:                           ;
;    1. Initialize 340 flags DSTBM bit and transparent/opaque bit        ;          
;    2. Xlate Rop2 to 340PPOP and save in lRop                           ;          
;    3. Get fg/bg colors out of drawmode struct                          ;          
;------------------------------------------------------------------------;
public  do_prelim
do_prelim       proc    near    
        mov     BrushPenFlags,0         ;clear flags
        les     di,lpDstDev             ;get ptr to dst device
        mov     al,es:[di].bmBitsPixel  ;get psize
        cmp     al,1                    ;q: dst mono?
        je      dest_format_set         ;y: all set
        or      BrushPenFlags,DEST_NOT_MONO ;n: indicate color dst
dest_format_set:
        les     di,lpDrawMode           ;get ptr to drawmode struct 
        mov     ax,es:[di].Rop2         ;get drawmode->Rop2 (1-16)
        dec     ax                      ;make Rop2 start at 0
        mov     bx,OFFSET Rop2TranslateTable
        xlat    cs:Rop2TranslateTable   ;xlate Rop2 to 340 PPOP
        mov     lRop2,ax                ;save it
        mov     bl,byte ptr es:[di].bkMode ;get drawmode->bkmode
        and     bl,TRANSPARENT          ;set bit 0 if transparent
        or      BrushPenFlags,bl        ;save it
        mov     ax,word ptr es:[di].bkColor ;get drawmode->bkColor
        mov     BackgroundColour,ax     ;save it
        mov     ax,word ptr es:[di].TextColor    ;get drawmode->TextColor
        mov     ForegroundColour,ax     ;save it
        ret
do_prelim       endp

sEnd    Code
end
