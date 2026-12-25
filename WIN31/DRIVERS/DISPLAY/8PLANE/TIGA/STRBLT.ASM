;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRBLT.ASM                                                      ;
;                                                                        ;
;  This module contains functions associated with StrBLT.                ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  ExtTextOut()        - Extended text out (2.0+ windows strblt)         ;
;  BoardStrBlt()       - Strblt to screen                                ;
;  IntersectClip()     - Determine outcome rect from 2 intersecting      ;      
;  DrawOpaqueingRect() - Draw opaqueing rectangle                        ;
;  CheckFontCache()    - Check font cache for requested font             ;
;  StrBlt()            - Old style strblt support (Windows 1.04)         ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  03/01/91 - Replicated drawmode colors - Mike Asal                     ;
;  03/20/91 - Changes for new getfont file - Jeffrey Ort                 ;
;  03/22/91 - UAE/Count overflow fix - J.Ort                             ;
;  04/19/91 - New font cache contant names, removed debug_mono  - JGL    ;
;  05/08/91 - Fixed bug in filling opaque rect with aborted str - MAD    ;
;  05/14/91 - Abort on Option=4 if ClipRect & OpaqRect Disjoint - MAD    ;
;  05/29/91 - Additional fontinfo saved                                  ;
;  06/14/91 - >64K font support added - J.O.                             ;
;  07/25/91 - >64K disabled if fsVersion <= 2.0 - J.O.                   ;
;  08/19/91 - Operation flag set for call optomization               JGL ;
;  09/26/91 - Remove font is max_alloc performed              - J.Ort    ;
;  11/12/91 - LRU Font Cache scheme implemented               - J.Ort	 ;
;  02/10/92 - WidthBytes added for cache detect               - J.Ort	 ;
;------------------------------------------------------------------------;
break_symdeb    equ     0
break_wdeb386   equ     0
debug_zdsbench  equ     0
MaxCount        equ     950
;
page            ,132
title           StrBLT routines for TIGA Windows
.286c
;
.xlist
include         gdidefs.inc
include         debug.inc
include         cmacros.inc
include         tiga.inc
include         externs.inc
;
if      palette_support
;-----
        externB PaletteModified         ; set when palette is modified
        externFP TranslateTextColor
;-----
endif   ;palette_support
;
StrBLTCommonSetup       macro   JustifyFlag,WidthVectorFlag
        ifnb    <WidthVectorFlag>
        push    seg_lpCharWidths        ;
        push    off_lpCharWidths        ;
        mov     cx,Count                ;
        shl     cx,1                    ;
        push    cx                      ;
        endif   ;<WidthVectorFlag>
        push    seg_lpString            ;
        push    off_lpString            ;send pointer to string
        push    Count                   ;
        ifnb    <WidthVectorFlag>
        push    2                       ;send number of pointers = 2
        else    ;<WidthVectorFlag>
        push    1                       ;send number of pointers = 1
        endif   ;<WidthVectorFlag>
        ifnb    <JustifyFlag>
        push    BreakCount              ;
        push    BreakRem                ;
        push    BreakErr                ;
        push    BreakExtra              ;
        push    CharExtra               ;
        endif   ;<JustifyFlag>
        mov     ax,OurOpaqueRect+6
        sub     ax,OurOpaqueRect+2
        inc     ax
        push    ax
        mov     ax,OurOpaqueRect+4
        sub     ax,OurOpaqueRect
        inc     ax
        push    ax
        push    OurOpaqueRect+2 ;send the DstyOrg
        push    OurOpaqueRect   ;send the DstxOrg
        mov     al,OpaqueFlag           ;get the opaqueing flag
        dec     al                      ;
        dec     al                      ;make it 1 if transparent,
        neg     al                      ;make it 0 if opaque
        mov     ah,byte ptr Options     ;get the opaqueing rectangle flag
        shr     ah,1                    ;make it 1 if opaque rectangle is
        and     ah,1
        push    ax                      ;send the options word
        push    BackgroundColour        ;
        push    ForegroundColour        ;
        push    DstyOrg                 ;
        push    DstxOrg                 ;
        push    dx                      ;send the font index
endm
.list
;
;
subttl          Data Area
page +
sBegin          Data
public	FontCharTable
public  LastUsedFont
public  NoCache
public  FontCacheTable
public  MRUCounter
public  FontSegTable
public  FontInfoTable
externB         NextFontIndex
NbrofEntries    equ     FONTMAX
FontCharTable	db	MAX_SIZE_OF_FONTS dup (?)
LastUsedFont    db      0
NoCache         dw      0
FontCacheTable  dw      NbrofEntries  dup(0)
FontSegTable    dw      NbrofEntries  dup(0)
FontInfoTable   dw      NbrofEntries*3  dup(0)
MRUCounter      dw      1
sEnd            Data
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
externFP        StrMem                          ;in STRMEM.ASM
externNP        LoadFont                        ;in GETFONT.ASM
externNP        RemoveFont                      ;in GETFONT.ASM   
externW         _cstods                         ;in ENABLE.ASM
;
;------------------------------------------------------------------------;
;  ExtTextOut() -                                                        ;
;------------------------------------------------------------------------;
cProc   ExtTextOut,<FAR,PUBLIC,WIN,PASCAL>,<si,di>
        include STRBLT.INC              ;frame definitions
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_extextout
        int     10h
        pop     ax
endif
if      debug_zdsbench
        inc     entry_count
        cmp     entry_count,21
        jne     @F
        int     1
@@:
endif
        mov     eLastOp,OP_EXTTEXTOUT        
;----------------------------------------------------------------------------;
; at this point we will include the on-the-fly translation of objects for    ;
; drivers which support the palette manager.                                 ;
;----------------------------------------------------------------------------;
if      palette_support
;-----
        cmp     PaletteModified,0ffh    ; has the palette been modified ?
        jnz     do_not_translate
;
        push    ds                      ; save
        lds     si,lpDstDev             ; load the device
        lodsw                           ; load the type
        pop     ds                      ; restore own segment
        or      ax,ax                   ; is it a physical device ?
        jz      do_not_translate        ; no, so no translation
;       
        arg     lpDrawMode
        cCall   TranslateTextColor
        mov     seg_xlate_draw_mode,dx
        mov     off_xlate_draw_mode,ax
;
do_not_translate:
;-----
endif   ;palette_support

;
;First see what action we should take:
;
        cld                             ;set direction forward
        push    ds
        push    si
        lds     si,lpFont
        cmp     word ptr ds:[0],0300h
        pop     si
        pop     ds
        jnz     oldversionfont
        mov     eBigFont,1
        mov     lfBigFont,1
        jmp     fontsizedone
oldversionfont:
        mov     eBigFont,0
        mov     lfBigFont,0
fontsizedone:
        mov     cx,Count                ;get character count into CX
        cmp     cx,MaxCount
        jle     okcount
        mov     cx,MaxCount
        mov     Count,cx
okcount:
        jcxz    SBTestForNoAction       ;if Count is zero, see if it's a NOP
        or      cx,cx                   ;is character count greater than 0?
        jns     SBTestForMemoryDraw     ;if count is negative, return length
public  SBCallStrMem
SBCallStrMem:
;
;If we've reached this point, we are either drawing to a main memory monochrome
;bitmap or asking for the extents of the string (but not drawing it).  Since
;the EGA Monochrome StrBLT already accomplishes these tasks very nicely, all
;we need to do is call this code which we've incorporated into this driver.

        arg     lpDstDev
        arg     DstxOrg
        arg     DstyOrg
        arg     lpClipRect
        arg     lpString
        arg     Count
        arg     lpFont
        arg     lpDrawMode
        arg     lpTextForm
        arg     lpCharWidths
        arg     lpOpaqueRect
        arg     Options
        cCall   StrMem

        jmp     short SBExit                    ;returned data is in DX:AX
;
public  SBTestForNoAction
SBTestForNoAction:
        test    Options,06h             ;do we have to draw the opaquing rect?
        jz      SBGoodExit              ;nope, there's nothing to do!
;
public  SBTestForMemoryDraw
SBTestForMemoryDraw:


        les     di,lpDstDev             ;get the destination PDEVICE
        mov     al,es:[di+1]            ;get the device type
        mov     dl,es:[di+9]            ;get the bitmap's colour format
        or      al,al                   ;are we BLTing to main memory?
        jz      SBCallStrMem            ;yes, go do it now
;
public  SBBoardIsDest
SBBoardIsDest:
        cCall   BoardStrBlt             ;go do the StrBlt to the Board
;
public  SBGoodExit
SBGoodExit:
        mov     ax,1                    ;return code = GOOD
;
public  SBExit
SBExit:
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd
;
;
subttl          Board StrBlt Routines
page +
cProc           BoardStrBlt,<NEAR,PUBLIC>
cBegin
;
;First, go intersect and validate our two clipping rectangles:
;
if      break_wdeb386
        int     1
endif
        xor     ax,ax
        mov     NoCache,ax        
        cCall   IntersectClip           ;go do the intersection
        jnc     BSBValidateCoordinates  ;if error-free, go check the coordinates
;
        jmp     BSBExit                 ;there's nothing to draw, get out now
;
public  BSBValidateCoordinates
BSBValidateCoordinates:
        mov     ax,eHRes                
        cmp     DstxOrg,ax              ;is the string totally off screen?
        jl      strxok                  ;no, keep going
        jmp     BSBLeave                ;yes, forget it
strxok: 
        mov     ax,eVRes
        cmp     DstyOrg,ax              ;is the string totally off screen?
        jl      stryok                  ;no, keep going
        jmp     BSBLeave                ;yes, forget it
stryok:
;
public  BSBGetFont
BSBGetFont:
;
;Now, get some parameters from the FontInfo data structure that we'll need:
;
        push    ds                      ;save DS --> Data
        mov     ax,ds                   ;
        mov     es,ax                   ;make ES --> Data
        assumes ds,nothing
        assumes es,Data
        lds     si,lpFont               ;get pointer to FONTINFO in DS:SI
        mov     ax,[si+22]              ;get the font height
        mov     FontHeight,ax           ;
        mov     ax,[si+25]              ;get the average width
        mov     FontAverageWidth,ax     ;
	mov	ax,[si+27]
	mov	FontMaxWidth,ax
        mov     ax,[si+20]              ;get the fixed font width (if available)
        mov     FixedFontWidth,ax       ;
        mov     ah,[si+31]              ;get the Defaultchar
        mov     DefaultChar,ah          ;
        mov     al,[si+32]              ;get the BreakChar
        mov     BreakChar,al            ;
	mov	ax,[si+33]		
	mov	WidthBytes,ax
        mov     ah,[si+29]              ;get the first character in the set
        mov     FirstChar,ah            ;
        mov     ah,[si+30]              ;get the last character in the set
        mov     LastChar,ah             ;
;
public  BSBGetDrawMode
BSBGetDrawMode:
        lds     si,lpDrawMode           ;get pointer to the DrawMode
        mov     ax,[si+22]              ;get the CharExtra
        mov     CharExtra,ax            ;
        mov     BreakExtra,0            ;assume there's no BreakChar handling
        mov     ax,[si+12]              ;get the proportional spacing flag
        mov     PropSpaceFlag,ax        ;
        or      ax,ax                   ;any proportional spacing?
        jz      BSBGDMGetColours        ;nope, skip these gets
        mov     ax,[si+14]              ;get the BreakExtra
        mov     BreakExtra,ax           ;
        mov     ax,[si+16]              ;get the BreakErr
        mov     BreakErr,ax             ;
        mov     ax,[si+18]              ;get the BreakRem
        mov     BreakRem,ax             ;
        mov     ax,[si+20]              ;get the BreakCount
        mov     BreakCount,ax           ;
;
public  BSBGDMGetColours
BSBGDMGetColours:
        mov     al,[si+4]               ;get the background colour
        mov     ah,al
        mov     BackgroundColour,ax     ;
        mov     al,[si+8]               ;get the foreground colour
        mov     ah,al
        mov     ForegroundColour,ax     ;
        mov     al,[si+2]               ;get the opaque flag
        mov     OpaqueFlag,al           ;
;
public  BSBDrawOpaqueRect
BSBDrawOpaqueRect:
        pop     ds                      ;restore saved DS --> Data
        assumes ds,Data
        cmp     Count,0                 ;is there no string to BLT?
        jne     BSBCheckForNewFont      ;there's a string, continue
BSBLeave:
        test    Options,06h             ;do we want to draw the opaqueing rect?
        jz      no_str                  ;nope, continue on
        cCall   DrawOpaqueingRect       ;otherwise, go draw it
no_str:
        jmp     BSBExit                 ;there's no string, just leave now
;
public  BSBCheckForNewFont
BSBCheckForNewFont:
        cCall   CheckFontCache          ;go find out if the font's cached
;
public  BSBLoadNewFont
BSBLoadNewFont:
        cCall   LoadFont                ;go load a new font
        jnc     BSBSetupForBLT          ;if error free, continue
        mov     dx,8000h                ;set error
        xor     ax,ax                   ;
        pop     cx                      ;fix the stack for the call
        jmp     SBExit                  ;and leave directly
;
public BSBSetupForBLT
BSBSetupForBLT:
;
;DS --> Data
;DL contains our FontID.
;
        xor     dh,dh                   ;make FontID a word in DX
        cmp     CharExtra,0             ;is there proportional spacing?
        jne     BSBProportional         ;yes, better do it the hard way
        cmp     PropSpaceFlag,0         ;is there proportional spacing?
        jne     BSBProportional         ;yes, go do it the hard way
;
public  BSBCheckForCharWidth
BSBCheckForCharWidth:
        cmp     seg_lpCharWidths,0      ;any CharWidth table?
        jne     BSBCharWidth            ;yes, go do it that way!
        jmp     BSBStandardBLT          ;nope, just do it normally
;
public  BSBCharWidth
BSBCharWidth:
StrBLTCommonSetup       ,0ffh           ;go setup a CharWidth StrBLT
        push    10                      ;send number of fixed arguments
        push    WidthVectorStrBLT       ;
        cCall   _dm_pcmd                ;
        add     sp,38                   ;fix the stack
        jmp     BSBExit                 ;we're done
;
public  BSBProportional
BSBProportional:
        StrBLTCommonSetup  0ffh         ;go setup a justified StrBLT
        push    15                      ;send number of fixed arguments
        push    JustifiedStrBLT         ;
        cCall   _dm_pret                ;go do the BLT, new BreakErr is in AX
        add     sp,42                   ;fix the stack
        les     di,lpDrawMode           ;
        mov     es:[di+16],ax           ;save the new BreakErr
        jmp     short BSBExit           ;we're done now
;
public  BSBStandardBLT
BSBStandardBLT:
        StrBLTCommonSetup               ;do normal setup
        push    10                      ;send number of fixed arguments = 10
        push    StandardStrBLT          ;send the command
        cCall   _dm_pcmd                ;
        add     sp,32                   ;fix the stack
;
public  BSBExit
BSBExit:
        cmp     NoCache,0
        je      BSBNo_Delete
        cCall   RemoveFont          
        xor     ax,ax
        mov     NoCache,ax    
BSBNo_Delete:
cEnd
;
;
subttl          Miscellaneous StrBLT Routines
page +
cProc           IntersectClip,<NEAR,PUBLIC>,<ds>
;
cBegin
;
;This process creates a new clipping rectangle which is the intersection
;of the rectangles pointed to by lpClipRect and lpOpaqueRect.  If lpOpaqueRect
;is null or the Options flag is 0, we simply use the clipping rectangle
;pointed to by lpClipRect.  We also validate the clipping rectangle. If the
;rectangle is 0 by 0 or is invalid, we return a carry flag.
;
;Exit:
;       MinimumClipRect contains the intersected clipping/opaquing rectangle.
;       The clipping rectangle for this draw is set.
;       All registers except DS are assumed destroyed.
;
;First, see if lpClipRect exists.  If it doesn't, set it to point at
;FullScreenClip:
;
        assumes ds,Data
        assumes es,nothing
;First, get the boundries of the destination bitmap:
;
        lds     si,lpDstDev             ;
        xor     dx,dx                   ;starting (X,Y) is always (0,0)
        mov     cx,dx                   ;
        inc     si                      ;make DS:SI --> xExt of bitmap
        inc     si                      ;
        lodsw                           ;get xExt (ending X of bitmap + 1)
        mov     bx,ax                   ;
        lodsw                           ;get yExt (ending X of bitmap + 1)

        cmp     seg_lpClipRect,0        ;is lpClipRect null?
        jne     ICGetClipRect           ;no, continue
        cmp     seg_lpOpaqueRect,0      ;is opaqueing rectangle null?
        jne     ICCheckOptions          ;nope
        mov     Options,0
;
ICGoodExit:
        jmp     ICSuccess               ;yes, there's no clipping at all
;
public  ICGetClipRect
ICGetClipRect:
        lds     si,lpClipRect           ;assume there's no opaquing rectangle
        lodsw                           ;get starting X in DX
        mov     dx,ax                   ;
        lodsw                           ;get starting Y in CX
        mov     cx,ax                   ;
        lodsw                           ;get ending X in BX
        mov     bx,ax                   ;
        lodsw                           ;get ending Y in AX
;
;Now see if there's an opaquing rectangle to intersect with:
;
ICCheckOptions:
        dec     bx                      ;make clipping rect inclusive
        dec     ax                      ;

        cmp     Options,0               ;does caller want us to use the
        je      ICSaveIntersection      ;nope, just use the clipping rectangle
        cmp     seg_lpOpaqueRect,0      ;is there an opaquing rectangle?
        jnz     ICIntersectOpaqueRect   ;yes, go do the intersection
        jmp     short ICSaveIntersection        ;nope, just use the clipping rectangle
;
public  ICIntersectOpaqueRect
ICIntersectOpaqueRect:

;Because it's possible that we are not to intersect the clip and opaqueing
;rects for drawing the text (but only for drawing an opaqueing rectangle),
;we must save the clipping rectangle/bitmap intersection now.  Then, if the
;Options flag has the 4's bit set, we'll save the opaque/clip/bitmap
;intersection instead.
;
        mov     MinimumClipRect,dx      ;
        mov     MinimumClipRect+2,cx    ;
        mov     MinimumClipRect+4,bx    ;
        mov     MinimumClipRect+6,ax    ;
;
;We have an opaquing rectangle.  Intersect it with the clipping rectangle:
;
        les     di,lpOpaqueRect         ;get the ExtTextOut rectangle
        cmp     dx,es:[di+0]            ;compare the starting X's
        jge     IC1                     ;minimize starting X's
        mov     dx,es:[di+0]            ;
;
IC1:
        cmp     cx,es:[di+2]            ;compare the starting Y's
        jge     IC2                     ;minimize starting Y's
        mov     cx,es:[di+2]            ;
;
IC2:
        cmp     bx,es:[di+4]            ;compare the ending X's
        jl      IC3                     ;minimize ending X's
        mov     bx,es:[di+4]            ;
        dec     bx
;
IC3:
        cmp     ax,es:[di+6]            ;compare the ending Y's
        jl      GCRIOSaveOpaqueRect     ;minimize ending Y's
        mov     ax,es:[di+6]            ;
        dec     ax

GCRIOSaveOpaqueRect:
;
;It behooves us to check the opaquing rect and unset the Options flag if
;it is a null rectangle.
;
        cmp     dx,bx                   ;bad in X?
        jg      GCRBadOpaqueRect        ;yes, better unset everything
        cmp     cx,ax                   ;bad in Y?
        jg      GCRBadOpaqueRect        ;yes, better unset everything
;
;Now save the opaqueing rectangle (xOrg, yOrg, xEnd, yEnd):
;
        mov     OurOpaqueRect,dx        ;
        mov     OurOpaqueRect+2,cx      ;
        mov     OurOpaqueRect+4,bx      ;
        mov     OurOpaqueRect+6,ax      ;
        jmp     short GCRCheckOpaqueIntersection
;
GCRBadOpaqueRect:
        and     Options,NOT 04h         ;get rid of "draw opaque rect" flag
        jmp     short ICNoDraw
;
GCRCheckOpaqueIntersection:
;
;Now, check to see if we are indeed to intersect the clip rect and opaque
;rects for the purpose of string drawing.  Since we have already saved the
;clip/bitmap intersection, we simply leave if the opaque rect intersection
;isn't necessary:
;
        test    Options,04h             ;are we to use clip/opaque intersection?
        jz      GCRCheckNullClipRect    ;nope, we're done
;
public  ICSaveIntersection
ICSaveIntersection:
;
        mov     MinimumClipRect,dx      ;
        mov     MinimumClipRect+2,cx    ;
        mov     MinimumClipRect+4,bx    ;
        mov     MinimumClipRect+6,ax    ;
;
GCRCheckNullClipRect:
;
;It's possible that our final intersection produced a clip rect (0,0,0,0).
;Check this out:
;
        mov     ax,MinimumClipRect              ;get starting X
        mov     cx,MinimumClipRect+4
        cmp     ax,cx                   ;is it the same as the ending X?
        jg      ICNoDraw                ;yes, tell ourselves not to draw
        mov     bx,MinimumClipRect+2    ;get starting Y
        mov     dx,MinimumClipRect+6
        cmp     bx,dx                   ;is it the same as the ending Y?
        jg      ICNoDraw                ;yes, tell ourselves not to draw
;
;Now, call TIGA to set the clipping rectangle:
;
        push    dx
        push    cx
        push    bx
        push    ax
        push    4                       ;send number of arguments
        push    SetClippingRect         ;
        cCall   _dm_cmd                 ;
        add     sp,12                   ;
;
ICSuccess:
        clc                             ;clear the error flag
        jmp     short ICExit            ;and get out
;
public  ICNoDraw
ICNoDraw:
        stc                             ;set the error flag
;
public  ICExit
ICExit:
cEnd
;
;
page
cProc           DrawOpaqueingRect,<NEAR,PUBLIC>,<ds>
;
cBegin
;
;This routines is called ONLY when an opaqueing rectangle is desired but
;no string is to be drawn.
;
        assumes ds,Data
        push    ReplaceMode             ;draw a solid rectangle in replace mode
        lds     si,lpDrawMode           ;get pointer to the DrawMode
        mov     al,[si+4]               ;get the background colour
        mov     ah,al
        push    ax                      ;using the background colour
        push    0                       ;send pitch = 0 (draw to screen)
        mov     ax,OurOpaqueRect+6
        sub     ax,OurOpaqueRect+2
        inc     ax
        push    ax
        mov     ax,OurOpaqueRect+4
        sub     ax,OurOpaqueRect
        inc     ax
        push    ax
        push    OurOpaqueRect+2 ;send the DstyOrg
        push    OurOpaqueRect   ;send the DstxOrg
        push    7                       ;send the length of arguments = 7
        push    BitBltSolidRect         ;send the command
        cCall   _dm_cmd                 ;go do the draw
        add     sp,18                   ;fix the stack
cEnd
;
;
subttl          Font Cacheing Algorithms
page +
cProc           CheckFontCache,<NEAR,PUBLIC>
;
;Entry:
;       DS --> Data
;Exit:
;       DS --> Data
;       Carry Clear if font found (DL will contain its index).
;       Carry Set if font not found.
;
cBegin
;
;While DS --> Data, get some variables we'll need for later into BX:
;
        assumes ds,Data
        mov     bl,NextFontIndex        ;get the number of fonts defined
        mov     bh,LastUsedFont         ;get the font that we used last
        mov     si,ds                   ;make ES --> Data
        mov     es,si                   ;
        assumes es,Data
        push    ds                      ;save DS --> Data
        lds     si,lpFont               ;get FontInfo into DS:SI
        assumes ds,nothing
        or      bl,bl                   ;are no fonts defined?
        jnz     CFCCheckSegments        ;no, there are fonts defined
        xor     dl,dl                   ;tell ourselves that last used was 0
        jmp     CFCFontNotOnBoard ;and add this font as font 0
CFCCheckSegments:
        mov     ax,ds
        mov     di,DataOFFSET FontSegTable
        xor     dx,dx
        mov     dl,bh ;check last used font first
        shl     dx,1  ;multiply by two
        add     di,dx
        cmp     ax,es:[di]  ; is this the same segment
        jnz     CFCCheckAll ; n-check all
        mov     di, DataOFFSET FontInfoTable
        add     di,dx  ; check info table for font info
        shl     dx,1           
        add     di,dx  ; check info table for font info
        mov     ax,[si+22]              ;get the font height
        cmp     ax,es:[di]
        jnz     CFCCheckAll ; n-check all
        mov     ax,[si+14]              ;get the font height
        cmp     ax,es:[di+2]
        jnz     CFCCheckAll ; n-check all
	mov	ax,[si+33]		
	cmp	ax,es:[di+4]		
        jnz     CFCCheckAll ; n-check all
        mov     dl,bh
	xor	dh,dh
	mov	CurrentIndex,dx
        jmp     MatchLast   ;y-we have a match (dont inc MRU count)
;
CFCCheckAll:
        mov     cx,NbrofEntries
        dec     cx     ; set cx to the last index
CFCCheckLoop:
        mov     ax,ds
        mov     di,DataOFFSET FontSegTable
        mov     dx,cx
        shl     dx,1
        add     di,dx
        cmp     ax,es:[di]
        jnz     CFCKeepCheck
        mov     di, DataOFFSET FontInfoTable
        add     di,dx  ; check info table for font info
        shl     dx,1
        add     di,dx  ; check info table for font info
        mov     ax,[si+22]              ;get the font height
        cmp     ax,es:[di]
        jnz     CFCKeepCheck ; n-check all
        mov     ax,[si+14]              ;get the font height
        cmp     ax,es:[di+2]
        jnz     CFCKeepCheck ; n-check all
	mov	ax,[si+33]		
	cmp	ax,es:[di+4]		
        jnz     CFCKeepCheck ; n-check all
        mov     dx,cx
        jmp     CFCMatch
CFCKeepCheck:
        dec     cx
        jnz     CFCCheckLoop
public  CFCFontNotOnBoard
CFCFontNotOnBoard:
;
;We don't have the font, set flag so that we add it:
;
        stc                             ;set error return code
	mov	CurrentIndex, -1
        jmp     short CFCExit           ;
;
public  CFCMatch
CFCMatch:
	mov	dh,0     
	mov	CurrentIndex,dx
        assumes es,Data
        push    di
        push    dx
        mov     di,DataOFFSET FontCacheTable
        shl     dx,1
        add     di,dx
        mov     dx,es:[di]
        mov     ax,MRUCounter
        cmp     ax,dx
        jz      exit_mru
        inc     ax
        jnz     no_reset_count
        mov     ax,MRUCounter
        shr     ax,3
        mov     MRUCounter,ax
        push    di
        mov     di,DataOFFSET FontCacheTable
        mov     cx,NbrofEntries
reset_loop:
        mov     ax,es:[di]
        shr     ax,3
        mov     es:[di],ax
        inc     di
        inc     di
        loop    reset_loop
        pop     di
        mov     ax,MRUCounter
        inc     ax
no_reset_count:
        mov     MRUCounter,ax
        mov     es:[di],ax
exit_mru:
        pop     dx
        pop     di
        clc

;
MatchLast:
CFCExit:
        pop     ds                      ;restore DS --> Data
        assumes ds,Data
        mov     LastUsedFont,dl         ;save this font as the last used font
cEnd
;
;
subttl          StrBlt Entry Point
page +
cProc           StrBlt,<FAR,PUBLIC>
;
        parmD   lpDstDev
        parmW   DstxOrg
        parmW   DstyOrg
        parmD   lpClipRect
        parmD   lpString
        parmW   Count
        parmD   lpFont
        parmD   lpDRAWMODE      ; includes background mode and bkColor
        parmD   lpTextForm
;
cBegin  <nogen>                         ;don't fool with the stack until
                                        ;we get to ExtTextOut
;
;First, we must save our caller's far return address. Use CX & BX for this.
;
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_strblt
        int     10h
        pop     ax
endif

if  break_wdeb386 
    int     1
endif
if  break_symdeb
    int     3
endif
        assumes ds,Data
        pop     cx                      ;
        pop     bx                      ;
;
;Now dummy up null parameters for the extra parameters needed by ExtTextOut:
;
        xor     ax,ax                   ;
        push    ax                      ;push a dword for lpCharWidths
        push    ax                      ;
        push    ax                      ;push a dword for lpOpaqueRect
        push    ax                      ;
        push    ax                      ;push a word for Options
        push    bx                      ;push the caller's return address
        push    cx                      ;
        jmp     ExtTextOut              ;now go do the StrBlt using ExtTextOut!
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd    <nogen>                         ;don't generate exit code either
;

sEnd            Code
end
