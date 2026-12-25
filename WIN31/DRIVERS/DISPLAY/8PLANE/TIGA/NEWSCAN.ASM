;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: NEWSCAN.ASM                                                     ;
;                                                                        ;
;  This module handles the Scanlines component of the Output cmd for     ;
;  both board and memory. The following routines are defined here:       ;
;                                                                        ;
;  OutputDummy -                                                         ;
;  NewScanline -                                                         ;
;                                                                        ;
;------------------------------------------------------------------------;
;  03/07/91 - Cleanup, remove refs to savescreen - JGL                   ;
;  03/27/91 - Changed to call new upload_brush                    - MAD  ;
;  04/03/91 - Fixed to Alter Mono Pen Colors                      - MAD  ;
;  04/04/91 - Fixed to use Begin and End Scan                     - MAD  ;
;  04/10/91 - Added MemScanline for 8bpp Dest                     - MAD  ;
;  04/11/91 - Fixed 8bpp bug, added 1bpp Dest                     - MAD  ;
;  04/12/91 - Fixed bug in 1bpp Solid Dither Mem                  - MAD  ;
;  05/10/91 - Special Case White, Black & Nop to memory (1 & 8)   - MAD  ;
;  09/12/91 - Pen style changed to index - J.Ort                         ;
;  11/12/91 - Loop if too many scanlines - J.Ort                         ;
;  01/31/92 - Fixed '1 off' error in mono-memory scanlines        - MAD  ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
.286c
;
.xlist
include         debug.inc
include         cmacros.inc
include         tiga.inc
include         externs.inc
incOutput       equ     0ffh
incDrawMode     equ     0ffh
incLogical      equ     1
MaxScan         equ     200
include         gdidefs.inc
.list
;
sBegin  Data

externD   GspPatternBuff

InScan          db      0
SetupActive     db      0
SetupFlags      db      0
SetupAbort      db      0
SetuplRop2      dw      0
SetupPenPattern dw      0
SetupBColor     dw      0
SetupFColor     dw      0
RemainingScans  dw      0
NextSegment     dw      0
NextOffset      dw      0
sEnd    Data

externW   _cstods                 ;in COLOUR.ASM
;
page +
sBegin    Code
assumes   cs,Code
assumes   ds,Data
;
externB         Rop2TranslateTable
externW         DrawModeTbl       ;in DRAWMODE.ASM
externB         PenTranslateTable
;
externNP        do_prelim                   
externNP        upload_brush
;
;------------------------------------------------------------------------;
;  OutputDummy() - Dummy routine which allows us to use the same stack   ;
;  frame as the Output() routine.                                        ;
;------------------------------------------------------------------------;
cProc           OutputDummy,<FAR>
include         OUTPUT.INC                      ;contains stack definitions
cBegin          <nogen>
cEnd            <nogen>
 
;------------------------------------------------------------------------;
;  Scanlines() -                                                         ;
;------------------------------------------------------------------------;
cProc           NewScanline,<NEAR,PUBLIC>
cBegin
        assumes ds,Data
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_scanline
        int     10h
        pop     ax
endif
if      break_wdeb386
        int     1
endif
        mov     dssave,ds

        cmp     Style,OS_SCANLINES
        jz      real_scanline
        cmp     Style,OS_ENDNSCAN
        jz      end_scan
        mov     InScan,1
        call    SetupScanLine
        jmp     SCExit
end_scan:
        mov     InScan,0
        jmp     SCExit

real_scanline:
        les     di,lpDstDev
        lds     si,lpPoints             ;get ptr to point list
        assumes ds,nothing
        inc     si                      ;bump to Y-coordinate
        inc     si                      
        lodsw                           ;get the Y-coordinate
        mov     yCoordinate,ax
;
;  Now DS:SI is a pointer to the X-coordinate pairs, send these to TIGA:
;
        push    ds                      
        push    si                      
        mov     ds,dssave
        assumes ds,Data
        mov     cx,Count                ;get the nbr of coordinates
        dec     cx                      ;correct for coordinate which
                                        ;only contains the Y-coordinate
        shl     cx,2                    ;get nbr of bytes in point array
        cmp     cx,MaxScan
        jle     one_shot                ;Y- do them
        mov     cx,MaxScan
        jmp     one_shot
        mov     ax,cx                   ;enough room for one round of scans
        mov     cx,MaxScan                  ;N- do limit
        sub     ax,cx
        mov     RemainingScans,ax       ; save num scans for next time
        pop     ax                      ;restore offset of points
        pop     bx
        push    bx
        push    ax                      ; resave them for call
        add     ax,cx                   ;reset offset and save sef:off
        mov     NextOffset,ax
        mov     NextSegment,bx
        jmp     first_round
continue_scans:
        mov     ax,NextSegment
        push    ax
        mov     ax,NextOffset
        push    ax
        mov     cx,RemainingScans   
        mov     ax,cx                   ;enough room for one round of scans
        cmp     ax,MaxScan
        jle     one_shot                ;Y- do them
        mov     cx,MaxScan                  ;N- do limit
        sub     ax,cx
        mov     RemainingScans,ax       ; save num scans for next time
        mov     ax,NextOffset
        add     ax,cx                   ;reset offset and save sef:off
        mov     NextOffset,ax
        jmp     first_round
        
one_shot:
        mov     RemainingScans,0
first_round:
        push    cx                      ;send this to TIGA
        push    1                       ;send nbr of pointer args = 1
;
; Setup for this ScanLine
;
        mov     ds,dssave
        assumes ds,Data

        cmp     InScan,1
        jz      skip_setup
        call    SetupScanLine           ; Returns w/ES:DI->DstDev
                                        ; DS = Data
skip_setup:
        cmp     SetupAbort,0
        jz      scanline_ok
        add     sp,8
        jmp     SCExit
scanline_ok:
        mov     al,SetupFlags
        mov     BrushPenFlags,al
        mov     ax,ds:SetuplRop2
        mov     lRop2,ax
        push    SetupPenPattern
        push    SetupBColor
        push    SetupFColor

public  SCCallEngine
SCCallEngine:
        mov     ax,es:[di].bmType       ;see if we need to upload
        or      ax,ax                   ;a piece of main memory
        jz      upload_dest_bitmap
        xor     ax,ax
        mov     word ptr GspDestAddr+2,ax
        mov     word ptr GspDestAddr,ax
        jmp     call_the_gsp
upload_dest_bitmap:     
        mov     ax,yCoordinate          ;get back the yCoordinate
        xor     bx,bx                   ;BX must be zero in case we have
                                        ;a standard bitmap
        mov     cx,es:[di].bmSegmentIndex ;are we a > 64K bitmap?
        jcxz    MScStandardBitmap       ;yes, just go do regular calc
;
; At this point, AX has our Y-coordinate. We need to calculate in which 
; segment of the bitmap this scanline lies.
;
        mov     si,es:[di].bmScanSegment ;Get # scans per segment
MScHugeBitmapLoop:
        add     bx,cx                   ;add segment-to-segment inc
        sub     ax,si                   ;if AX becomes negative, we
                                        ;have reached the proper 64K
        jns     MScHugeBitmapLoop       ;Not in current segment,
                                        ;try next
        add     ax,si                   ;AX will now have Y-coordinate
                                        ;within our segment
        sub     bx,cx                   ;and BX will have adder to
                                        ;correct segment
public  MScStandardBitmap
MScStandardBitmap:
        mul     word ptr es:[di].bmWidthBytes   ;now AX has adder to start of
                                                ;our scanline in memory
        add     bx,word ptr es:[di].bmBits+2    ;get correct segment
        mov     si,word ptr es:[di].bmBits      ;get offset of bitmap start
        add     si,ax                           ;now DI points to start of
                                                ;our line in memory
        mov     word ptr HostScanAddr,si
        mov     word ptr HostScanAddr+2,bx

        mov     ax,OffScreenAddr                
        mov     dx,OffScreenAddr+2              
        mov     word ptr GspDestAddr+2,dx ;indicate where scan line 
        mov     word ptr GspDestAddr,ax ;should go in gsp memory

        xor     ax,ax
        cmp     es:[di].bmBitsPixel,1
        jne     swizzle_set
        inc     ax
swizzle_set:
        push    ax
        push    es:[di].bmWidthBytes
        push    word ptr GspDestAddr+2
        push    word ptr GspDestAddr
        push    bx                      ;push host addr
        push    si      
        cCall   _synchronize            ;send the dest scan line
        cCall   _host2gsp               ;send the bitmaps
        add     sp,12

call_the_gsp:

        push    word ptr BrushPenFlags
        push    yCoordinate             ;
        push    lRop2                   ;send the Rop
        push    word ptr GspDestAddr+2
        push    word ptr GspDestAddr
        push    8                       ;send nbr of fixed arguments
        push    OutputScanlines         ;send the command
        cCall   _dm_pcmd                ;call TIGA
        add     sp,4
        pop     ax                      ;recover GspDestAddr
        pop     dx                      ;to see if we need to upload
        add     sp,20
        mov     bx,ax
        or      bx,dx
        jz      SCExit

        les     di,lpDstDev             ;get the dest line back into
        xor     ax,ax                   ;host memory
        cmp     es:[di].bmBitsPixel,1
        jne     swizzle2_set
        inc     ax
swizzle2_set:
        push    ax
        push    es:[di].bmWidthBytes
        push    word ptr HostScanAddr+2
        push    word ptr HostScanAddr
        push    word ptr GspDestAddr+2
        push    word ptr GspDestAddr
        cCall   _synchronize            ;get the dest scan line
        cCall   _gsp2host                       
        add     sp,12
public  SCExit
SCExit:
        mov     ax,RemainingScans
        or      ax,ax
        jz      finish_scans
        jmp     continue_scans
finish_scans:
        mov     ax,1
cEnd

;
; *** Routine to Setup ScanLine Environment ***
;
public  SetupScanLine
SetupScanLine   proc    near
        assume  ds:nothing
        call    do_prelim
;Now, get the brush for the draw:
        les     di,lpDstDev
        lds     si,lpPBrush             ;get the PBRUSH into DS:SI
        mov     ax,ds                   ;get the segment address
        or      ax,si                   ;any brush passed?
        jnz     SCGetBrush              ;yes, go get it!
public  SCCheckForPen
SCCheckForPen:
;No brush was passed.  Get the pen, and see if it's a null pen:
        lds     si,lpPPen               ;get the pen into ES:SI
        mov     ax,ds                   ;get the segment address
        or      ax,si                   ;any pen passed?
        jz      SCNoPen                 ;nope, it's nonesense
public  SCGetPen
SCGetPen:
        lodsb                           ;get the pen style in AL
	mov	bx,CodeOFFSET PenTranslateTable
	xlat	cs:PenTranslateTable	;now AL has the 8 bit line pattern
        or      al,al                   ;is it a null pen?
        jz      SCNoPen                 ;yes, it's null, get out now!
        mov     ah,al                   ;send the pattern to the board
        mov     dx,ax                   ;DS = PenPattern
        or      BrushPenFlags,GSPHollow ;tell engine to use pen
        mov     ax,BackgroundColour     ;AX = Background
        mov     bx,ds:[si]              ;BX = Foreground
        test    BrushPenFlags,DEST_NOT_MONO
        jnz     color_pen
        or      ax,ax
        jz      fcolor_black
        mov     ax,-1
fcolor_black:
        or      bx,bx
        jz      color_pen
        mov     bx,-1
color_pen:
        mov     ds,dssave
        mov     ds:SetupBColor,ax       ;save background color
        mov     ds:SetupFColor,bx       ;save foreground color
        mov     ds:SetupPenPattern,dx   ;save pen pattern
        jmp     SetupExit
SCNoPen:
        mov     ds,dssave
        mov     ds:SetupAbort,1
        jmp     SetupAbortExit          ;and get out
public  SCGetBrush
SCGetBrush:
;DS:SI points to brush structure
        mov     cx,ForegroundColour
        mov     dx,BackgroundColour
        call    upload_brush
        mov     bh,bl
        shl     bh,1
        or      BrushPenFlags,bh
        cmp     bl,BS_HOLLOW
        jz      SCCheckForPen
        mov     ds,dssave
        mov     ds:SetupBColor,dx       ; send background color
        mov     ds:SetupFColor,cx       ; send foreground color
SetupExit:
        mov     ds:SetupAbort,0
        mov     al,BrushPenFlags
        mov     ds:SetupFlags,al
        mov     ax,lRop2
        mov     ds:SetuplRop2,ax
SetupAbortExit:
        ret
SetupScanLine   endp

sEnd    Code


sBegin  Data

sEnd    Data

sBegin    Code
assumes   cs,Code
assumes   ds,Data


;------------------------------------------------------------------------;
;  Memory Scanlines()                                                    ;
;------------------------------------------------------------------------;
cProc           MemScanline,<NEAR,PUBLIC>
cBegin
        assumes ds,Data

; First, detect if we're doing this scanline
        les     di,lpDstDev
        mov     al,es:[di].bmBitsPixel
        mov     DstColourFormat,al
        cmp     al,8
        jz      DoMemScan
        dec     al
        jz      DoMemScan
        jmp     NewScanline

DoMemScan:
        mov     dssave,ds

; Disregard any begin or end scan
        cmp     Style,OS_SCANLINES
        jz      real_mscanline
        jmp     MSExit

real_mscanline:
;First, get Rop2, opaque flag, and colours from the DrawMode data structure:
	lds	si,lpDrawMode			;we need some info from here
	assumes ds,nothing
        mov     ax,ds:[si].Rop2                 ; get the Rop2
        mov     lRop2,ax                        ; save the Rop2
	dec	ax				;make it offset from 0
	shl	ax,1				;and make it a word offset
						;into DrawMode table
        add     ax,OFFSET DrawModeTbl           ;add on base of table
	mov	bx,ax				;get it as a base pointer
	mov	ax,cs:[bx]			;now AX has offset of raster
						;op drawing code
        mov     FPRop2,ax                       ;and save it
        mov     ax,ds:[si].bkMode               ;get OpaqueFlag into AL
	dec	ax				;transparent=0, opaque=1
        mov     BrushPenFlags,al                ;save it for later use
        mov     ax,word ptr ds:[si].bkColor     ;get background colour
        mov     BackgroundColour,ax             ;save it
        mov     ax,word ptr ds:[si].TextColor   ;get foreground colour
        mov     ForegroundColour,ax             ;save it
;
;Now, retrieve the Y-coordinate of our scanline in order to index into
;the patterned brush.  Also, set pointer to first X-coordinate:
;
	lds	si,lpPoints			;DS:SI points at our point array
	inc	si				;make SI point at Y-coordinate
	inc	si				;
	lodsw					;get the Y-coordinate
        mov     yCoordinate,ax                  ;save it
        mov     off_lpPoints,si                 ;lpPoints --> first X-coord

	les	di,lpDstDev			;make ES:DI --> bitmap struct
	xor	bx,bx				;BX must be zero in case we have
						;a standard bitmap
        mov     cx,es:[di].bmSegmentIndex       ;are we a > 64K bitmap?
        jcxz    MSStandardBitmap                ;yes, just go do regular calc
;
;At this point, AX has our Y-coordinate.  We need to calculate in which segment
;of the bitmap this scanline lies.
;
        mov     si,es:[di].bmScanSegment        ;Get # scans per segment
;
MSFindPageLoop:
        add     bx,cx                           ; Index to next page
        sub     ax,si                           ; If Y not on prev page
        jge     MSFindPageLoop                  ;     then keep going
        add     ax,si                           ; Back up one page
        sub     bx,cx                           ; Back up one page
;
MSStandardBitmap:
        mul     word ptr es:[di].bmWidthBytes   ; AX = Y * Pitch
        add     bx,word ptr es:[di].bmBits+2    ;
        mov     di,word ptr es:[di].bmBits      ; bx:di --> Bitmap Start
        add     di,ax                           ; add in line offset
        mov     es,bx                           ; now es:di --> Our Line

        cmp     DstColourFormat,8
        jnz     MSScanCode
        jmp     CSScanCode


; 1 bpp Destination Scanline Code
MSScanCode:

;
;Next, check for a brush.  If we have one, determine its style.  If the brush
;style is hollow or there is no brush, go check for a pen:
;
        mov     ax,lRop2
        dec     ax
        jz      msc_axfill
        sub     ax,10
        jz      msc_nop
        sub     ax,5
        jnz     nomsc_axfill
        dec     ax

; Special Case Fill (W&B)
msc_axfill:
        mov     ForegroundColour,ax
        mov     bx,OFFSET MSRepFill_Func
        jmp     MSStart
msc_nop:
        jmp     MSExit
nomsc_axfill:

	lds	si,lpPBrush			;get the brush into DS:SI
	mov	ax,ds				;
	or	ax,si				;any brush?
        jz      MSGetPen                        ;nope, go try for a pen
        mov     al,ds:[si].pbsStyle             ;get brush style in AL
        or      al,al                           ; If brush is solid
        jz      MSSolidBrush                    ;     then handle it
        dec     al                              ; If brush is HOLLOW
        jz      MSGetPen                        ;     then use the pen
        dec     al                              ; If brush is MonoPattern
        jz      MSMonoPat                       ;     then do mono pattern
        dec     al                              ; If brush is Hatched
        jz      MSHatched                       ;     then do Hatched
        dec     al                              ; If brush is Color Pattern
        jnz      MSGetPen;ColorPattern                  ;     then do Color Pattern
;MSColorPattern:
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        add     si,pbpMPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        mov     al,ds:[si]                      ; Get pattern line
        mov     BrushStyle,al                   ; Save the style
        jmp     MSCopy                    ; Use solid fill code


MSGetPen:
        lds     si,lpPPen                       ; DS:SI-->Pen
        mov     ax,ds
        or      ax,si                           ; If there's no pen
        jz      MSAbort                         ;     then abort scanline
        mov     ax,ds:[si].ppColor              ; Load up the foreground color
        mov     ForegroundColour,ax             ; Save it off
        mov     al,ds:[si].ppStyle              ; Else get the pen style
	mov	bx,CodeOFFSET PenTranslateTable
	xlat	cs:PenTranslateTable	;now AL has the 8 bit line pattern
        or      al,al                           ; If the pen is hollow
        jz      MSAbort                         ;     then abort scanline
        cmp     al,0ffh                         ; If the pen is not solid
        jz      MSPPatterned                    ;     then use bin expand code
        jmp     short MSFill                    ; Else use solid fill code
MSPPatterned:
        mov     BrushStyle,al                   ; Save the style
        jmp     short MSExpand                  ; We're going to do bin expands

MSAbort:
        jmp     MSExit

MSSolidBrush:
        test    byte ptr ds:[si].pbsFlags,1     ; If not an exact match
        jz      MSCDither                       ;     then do dither
        mov     ax,ds:[si].pbsColor             ; Get solid color
        mov     ForegroundColour,ax             ; Save it off
        or      ax,ax                           ; If Solid Black
        jz      short MSFill                    ;     then use solid fill code
        inc     ax                              ; If Solid White
        jz      short MSFill                    ;     then use solid fill code
MSCDither:
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        add     si,pbsMPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        mov     al,ds:[si]                      ; Get pattern line
        mov     BrushStyle,al                   ; Save the style
        jmp     short MSCopy                    ; Use solid fill code

MSMonoPat:
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        add     si,pbpMPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        mov     al,ds:[si]                      ; Get pattern line
        not     al                              ; Mono brushes are reverse
        mov     BrushStyle,al                   ; Save the style
        or      BrushPenFlags,1                 ; No trans on mono patterns
        jmp     short MSExpand                  ; We're going to do bin expands

MSHatched:
        mov     ax,ds:[si].pbpBColor            ; Get BColor
        mov     BackgroundColour,ax
        mov     ax,ds:[si].pbpFColor            ; Get FColor
        mov     ForegroundColour,ax
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        add     si,pbpMPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        mov     al,ds:[si]                      ; Get pattern line
        mov     BrushStyle,al                   ; Save the style
        jmp     short MSExpand                  ; We're going to do bin expands

MSColorPattern:
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        add     si,pbpMPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        mov     al,ds:[si]                      ; Get pattern line
        mov     BrushStyle,al                   ; Save the style
        jmp     short MSCopy                    ; Use solid fill code

MSFill:
; Special Case Replace
        mov     bx,OFFSET MSFill_Func
        cmp     lRop2,13
        jnz     MSStart
        mov     bx,OFFSET MSRepFill_Func
        jmp     MSStart
MSExpand:
        cmp     LocalBoardColourFormat,1
        jz      MSExpand_NoTrans
        call    MSColorTrans
MSExpand_NoTrans:
        mov     bx,OFFSET MSExpand_Func
        jmp     MSStart
MSCopy:
        mov     bx,OFFSET MSCopy_Func
        jmp     MSStart

MSColorTrans:
        mov     ax,ForegroundColour
        or      ax,ax
        jz      MSFTransd
        mov     ax,-1
MSFTransd:
        mov     ForegroundColour,ax
        mov     ax,BackgroundColour
        or      ax,ax
        jz      MSBTransd
        mov     ax,-1
MSBTransd:
        mov     BackgroundColour,ax
        ret

MSStart:
; Refresher:
;       ES:DI --> Destination Line
;
; Color Solid Fills:
;       ForegroundColour = Fill Color
;       BX               = Fill Routine
;
; Bin Expand Patterns:
;       ForegroundColour = 1's Color
;       BackgroundColour = 0's Color
;       BrushPenFlags    = Bit 0 Clear if Transp
;       BrushStyle       = 8 bit Line Pattern
;       BX               = Fill Routine
;
; Color Copy Patterns:
;       BrushStyle       = 8 bit Line Pattern
;       BX               = Fill Routine
;
        lds     si,lpPoints                     ; DS:SI --> First X
        mov     cx,Count                        ; Get point count
        dec     cx                              ; Adjust for adding Y Coord
        jnz     MSMainLoop
        jmp     MSExit

MSMainLoop:
        push    di
        push    cx
	lodsw					;get starting X-coordinate
	mov	cx,ax				;save starting X in CX
	lodsw					;get ending X-coordinate
        sub     ax,cx                           ; If run length <= 0
        jle     MSNoPix                         ;     then abort
        call    bx                              ; Else do the run
MSNoPix:
        pop     cx
        pop     di
        loop    MSMainLoop
        jmp     MSExit


;
; ScanLine Service Routines
;
; AX = RunLength
; CX = Starting X
;
MSRepFill_Func:
        push    bx
        mov     dx,ax                           ; save runlength
        mov     ax,cx
        shr     ax,3                            ; Get Byte Offset
        add     di,ax                           ; Add Start X to line offset
        mov     ax,dx                           ; get runlength
        push    ax                              ; save length
        add     ax,cx                           ; ax = Start + Length
        and     cx,7                            ; Get Bit Offset
        push    cx                              ; save offset
        mov     dl,-1
        shr     dl,cl                           ; Create Start Mask
        mov     cx,ax
        and     cx,7                            ; Get Bit Offset
        neg     cl
        add     cl,8
        mov     dh,-1
        shl     dh,cl                           ; Create End Mask
        pop     cx
        pop     ax
        add     cx,ax
        shr     cx,3                            ; CX = Length
        mov     bl,byte ptr ForegroundColour
MSRepFillFirstByte:
        mov     ah,es:[di]
        mov     al,bl
        jcxz    MSRepFillLastByte
        and     al,dl
        not     dl
        and     es:[di],dl
        or      es:[di],al
        inc     di
        mov     dl,-1                           ; Reset the mask
        mov     al,bl                           ; Reset Fill Color
        dec     cx
        jz      MSRepSkipBlockFill
        rep     stosb
MSRepSkipBlockFill:
        or      dh,dh
        jz      MSRepFillDone
        mov     ah,es:[di]
MSRepFillLastByte:
        and     dl,dh                           ; Build the mask
        and     al,dl
        not     dl
        and     es:[di],dl
        or      es:[di],al
MSRepFillDone:
        pop     bx
        ret

;
; ScanLine Service Routines
;
; AX = RunLength
; CX = Starting X
;
MSFill_Func:
        push    bx
        mov     dx,ax                           ; save runlength
        mov     ax,cx
        shr     ax,3                            ; Get Byte Offset
        add     di,ax                           ; Add Start X to line offset
        mov     ax,dx                           ; get runlength
        push    ax                              ; save length
        add     ax,cx                           ; ax = Start + Length
        and     cx,7                            ; Get Bit Offset
        push    cx                              ; save offset
        mov     dl,-1
        shr     dl,cl                           ; Create Start Mask
        mov     cx,ax
        and     cx,7                            ; Get Bit Offset
        neg     cl
        add     cl,8
        mov     dh,-1
        shl     dh,cl                           ; Create End Mask
        pop     cx
        pop     ax
        add     cx,ax
        shr     cx,3                            ; CX = Length
        mov     bl,byte ptr ForegroundColour
MSFillFirstByte:
        or      dh,dh
        jz      MSFillDone
        mov     ah,es:[di]
        mov     al,bl
        call    FPRop2
        jcxz    MSFillLastByte
        and     al,dl
        not     dl
        and     es:[di],dl
        or      es:[di],al
        inc     di
        dec     cx
        mov     dl,-1                           ; Reset the mask
MSFillLoop:
        mov     ah,es:[di]
        mov     al,bl
        call    FPRop2
        jcxz    MSFillLastByte
        stosb
        dec     cx
        jnz     MSFillLoop
        or      dh,dh
        jz      MSFillDone
        jmp     short MSFillLoop
MSFillLastByte:
        and     dl,dh                           ; Build the mask
        and     al,dl
        not     dl
        and     es:[di],dl
        or      es:[di],al
MSFillDone:
        pop     bx
        ret

MSExpand_Func:
        push    bx
        mov     dx,ax                           ; save runlength
        mov     ax,cx
        shr     ax,3                            ; Get Byte Offset
        add     di,ax                           ; Add Start X to line offset
        mov     ax,dx                           ; get runlength
        and     cx,7                            ; Get Bit Offset
        mov     dl,80h
        shr     dl,cl                           ; Create Start Mask
        mov     dh,BrushStyle                   ; Get Pattern
        rol     dh,cl                           ; Rotate pattern start
        mov     cx,ax                           ; Get run length
        mov     bh,byte ptr ForegroundColour
        mov     bl,byte ptr BackgroundColour
MSExpandLoopFetch:
        mov     ah,es:[di]
MSExpandLoop:
        rol     dh,1                            ; Rotate Pattern
        mov     al,bh                           ; Guess Foreground
        jc      MSExpandCOk                     ; Jump if guessed correct
        mov     al,bl                           ; Else get Background
MSExpandCOk:
        call    FPRop2
        and     al,dl
        not     dl
        and     ah,dl
        or      ah,al
        not     dl
        ror     dl,1
        test    dl,80h
        jz      MSExpand_NoByte
        mov     al,ah
        stosb
        loop    MSExpandLoopFetch
        jmp     short MSExpand_Exit
MSExpand_NoByte:
        loop    MSExpandLoop
        mov     al,ah
        stosb
MSExpand_Exit:
        pop     bx
        ret

MSCopy_Func:
        push    bx
        mov     dx,ax                           ; save runlength
        mov     ax,cx
        shr     ax,3                            ; Get Byte Offset
        add     di,ax                           ; Add Start X to line offset
        mov     ax,dx                           ; get runlength
        push    ax                              ; save runlength
        add     ax,cx                           ; ax = Start + Length
        and     cx,7                            ; Get Bit Offset
        push    cx                              ; save offset
        mov     dl,-1
        shr     dl,cl                           ; Create Start Mask
        mov     cx,ax
        and     cx,7                            ; Get Bit Offset
        neg     cl
        add     cl,8
        mov     dh,-1
        shl     dh,cl                           ; Create End Mask
        pop     cx
        pop     ax
        add     cx,ax
        shr     cx,3                            ; CX = Length
MSCopyFirstByte:
        mov     bl,BrushStyle
        mov     ah,es:[di]
        mov     al,bl
        call    FPRop2
        jcxz    MSCopyLastByte
        and     al,dl
        not     dl
        and     es:[di],dl
        or      es:[di],al
        inc     di
        dec     cx
        mov     dl,-1                           ; Reset the mask
MSCopyLoop:
        mov     ah,es:[di]
        mov     al,bl
        call    FPRop2
        jcxz    MSCopyLastByte
        stosb
        dec     cx
        jnz     MSCopyLoop
        or      dh,dh
        jz      MSCopyDone
        jmp     short MSCopyLoop
MSCopyLastByte:
        and     dl,dh                           ; Build the mask
        and     al,dl
        not     dl
        and     es:[di],dl
        or      es:[di],al
MSCopyDone:
        pop     bx
        ret


; 8 bpp Destination Scanline Code
CSScanCode:
;
;Next, check for a brush.  If we have one, determine its style.  If the brush
;style is hollow or there is no brush, go check for a pen:
;
        mov     ax,lRop2
        dec     ax
        jz      sc_axfill
        sub     ax,10
        jz      sc_nop
        sub     ax,5
        jnz     nosc_axfill
        dec     ax
; Special Case Fill (W&B)
sc_axfill:
        mov     ForegroundColour,ax
        mov     bx,OFFSET CSRepFill_Func
        jmp     CSStart
sc_nop:
        jmp     CSExit
nosc_axfill:


	lds	si,lpPBrush			;get the brush into DS:SI
	mov	ax,ds				;
	or	ax,si				;any brush?
        jz      CSGetPen                        ;nope, go try for a pen
        mov     al,ds:[si].pbsStyle             ;get brush style in AL
        or      al,al                           ; If brush is solid
        jz      CSSolidBrush                    ;     then handle it
        dec     al                              ; If brush is HOLLOW
        jz      CSGetPen                        ;     then use the pen
        dec     al                              ; If brush is MonoPattern
        jz      CSMonoPat                       ;     then do mono pattern
        dec     al                              ; If brush is Hatched
        jz      CSHatched                       ;     then do Hatched
        dec     al                              ; If brush is Color Pattern
        jz      CSColorPattern                  ;     then do Color Pattern
        jmp     short CSGetPen

CSGetPen:
        lds     si,lpPPen                       ; DS:SI-->Pen
        mov     ax,ds
        or      ax,si                           ; If there's no pen
        jz      CSAbort                         ;     then abort scanline
        mov     ax,ds:[si].ppColor              ; Load up the foreground color
        mov     ForegroundColour,ax             ; Save it off
        mov     al,ds:[si].ppStyle              ; Else get the pen style
	mov	bx,CodeOFFSET PenTranslateTable
	xlat	cs:PenTranslateTable	;now AL has the 8 bit line pattern
        or      al,al                           ; If the pen is hollow
        jz      CSAbort                         ;     then abort scanline
        cmp     al,0ffh                         ; If the pen is not solid
        jz      CSPPatterned                    ;     then use bin expand code
        jmp     short CSFill                    ; Else use solid fill code
CSPPatterned:
        mov     BrushStyle,al                   ; Save the style
        jmp     short CSExpand                  ; We're going to do bin expands

CSAbort:
        jmp     CSExit

CSSolidBrush:
        test    byte ptr ds:[si].pbsFlags,1     ; If not an exact match
        jz      CSCDither                       ;     then do dither
        mov     ax,ds:[si].pbsColor             ; Get solid color
        mov     ForegroundColour,ax             ; Save it off
        jmp     short CSFill                    ; Use solid fill code
CSCDither:
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        shl     ax,3                            ; Multiply by pattern pitch
        add     si,pbsCPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        jmp     short CSCopy                    ; Use solid fill code

CSMonoPat:
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        add     si,pbpMPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        mov     al,ds:[si]                      ; Get pattern line
        not     al                              ; Mono brushes are reverse
        mov     BrushStyle,al                   ; Save the style
        or      BrushPenFlags,1                 ; No trans on mono patterns
        jmp     short CSExpand                  ; We're going to do bin expands

CSHatched:
        mov     ax,ds:[si].pbpBColor            ; Get BColor
        mov     BackgroundColour,ax
        mov     ax,ds:[si].pbpFColor            ; Get FColor
        mov     ForegroundColour,ax
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        add     si,pbpMPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        mov     al,ds:[si]                      ; Get pattern line
        mov     BrushStyle,al                   ; Save the style
        jmp     short CSExpand                  ; We're going to do bin expands

CSColorPattern:
        mov     ax,yCoordinate                  ; Get our Y Coord
        and     ax,7
        shl     ax,3                            ; Multiply by pattern pitch
        add     si,pbpCPatn
        add     si,ax                           ; DS:SI --> Pattern Line
        jmp     short CSCopy                    ; Use solid fill code

; Color Solid Fill
CSFill:
; Special Case Replace
        mov     bx,OFFSET CSFill_Func
        cmp     lRop2,13
        jnz     CSStart
        mov     bx,OFFSET CSRepFill_Func
        jmp     CSStart
; Color Expand
CSExpand:
; Special Case Replace
        mov     bx,OFFSET CSExpand_Func
        test    BrushPenFlags,1                 ; If transp
        jz      CSStart                         ;     then no sc
        cmp     lRop2,13
        jnz     CSStart
        mov     bx,OFFSET CSRepExpand_Func
        jmp     CSStart
; Color Copy
CSCopy:
        mov     word ptr HostScanAddr,si
        mov     word ptr HostScanAddr+2,ds
; Special Case Replace
        mov     bx,OFFSET CSCopy_Func
        cmp     lRop2,13
        jnz     CSStart
        mov     bx,OFFSET CSRepCopy_Func
        jmp     CSStart


CSStart:
; Refresher:
;       ES:DI --> Destination Line
;
; Color Solid Fills:
;       ForegroundColour = Fill Color
;       BX               = Fill Routine
;
; Bin Expand Patterns:
;       ForegroundColour = 1's Color
;       BackgroundColour = 0's Color
;       BrushPenFlags    = Bit 0 Clear if Transp
;       BrushStyle       = 8 bit Line Pattern
;       BX               = Fill Routine
;
; Color Copy Patterns:
;       HostScanAddr     = --> Start of 8 byte Pattern
;       BX               = Fill Routine
;
        lds     si,lpPoints                     ; DS:SI --> First X
        mov     cx,Count                        ; Get point count
        dec     cx                              ; Adjust for adding Y Coord
        jnz     CSMainLoop
        jmp     CSExit

CSMainLoop:
        push    di
        push    cx
	lodsw					;get starting X-coordinate
	mov	cx,ax				;save starting X in CX
	lodsw					;get ending X-coordinate
        sub     ax,cx                           ; If run length <= 0
        jle     CSNoPix                         ;     then abort
        call    bx                              ; Else do the run
CSNoPix:
        pop     cx
        pop     di
        loop    CSMainLoop
        jmp     CSExit

;
; ScanLine Service Routines
;
; AX = RunLength
; CX = Starting X
;
CSFill_Func:
        add     di,cx                           ; Add Start X to line offset
        mov     cx,ax                           ; CX = Length
        mov     dl,byte ptr ForegroundColour
CSFillLoop:
        mov     ah,es:[di]
        mov     al,dl
        call    FPRop2
        stosb
        loop    CSFillLoop
        ret

CSRepFill_Func:
        add     di,cx                           ; Add Start X to line offset
        mov     cx,ax                           ; CX = Length
        mov     al,byte ptr ForegroundColour
        rep     stosb
        ret

CSExpand_Func:
        push    bx
        add     di,cx                           ; Add Start X to line offset
        and     cl,7
        mov     dl,BrushStyle
        rol     dl,cl                           ; Rotate Brush
        mov     bh,byte ptr ForegroundColour
        mov     bl,byte ptr BackgroundColour
        mov     cx,ax                           ; CX = Length
        mov     dh,BrushPenFlags
        and     dh,1                            ; DH = 0 if Transp
CSExpandLoop:
        mov     ah,es:[di]                      ; Get Destination
        rol     dl,1                            ; Rotate Pattern
        mov     al,bh                           ; Guess Foreground
        jc      CSExpandCOk                     ; Jump if guessed correct
        mov     al,bl                           ; Else get Background
        or      dh,dh                           ; Check for transp
        jnz     CSExpandCOk                     ; Jump if not transp
        inc     di
        jmp     short CSExpandTrans
CSExpandCOk:
        call    FPRop2
        stosb
CSExpandTrans:
        loop    CSExpandLoop
        pop     bx
        ret

CSRepExpand_Func:
        push    bx
        add     di,cx                           ; Add Start X to line offset
        and     cl,7
        mov     dl,BrushStyle
        rol     dl,cl                           ; Rotate Brush
        mov     bh,byte ptr ForegroundColour
        mov     bl,byte ptr BackgroundColour
        mov     cx,ax                           ; CX = Length
CSRepExpandLoop:
        rol     dl,1                            ; Rotate Pattern
        mov     al,bh                           ; Guess Foreground
        jc      CSRepExpandCOk                  ; Jump if guessed correct
        mov     al,bl                           ; Else get Background
CSRepExpandCOk:
        stosb
        loop    CSRepExpandLoop
        pop     bx
        ret

CSCopy_Func:
        push    ds
        push    si
        mov     dx,bx
        add     di,cx                           ; Add Start X to line offset
        lds     si,HostScanAddr                 ; Get Pattern
        mov     bx,cx                           ; BX = Start X
        mov     cx,ax                           ; CX = Length
CSCopyLoop:
        and     bx,7
        mov     ah,es:[di]                      ; Get Destination
        mov     al,ds:[si+bx]                   ; Get source color
        inc     bx                              ; Index into next X
        call    FPRop2
        stosb
        loop    CSCopyLoop
        mov     bx,dx
        pop     si
        pop     ds
        ret

CSRepCopy_Func:
        push    ds
        push    si
        mov     dx,bx
        add     di,cx                           ; Add Start X to line offset
        lds     si,HostScanAddr                 ; Get Pattern
        mov     bx,cx                           ; BX = Start X
        mov     cx,ax                           ; CX = Length
CSRepCopyLoop:
        and     bx,7
        mov     al,ds:[si+bx]                   ; Get source color
        inc     bx                              ; Index into next X
        stosb
        loop    CSRepCopyLoop
        mov     bx,dx
        pop     si
        pop     ds
        ret

public  MSExit
public  CSExit
MSExit:
CSExit:
        mov     ax,1
cEnd
sEnd    Code
end

