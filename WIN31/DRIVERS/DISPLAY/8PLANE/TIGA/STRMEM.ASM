;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRMEM.ASM                                                      ;
;                                                                        ;
;  This module contains functions associated with StrBLT.                ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  StrMem()                 - String BLT to memory bitmap                ;
;  GetClipRect()            - Intersect of Clip,opaque,and bitmap rects  ;
;  GetDrawMode()            - Get params from drawmode struct            ;
;  GetFont()                - Get params from fontinfo struct            ;
;  CalculateYClip()         - Calculate parameters for Y clipping        ;
;  CompileString()          - Compile string onto the stack              ;
;  DestinationBitmapCalcs() - General bitmap calculations                ;
;  DrawRect()               - Rectangle draw dispatcher                  ;
;------------------------------------------------------------------------;
;  06/14/91 - added >64K font support - J.Ort                            ;
;  08/27/91 - Clipfix when charwidth table present - MAD                 ;
;  09/03/91 - dfCharTable used if CharWidth table valid - J. Ort
;  11/04/91 - dfltchar was calculated relative to firstchar - JGL        ;
;------------------------------------------------------------------------;
dont_hardcode_struct_members    equ     0
debug_mono      equ     0
break_symdeb    equ     0
break_wdeb386   equ     0
page            ,132
title           StrBLT routines for Memory Bitmaps
.286c
;
.xlist
include         debug.INC
include         CMACROS.INC
include         fontseg.inc
include         externs.inc
.list
;
subttl          Code Area -- Externals etc.
page +
createSeg       _PLANE4,Plane4Seg,word,public,CODE
sBegin          Plane4Seg
externFP        DrawRect_4                      ;in STRMEM4.ASM
externFP        StrMem_4                        ;in STRMEM4.ASM
externFP        PStrMem_4                       ;in PSTRMEM4.ASM
sEnd            Plane4Seg
;
createSeg       _PLANE8,Plane8Seg,word,public,CODE
sBegin          Plane8Seg
externFP        DrawRect_8                      ;in STRMEM8.ASM
externFP        StrMem_8                        ;in STRMEM8.ASM
externFP        PStrMem_8                       ;in PSTRMEM8.asm
sEnd            Plane8Seg
;
sBegin          Code
assumes         cs,Code
assumes         ds,nothing              ;we don't care if DS --> Data or not
;
externNP        my_check_stack          ;in CHKSTK.ASM
externNP        DrawRect_1              ;in STRMEM1.ASM
externNP        StrMem_1                ;in STRMEM1.ASM
externNP        PStrMem_1               ;in PSTRMEM1.ASM
;
;
subttl          StrBLT Main Line
page +
cProc           StrMem,<FAR,PUBLIC>,<si,di>
;
        include STRMEM.INC              ;frame definitions
;

cBegin

if      break_symdeb
        int     3
endif
;
;We want to save the current stack location since we need to restore it
;when leaving StrMem.
;
        cld                             ;
        mov     StackLocationSave,sp    ;save the current location of stack
;
        mov     yClipOffset,0           ;assume no clipping on top
;
;Check out the Count to make sure that we are actually going to do something:
;
        mov     cx,Count                ;

        mov     ax,cx                   ;set return code 0 in case nothing to do
        cwd                             ;
        or      cx,Options              ;
        jnz     SMIntersectClip         ;there's something to do, continue
        jmp     SMGoodExit              ;nothing to do, get out now!
;
SMIntersectClip:
;
;Our next task is to intersect the clipping area:
;
        inc     dx                      ;is count negative (done by CWD)?
        push    dx                      ;(save this for later compare)
        jz      SMGetDrawMode           ;yes, forget the clipping
        cCall   GetClipRect             ;
        jnc     SMGetDrawMode           ;if no carry, there's something to draw
;if     break_wdeb386
;       int     1
;endif
        jmp     SMGoodExit              ;there's nothing to draw
;
SMGetDrawMode:
;
;Now, go collect the DrawMode parameters:
;
        cCall   GetDrawMode             ;
;
;Now, go collect the parameters that we need from the font
;
        cCall   GetFont                 ;
;
;Get the clipping in Y:
;
        pop     cx                      ;CX will be 0 if Count was negative
        jcxz    SMCheckStack            ;no clipping if this is an extent call
        cCall   CalculateYClip          ;
        jnc     SMCheckStack            ;if no carry, there's something to draw
;
SMCheckForOpaqueOnly:
        test    Options,02h             ;are we trying to draw an opaque rect?
        jz      SMGoodExitPoint         ;nope, just get out successfully
        lea     di,OurOpaqueRect        ;SS:DI --> opaque rect
        cCall   DestinationBitmapCalcs  ;
        cCall   DrawRect                ;
;
SMGoodExitPoint:
        jmp     SMGoodExit      ;we're done
;
SMCheckStack:
;
;Prepare the stack to accept our string compilation.  Calculate how many
;bytes we'll need (6 bytes per character in string):
;
        mov     ax,Count                ;
        or      ax,ax                   ;is there a string?
        jz      SMCheckForOpaqueOnly    ;there's no string, check for opaque
        cwd                             ;get absolute value of Count
        xor     ax,dx                   ;
        sub     ax,dx                   ;
        mov     CharCount,ax            ;save this for convenience
        cmp     smBigFont,0
        jnz     overold
        shl     ax,1                    ;*2
        mov     dx,ax                   ;
        shl     dx,1                    ;*4
        add     ax,dx                   ;*6
        jmp     overnew
overold:
        shl     ax,3                    ;*8
overnew:
;
;At this point AX contains the maximum number of bytes of stack needed for
;the string compile.  We tentatively save this and set the stack BELOW this
;address.  It is possible that CompiledStringAddr might change since some
;characters in the string may be eliminated because of X-clipping.
;
;Check to make sure that the stack can support this BLT.  Add 64 bytes to
;compensate for PUSHes and POPs that we may do during the course of the BLT.
;
        add     ax,64                   ;
        mov     dx,sp                   ;save stack pointer over call
        cCall   my_check_stack          ;
        jc      SMBridge          ;if no room, dump out now
;
;Now reset the stack to the position that it was at before the call
;to my_check_stack.
;
        mov     sp,dx                   ;now SS:SP --> place to compile string
        mov     CompiledStringAddr,sp   ;save this for drawing loop
;
;Because Windows (or somebody) goofs with the stack every time a PUSH is
;done (they put the current contents of IP and BP at [SP-6] or something,
;we need to access CompileString through a JUMP instead of a call since
;our return address will be lost as we build the string on the stack by
;PUSHes:
;
        cmp     smBigFont,0
        jnz     ProtectedCompile
        jmp     CompileString
        jmp     SMCompileFinished
SMBridge:
        jmp     SMRestoreStack
ProtectedCompile:
        jmp     PCompileString           ;go do the compile
;
public  SMCompileFinished
SMCompileFinished:
;
;Upon return:
;       DX:AX contains the length of the string.
;
        test    byte ptr Count+1,80h    ;do we just want the string length?
        jz      SMDrawOpaqueRect        ;no, go draw the string
if      debug_mono
        push    ax
        mov     ax,0e39h
        int     10h
        pop     ax
endif
        les     di,lpDrawMode           ;we need to update the BreakErr
        mov     bx,BreakErr             ;
        mov     es:[di+16],bx           ;
        jmp     short SMRestoreStack    ;yes, fix stack and return extents
;
public  SMDrawOpaqueRect
SMDrawOpaqueRect:
;
;If the Options flag has the 2's bit set, we need to draw an opaqueing
;rectangle.
;
        test    Options,02h             ;do we need to draw the opaque rect?
        jz      SMDrawStringOpaqueRect  ;nope, continue
        lea     di,OurOpaqueRect        ;SS:DI --> opaque rect
        cCall   DestinationBitmapCalcs  ;
        cCall   DrawRect                ;
;
public  SMDrawStringOpaqueRect
SMDrawStringOpaqueRect:
        cmp     CharCount,0             ;anything left to draw?
        je      SMGoodExit              ;nope, get out now!
        lea     di,OurBoundingBox       ;SS:DI --> bounding box to draw
        cCall   DestinationBitmapCalcs  ;setup for string AND bounding box
        cmp     OpaqueTextFlag,2        ;are we to draw an opaque background?
        jne     SMStringDispatch        ;nope, go dispatch the string draw
        cCall   DrawRect                ;go draw the bounding box
;
public  SMStringDispatch
SMStringDispatch:
        cmp     smBigFont,0
        mov     al,DstColourFormat      ;
        jnz     ProtectDispatch
        cmp     al,1                    ;is it monochrome?
        jne     SMSD8                   ;nope, go try 8 bpp
        cCall   StrMem_1                ;go do the actual drawing
        jmp     short SMGoodExit        ;that's it!
;
SMSD8:
        cmp     al,8                    ;is it 8 bpp?
        jne     SMSD4                   ;nope
        cCall   StrMem_8                ;go do the actual drawing
        jmp     short SMGoodExit        ;that's it!
;
SMSD4:
        cCall   StrMem_4                ;go do the actual drawing
        jmp     short SMGoodExit        ;that's it!
;
ProtectDispatch:
        cmp     al,1                    ;is it monochrome?
        jne     PSMSD8                   ;nope, go try 8 bpp
        cCall   PStrMem_1                ;go do the actual drawing
        jmp     short SMGoodExit        ;that's it!
;
PSMSD8:
        cmp     al,8                    ;is it 8 bpp?
        jne     PSMSD4                   ;nope
        cCall   PStrMem_8                ;go do the actual drawing
        jmp     short SMGoodExit        ;that's it!
;
PSMSD4:
        cCall   PStrMem_4                ;go do the actual drawing
;
public  SMGoodExit
SMGoodExit:
        xor     ax,ax                   ;
        cwd                             ;
;
public  SMRestoreStack
SMRestoreStack:
        mov     sp,StackLocationSave    ;replace the previous stack location
;
SMExit:
cEnd
;
;
subttl          Clipping, Opaqueing, and Bitmap Clip Intersection
page +
cProc           GetClipRect,<NEAR,PUBLIC>
;
cBegin
;
;We must actually intersect 3 clipping regions here:
;       1) The clipping rectangle.
;       2) The opaqueing rectangle.
;       3) The boundries of the destination bitmap.
;
;First, get the boundries of the destination bitmap:
;
;if     break_wdeb386
;       int     1
;endif
        lds     si,lpDstDev             ;
        xor     dx,dx                   ;starting (X,Y) is always (0,0)
        mov     cx,dx                   ;
        inc     si                      ;make DS:SI --> xExt of bitmap
        inc     si                      ;
        lodsw                           ;get xExt (ending X of bitmap + 1)
        mov     bx,ax                   ;
        lodsw                           ;get yExt (ending X of bitmap + 1)
;
public  GCRIntersectClip
GCRIntersectClip:
;
;Now, intersect this with the clip rect (if there is any).  Note that the
;passed clip rect's ending X & Y are actually 1 greater than the intended
;rectangle.  Thus, the values in AX & BX are correct.
;
;At this point:
;       AX has ending Y of bitmap + 1.
;       BX has ending X of bitmap + 1.
;       CX has starting Y of bitmap.
;       DX has starting X of bitmap.
;
        lds     si,lpClipRect           ;
        mov     di,ds                   ;any clipping rectangle?
        or      di,si                   ;
        jz      GCRIntersectOpaque      ;nope, go try for an opaque rectangle
;
GCRIC_0:
        cmp     [si],dx                 ;is clip rect's xOrg > bitmap's?
        jle     GCRIC_1                 ;nope, continue
        mov     dx,[si]                 ;yes, get clip rect's starting X
;
GCRIC_1:
        cmp     [si+2],cx               ;is clip rect's yOrg > bitmap's?
        jle     GCRIC_2                 ;nope, continue
        mov     cx,[si+2]               ;yes, get clip rect's starting Y
;
GCRIC_2:
        cmp     [si+4],bx               ;is clip rect's xEnd < bitmap's?
        jge     GCRIC_3                 ;nope, continue
        mov     bx,[si+4]               ;yes, get clip rect's ending X
;
GCRIC_3:
        cmp     [si+6],ax               ;is clip rect's yEnd < bitmap's?
        jge     GCRIntersectOpaque      ;nope, continue
        mov     ax,[si+6]               ;yes, get clip rect's ending Y
;
public  GCRIntersectOpaque
GCRIntersectOpaque:
;
;At this point:
;       AX, BX, CX, & DX have the bitmap intersected with the clipping rect.
;
        cmp     Options,0               ;do we use the opaqueing rect at all?
        je      GCRSaveIntersection     ;nope, just save the new clip rect
        lds     si,lpOpaqueRect         ;
        mov     di,ds                   ;is there an opaqueing rect?
        or      di,si                   ;
        jnz     GCRIOSaveClipIntersection
        mov     Options,0               ;if no opaque rect, this is meaningless
        jmp     short GCRSaveIntersection
;
GCRIOSaveClipIntersection:
;
;Because it's possible that we are not to intersect the clip and opaqueing
;rects for drawing the text (but only for drawing an opaqueing rectangle),
;we must save the clipping rectangle/bitmap intersection now.  Then, if the
;Options flag has the 4's bit set, we'll save the opaque/clip/bitmap
;intersection instead.
;
        mov     OurClipRect,dx          ;
        mov     OurClipRect+2,cx        ;
        mov     OurClipRect+4,bx        ;
        mov     OurClipRect+6,ax        ;
;
GCRI0_0:
        cmp     [si],dx                 ;is opaque rect's xOrg > bitmap/clip?
        jle     GCRIO_1                 ;nope, continue
        mov     dx,[si]                 ;yes, get opaque rect's starting X
;
GCRIO_1:
        cmp     [si+2],cx               ;is opaque rect's yOrg > bitmap/clip?
        jle     GCRIO_2                 ;nope, continue
        mov     cx,[si+2]               ;yes, get opaque rect's starting Y
;
GCRIO_2:
        cmp     [si+4],bx               ;is opaque rect's xEnd < bitmap/clip?
        jge     GCRIO_3                 ;nope, continue
        mov     bx,[si+4]               ;yes, get opaque rect's ending X
;
GCRIO_3:
        cmp     [si+6],ax               ;is opaque rect's yEnd < bitmap/clip?
        jge     GCRIOSaveOpaqueRect     ;nope, continue
        mov     ax,[si+6]               ;yes, get opaque rect's ending Y
;
GCRIOSaveOpaqueRect:
;
;It behooves us to check the opaquing rect and unset the Options flag if
;it is a null rectangle.
;
        cmp     dx,bx                   ;bad in X?
        jge     GCRBadOpaqueRect        ;yes, better unset everything
        cmp     cx,ax                   ;bad in Y?
        jge     GCRBadOpaqueRect        ;yes, better unset everything
;
;Now save the opaqueing rectangle (xOrg, yOrg, xEnd, yEnd):
;
        mov     OurOpaqueRect,dx        ;
        mov     OurOpaqueRect+2,cx      ;
        mov     OurOpaqueRect+4,bx      ;
        mov     OurOpaqueRect+6,ax      ;
        jmp     short GCRCheckOpaqueIntersection
;
public  GCRBadOpaqueRect
GCRBadOpaqueRect:
        and     Options,NOT 02h         ;get rid of "draw opaque rect" flag
        jmp     short GCRCheckNullClipRect
;
public  GCRCheckOpaqueIntersection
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
public  GCRSaveIntersection
GCRSaveIntersection:
        mov     OurClipRect,dx          ;
        mov     OurClipRect+2,cx        ;
        mov     OurClipRect+4,bx        ;
        mov     OurClipRect+6,ax        ;
;
public  GCRCheckNullClipRect
GCRCheckNullClipRect:
;
;It's possible that our final intersection produced a clip rect (0,0,0,0).
;Check this out:
;
        mov     ax,OurClipRect          ;get starting X
        cmp     ax,OurClipRect+4        ;is it the same as the ending X?
        jge     GCRNoDraw               ;yes, tell ourselves not to draw
        mov     ax,OurClipRect+2        ;get starting Y
        cmp     ax,OurClipRect+6        ;is it the same as the ending Y?
        jge     GCRNoDraw               ;yes, tell ourselves not to draw
;
GCRGoodExit:
        clc                             ;send back error free return code
        jmp     short GCRExit           ;
;
GCRNoDraw:
        stc                             ;
;
GCRExit:
cEnd
;
;
subttl          Get Parameters from the DrawMode Data Structure
page +
cProc           GetDrawMode,<NEAR,PUBLIC>
;
cBegin
        lds     si,lpDrawMode           ;
        mov     al,[si+2]               ;get the opaque flag
        mov     OpaqueTextFlag,al       ;
        mov     al,[si+4]               ;get the background colour
        mov     BackgroundColour,al     ;
        mov     al,[si+8]               ;get the foreground colour
        mov     ForegroundColour,al     ;
        mov     ax,[si+22]              ;get the CharExtra
        mov     CharExtra,ax            ;
        mov     ax,[si+16]              ;get BreakErr
        mov     BreakErr,ax             ;
        mov     al,[si+12]              ;get TBreakExtra
        mov     BreakHandlingFlag,al    ;this flags if we have to handle breaks
        or      al,al                   ;do we have to get break char stuff?
        jz      GDMExit                 ;n ope, we're done
        mov     ax,[si+14]              ;get BreakExtra
        mov     BreakExtra,ax           ;
        mov     ax,[si+18]              ;get BreakRem
        mov     BreakRem,ax             ;
        mov     ax,[si+20]              ;get BreakCount
        mov     BreakCount,ax           ;
;
GDMExit:
cEnd
;
;
subttl          Get Parameters from the FontInfo Data Structure
page +
ife     dont_hardcode_struct_members    
cProc           GetFont,<NEAR,PUBLIC>
;
cBegin
        lds     si,lpFontInfo           ;
if      debug_mono
        assumes ds,FontSeg
        mov     ax,fsVersion
        mov     al,ah
        add     al,30h
        mov     ah,0eh
        int     10h
        mov     ax,fsPixWidth
        or      ax,ax
        jz      @F
        mov     ax,0e36h
        int     10h
@@:
        assumes ds,nothing
endif
        mov     ax,ds:[0]
        cmp     ax,0300h
        jne     oldversion
        mov     smBigFont,1
        jmp     newversion
oldversion:
        mov     smBigFont,0
newversion:
        mov     ax,[si+22]              ;get height of font
        mov     SrcFontHeight,ax        ;for addressing in font bitmap
        mov     DstFontHeight,ax        ;for addressing in destination bitmap
        mov     ax,[si+20]
        mov     SrcFontWidth,ax
        xor     ax,ax                   ;make sure AH & DH are clear
        cwd                             ;
        mov     al,[si+29]              ;get first code point in font
        mov     FirstChar,ax            ;
;
;Our BreakChar and DefaultChar are passed to us offset from the first code
;point in the font.  This is desirable for our loop.
;
        mov     dl,[si+32]              ;get break character
        mov     BreakChar,dx            ;
        mov     dl,[si+31]              ;get default character
        mov     DefaultChar,dx          ;
        mov     dl,[si+30]              ;get last code point in set
        sub     dx,ax                   ;make it offset from first char in set
        mov     LastChar,dx             ;
        cmp     smBigFont,0
        jnz     ProtectCharW
        lea     ax,[si+52]              ;get pointer to the CharWidth table
        jmp     NotProtect
ProtectCharW:
        lea     ax,[si+82]              ;get pointer to the CharWidth table
NotProtect:
        mov     npCharWidth,ax          ;save address of CharWidth table
GFExit:
cEnd
else
cProc           GetFont,<NEAR,PUBLIC>
;
cBegin
        lds     si,lpFontInfo           ;
        mov     ax,ds:[0]
        cmp     ax,0300h
        jne     oldversion
        mov     smBigFont,1
        jmp     newversion
oldversion:
        mov     smBigFont,0
newversion:
        mov     ax,[si+22]              ;get height of font
        mov     SrcFontHeight,ax        ;for addressing in font bitmap
        mov     DstFontHeight,ax        ;for addressing in destination bitmap
        mov     ax,[si+20]
        mov     SrcFontWidth,ax
        xor     ax,ax                   ;make sure AH & DH are clear
        cwd                             ;
        mov     al,[si+29]              ;get first code point in font
        mov     FirstChar,ax            ;
;
;Our BreakChar and DefaultChar are passed to us offset from the first code
;point in the font.  This is desirable for our loop.
;
        mov     dl,[si+32]              ;get break character
        mov     BreakChar,dx            ;
        mov     dl,[si+31]              ;get default character
        mov     DefaultChar,dx          ;
        mov     dl,[si+30]              ;get last code point in set
        sub     dx,ax                   ;make it offset from first char in set
        mov     LastChar,dx             ;
        cmp     smBigFont,0
        jnz     ProtectCharW
        lea     ax,[si+52]              ;get pointer to the CharWidth table
        jmp     NotProtect
ProtectCharW:
        lea     ax,[si+82]              ;get pointer to the CharWidth table
NotProtect:
        mov     npCharWidth,ax          ;save address of CharWidth table
GFExit:
cEnd
endif
;
;
subttl          Calculate Parameters for Y Clipping
page +
cProc           CalculateYClip,<NEAR,PUBLIC>
;
cBegin
;
;We pre-calculate the Y-clipping parameters now.  That way, in our drawing
;loop, we simply add yClipOffset to the starting offset of our font to
;get to the proper line in the font.  We'll also adjust DstyOrg for top
;clipping and FontHeight for bottom clipping.
;
        mov     ax,DstyOrg              ;
        mov     bx,OurClipRect+2        ;get starting-Y of clip rect
        sub     bx,ax                   ;this gives us nbr of lines to clip
        jle     CYCBottomClip           ;no top clipping
        mov     yClipOffset,bx          ;
        add     ax,DstFontHeight
        sub     DstFontHeight,bx        ;correct the height of font for top
        jle     CYCNoDraw               ;the string is completely clipped!
        add     DstyOrg,bx              ;correct DstyOrg for clip
        jmp     short check_bottom
;
public  CYCBottomClip
CYCBottomClip:
        add     ax,DstFontHeight        ;get ending line of font + 1
check_bottom:
        mov     bx,OurClipRect+6        ;get ending-Y of clip rect + 1
        sub     ax,bx                   ;now AX has nbr of lines to clip
        jle     CYCGoodExit             ;nope, we're done
        sub     DstFontHeight,ax        ;now we're corrected for bottom clip!
        jg      CYCGoodExit             ;if DstFontHeight became negative or 0,
                                        ;the BLT is completely clipped!
;
CYCNoDraw:
        stc                             ;return string completely clipped!
        jmp     short CYCExit           ;
;
CYCGoodExit:
        clc                             ;
;
CYCExit:
cEnd
;
;
subttl          Compile String onto the Stack
page +
cProc           CompileString,<NEAR,PUBLIC>
;
cBegin
;
;This routine must be JMPed to (not called).  It must not PUSH or POP any
;registers except for the compiled code.
;
;Exit:
;       AX contains the xExt of string.
;       DX contains the yExt of string.
;
;The structure of each compiled character will be:
;
;       dw      DstxOrg
;       db      bit offset of code point offset
;       db      nbr of pixels to draw
;       dw      npCodePointOffset into FontInfo (corrected for clipping)
;
        mov     cx,CharCount            ;get nbr of characters in string
        mov     CharLoopCounter,cx      ;make this a loop counter for us
;
;Setup DI to be our running X-coordinate:
;
        mov     di,DstxOrg              ;
        mov     es,seg_lpString         ;ES --> String segment
        mov     ds,seg_lpFontInfo       ;DS --> CharWidth table segment
;
public  CSLoop
CSLoop:
        xor     bx,bx                   ;make sure BH is clear
        mov     si,off_lpString         ;ES:SI --> string
        lods    byte ptr es:[si]        ;get next character in string into BX

if      break_wdeb386
        cmp     al,7bh
        jb      @F
        int     1
@@:
endif

        mov     off_lpString,si         ;save pointer to next character
        mov     bl,al                   ;
;
;Get the offset of the character from the starting code point in the font and
;check the character's validity:
;
        sub     bx,FirstChar            ;is it too low?
        jge     CSLCheckCharTooHigh     ;nope, we're OK
        mov     bx,DefaultChar          ;otherwise, use the default
        jmp     short CSLCheckForBreakChar
;
CSLCheckCharTooHigh:
        cmp     bx,LastChar             ;is it too high?
        jbe     CSLCheckForBreakChar    ;nope, we're OK
        mov     bx,DefaultChar          ;otherwise, use the default
;
CSLCheckForBreakChar:
        mov     CharIsBreakCharFlag,0   ;assume char is not BreakChar
        cmp     bl,byte ptr BreakChar   ;is it the BreakChar?
        jne     CSLGetCharAddress       ;nope, continue
        dec     CharIsBreakCharFlag     ;set the flag
;
CSLGetCharAddress:
        mov     si,npCharWidth          ;now DS:SI --> char width table
        shl     bx,2                    ;each entry is 4 bytes long
        add     si,bx                   ;now DS:SI --> entry in width table
        lodsw                           ;get code point's width in BX
        cmp     seg_lpCharWidths,0      ;is there an external width table?
        jne     Use_Table
        mov     bx,SrcFontWidth         ;is it fixed pitch ?
        or      bx,bx
        jnz     dont_use_table
Use_Table:
        mov     bx,ax                   ;
dont_use_table:
        lodsw                           ;get code point's start address in AX
        add     ax,yClipOffset          ;correct for Y-clipping
        mov     dx,di                   ;DX will contain DstxEnd + 1
;
public  CSLCheckForCharWidthTable
CSLCheckForCharWidthTable:
;
;This is the hard part.  We must now get the type of character width
;handling and calculate the ending X of this character.
;
;At this point, we care about:
;       BX contains the width of the code point.
;       DX & DI contain the DstxOrg for this character.
;
        push    ax                      ;save pointer to character bitmap
        cmp     seg_lpCharWidths,0      ;is there an external width table?
        je      CSLCheckForProportional ;nope, use the normal font width table
if      debug_mono
        push    ax
        mov     ax,0e31h
        int     10h
        pop     ax
endif
        mov     cx,ds                   ;save our DS --> normal CharWidth table
        lds     si,lpCharWidths         ;now DS:SI --> our character's width
        lodsw                           ;get this character's width
        mov     off_lpCharWidths,si     ;save pointer to next CharWidth
        mov     ds,cx                   ;restore saved DS --> normal width table
        or      ax,ax                   ;is CharWidth negative?
        jns     CSLGetCharWidthxEnd     ;nope, continue
        xor     ax,ax                   ;we can't allow negative char widths
;
public  CSLGetCharWidthxEnd
CSLGetCharWidthxEnd:
        add     dx,ax                   ;now DX = ending X of this character + 1
        jmp     short CSLCheckClip      ;we've got start of next character
;
public  CSLCheckForProportional
CSLCheckForProportional:
;
;At this point:
;       BX contains the width of the code point.
;       DI & DX contain the starting DstxOrg.
;
if      debug_mono
        push    ax
        mov     ax,0e34h
        int     10h
        pop     ax
endif
        add     dx,bx                   ;now DX contains end of this char + 1
        add     dx,CharExtra            ;add in any CharExtra we might have
        cmp     BreakHandlingFlag,0     ;is there any break char handling?
        je      CSLCheckClip            ;nope, DX contains the correct value
        cmp     CharIsBreakCharFlag,0   ;is this the BreakChar?
        je      CSLCheckClip            ;nope, DX contains the correct value
;
public  CSLBreakCharHandling
CSLBreakCharHandling:
;
;We have a BreakChar.  Run the proportional font algorithm (see page 151
;of Windows Adaptation Guide):
;
if      debug_mono
        push    ax
        mov     ax,0e35h
        int     10h
        pop     ax
endif
        add     dx,BreakExtra           ;
        mov     ax,BreakRem             ;
        or      ax,ax                   ;is there a breakrem ?
        jz      CSLCheckClip
        sub     BreakErr,ax             ;
        jg      CSLCheckClip            ;
        inc     dx                      ;
        mov     ax,BreakCount           ;
        add     BreakErr,ax             ;
;
public  CSLCheckClip
CSLCheckClip:
        pop     ax                      ;get back y-clip corrected address
        test    byte ptr Count+1,80h    ;do we care about clipping?
        jnz     CSLEndofLoop            ;nope, we only want the Count
if      debug_mono
        push    ax
        mov     ax,0e37h
        int     10h
        pop     ax
endif
;
;Now, handle the X-clipping on the left:
;
;At this point:
;       AX contains the y-clip corrected address of code point.
;       BX contains the code point's width.
;       DX contains the DstxEnd + 1 for this character.
;       DI contains the DstxOrg for this character.
;
        xor     cx,cx                   ;assume no left side clipping
        mov     si,OurClipRect          ;get starting X of clip rect
        sub     si,di                   ;now SI = nbr of pixels to clip off
        jle     CSLCheckRightSideClip   ;if <= 0, there's no left side clip
        sub     bx,si                   ;BX has corrected nbr of pixels to paint
        jg      CSLAdjustLeftSideClip   ;if <=0, there's nothing to draw
;
;This character is completely clipped!  Reduce our count and bump out of this
;run of the loop.
;
        mov     DstxOrg,dx              ;update DstxOrg to new start
        dec     CharCount               ;eliminate this character
        jmp     short CSLEndofLoop      ;and go get the next one
;
public  CSLAdjustLeftSideClip
CSLAdjustLeftSideClip:
;
;At this point:
;       AX contains the Y-clip corrected byte offset of start of character.
;       BX contains nbr of pixels to paint in X.
;       DX contains the DstxEnd for this character.
;       DI contains the DstxOrg for this character.
;       SI contains the amount that we need to clip off the left side.
;
        add     di,si                   ;now DI = starting X on dest (clipped)
        add     DstxOrg,si              ;correct for left clipping
        mov     cx,si                   ;get this for bit offset calc
        shr     si,3                    ;get nbr of bytes to clip off
;
;Now, multiply by the font height to get the proper slice of the font
;bitmap where our starting X is:
;
        push    dx                      ;best save ending X-coordinate
        xchg    ax,si                   ;get nbr of bytes to clip off in AX
                                        ;save starting byte offset in SI
        mul     SrcFontHeight           ;now AX = byte offset of start X
        pop     dx                      ;restore saved ending X-coordinate
;
;By adding the byte offset of the starting X to the Y-clip corrected
;starting byte offset, we obtain the X and Y clip corrected byte offset
;of the starting byte in the source font.
;
        add     ax,si                   ;this is ready to be compiled now
;
;Now we need the bit offset of the clipped starting-X:
;
        and     cl,07h                  ;now CL has the bit offset
;
public  CSLCheckRightSideClip
CSLCheckRightSideClip:
;
;At this point:
;       AX contains the starting byte offset of the code point (clip corrected).
;       BX contains the width of the code point (clip corrected).
;       CL contains the starting bit offset of the code point (clip corrected).
;       DX has the DstxEnd of the character.
;       DI contains the DstxOrg of the character (clip corrected).
;

        mov     si,OurClipRect+4        ;get right side clip

        add     bx,di                   ; Make bx point to end str
        cmp     bx,dx
        jl      CSLUseDX
        sub     si,bx                   ;anything to clip?
        jge     CSLclipok               ;nope, continue
        neg     si                      ;now SI has nbr of pixels to clip
        sub     bx,si                   ;back up out ending x accumulator
        jle     CSLdumpcharacter           
        cmp     dx,bx
        jle     CSLclipok
        mov     dx,bx
        jmp     short CSLclipok
CSLUseDX:
        sub     si,dx                   ;anything to clip?
        jge     CSLclipok               ;nope, continue
        neg     si                      ;now SI has nbr of pixels to clip
        sub     dx,si                   ;back up out ending x accumulator
        jle     CSLdumpcharacter           
        cmp     bx,dx
        jle     CSLclipok
        mov     bx,dx
CSLclipok:
        sub     bx,di                   ; Turn BX back into charw
        jg      CSLFinishCharCompile    ; If any width left, then blit it
CSLdumpcharacter:
        dec     CharCount               ; dump this character
        jmp     short CSLEndofLoop      ;
;
public  CSLFinishCharCompile
CSLFinishCharCompile:
;
;At this point:
;       AX contains the starting offset of the code point bitmap.
;       BL contains the width of the code point corrected for X-clipping
;       CL contains the bit offset of the start of the code point bitmap
;          corrected for left clipping
;       DX contains the DstxEnd + 1 (clip corrected).
;       DI contains the DstxOrg (clip corrected).
;
        push    ax                      ;we can compile this now
        mov     ch,bl                   ;
        push    cx                      ;compile these
        push    di                      ;compile the starting-X
;
public  CSLEndofLoop
CSLEndofLoop:
        mov     di,dx                   ;get start of next character
        dec     CharLoopCounter         ;do a loop maneuver
        jz      CSSaveBoundingRect      ;
        jmp     CSLoop                  ;go do next character
;
public  CSSaveBoundingRect
CSSaveBoundingRect:
;
;At this point:
;       SS:SP --> beginning of compiled string.
;
;Save the string's bounding rectangle in case we need to draw an opaque
;background:
;
        mov     cx,DstxOrg              ;get starting X
        mov     OurBoundingBox,cx       ;

;       add     cx,bx
;       mov     OurBoundingBox+4,cx     ;save ending X + 1

        mov     bx,DstyOrg              ;get starting Y
        mov     OurBoundingBox+2,bx     ;
   
        mov     OurBoundingBox+4,di     ;save ending X + 1

        mov     dx,DstFontHeight        ;return height of string
        add     bx,dx                   ;get ending Y + 1
        mov     OurBoundingBox+6,bx     ;save ending Y + 1
;
;We return the xExt of string in AX and the yExt of string in DX:
;
        mov     dx,SrcFontHeight        ;return height of string
        mov     ax,di                   ;get endingX + 1 into AX
        sub     ax,DstxOrg              ;now AX has xExt of string
        jmp     SMCompileFinished       ;we must JMP back instead of RETurning
;
cEnd    <nogen>
;
subttl          Protect Compile String onto the Stack
page +
cProc           PCompileString,<NEAR,PUBLIC>
;
page
.386
cBegin
;
;This routine must be JMPed to (not called).  It must not PUSH or POP any
;registers except for the compiled code.
;
;Exit:
;       AX contains the xExt of string.
;       DX contains the yExt of string.
;
;The structure of each compiled character will be:
;
;       dw      DstxOrg
;       db      bit offset of code point offset
;       db      nbr of pixels to draw
;       dw      npCodePointOffset into FontInfo (corrected for clipping)
;
        mov     cx,CharCount            ;get nbr of characters in string
        mov     CharLoopCounter,cx      ;make this a loop counter for us
;
;Setup DI to be our running X-coordinate:
;
        mov     di,DstxOrg              ;
        mov     es,seg_lpString         ;ES --> String segment
        mov     ds,seg_lpFontInfo       ;DS --> CharWidth table segment
;
public  PCSLoop
PCSLoop:
        xor     bx,bx                   ;make sure BH is clear
        mov     si,off_lpString         ;ES:SI --> string
        lods    byte ptr es:[si]        ;get next character in string into BX

if      break_wdeb386
        cmp     al,7bh
        jb      @F
        int     1
@@:
endif

        mov     off_lpString,si         ;save pointer to next character
        mov     bl,al                   ;
;
;Get the offset of the character from the starting code point in the font and
;check the character's validity:
;
        sub     bx,FirstChar            ;is it too low?
        jge     PCSLCheckCharTooHigh     ;nope, we're OK
        mov     bx,DefaultChar          ;otherwise, use the default
        jmp     short PCSLCheckForBreakChar
;
PCSLCheckCharTooHigh:
        cmp     bx,LastChar             ;is it too high?
        jbe     PCSLCheckForBreakChar    ;nope, we're OK
        mov     bx,DefaultChar          ;otherwise, use the default
;
PCSLCheckForBreakChar:
        mov     CharIsBreakCharFlag,0   ;assume char is not BreakChar
        cmp     bl,byte ptr BreakChar   ;is it the BreakChar?
        jne     PCSLGetCharAddress       ;nope, continue
        dec     CharIsBreakCharFlag     ;set the flag
;
PCSLGetCharAddress:
        mov     si,npCharWidth          ;now DS:SI --> char width table
        shl     bx,1  ;multiply ax by 6
        mov     ax,bx
        shl     bx,1
        add     bx,ax
        add     si,bx                   ;now DS:SI --> entry in width table
        lodsw                           ;get code point's width in BX
        cmp     seg_lpCharWidths,0      ;is there an external width table?
        jne     PUse_Table
        mov     bx,SrcFontWidth         ;is it fixed pitch ?
        or      bx,bx
        jnz     Pdont_use_table
PUse_Table:
        mov     bx,ax                   ;
Pdont_use_table:
        lodsd                           ;get code point's start address in AX
        xor     edx,edx
        mov     dx,yClipOffset
        add     eax,edx                 ;correct for Y-clipping
        mov     dx,di                   ;DX will contain DstxEnd + 1
;
public  PCSLCheckForCharWidthTable
PCSLCheckForCharWidthTable:
;
;This is the hard part.  We must now get the type of character width
;handling and calculate the ending X of this character.
;
;At this point, we care about:
;       BX contains the width of the code point.
;       DX & DI contain the DstxOrg for this character.
;
        push    eax                      ;save pointer to character bitmap
        cmp     seg_lpCharWidths,0      ;is there an external width table?
        je      PCSLCheckForProportional ;nope, use the normal font width table
if      debug_mono
        push    ax
        mov     ax,0e31h
        int     10h
        pop     ax
endif
        mov     cx,ds                   ;save our DS --> normal CharWidth table
        lds     si,lpCharWidths         ;now DS:SI --> our character's width
        lodsw                           ;get this character's width
        mov     off_lpCharWidths,si     ;save pointer to next CharWidth
        mov     ds,cx                   ;restore saved DS --> normal width table
        or      ax,ax                   ;is CharWidth negative?
        jns     PCSLGetCharWidthxEnd     ;nope, continue
        xor     ax,ax                   ;we can't allow negative char widths
;
public  PCSLGetCharWidthxEnd
PCSLGetCharWidthxEnd:
        add     dx,ax                   ;now DX = ending X of this character + 1
        jmp     short PCSLCheckClip      ;we've got start of next character
;
public  PCSLCheckForProportional
PCSLCheckForProportional:
;
;At this point:
;       BX contains the width of the code point.
;       DI & DX contain the starting DstxOrg.
;
if      debug_mono
        push    ax
        mov     ax,0e34h
        int     10h
        pop     ax
endif
        add     dx,bx                   ;now DX contains end of this char + 1
        add     dx,CharExtra            ;add in any CharExtra we might have
        cmp     BreakHandlingFlag,0     ;is there any break char handling?
        je      PCSLCheckClip            ;nope, DX contains the correct value
        cmp     CharIsBreakCharFlag,0   ;is this the BreakChar?
        je      PCSLCheckClip            ;nope, DX contains the correct value
;
public  PCSLBreakCharHandling
PCSLBreakCharHandling:
;
;We have a BreakChar.  Run the proportional font algorithm (see page 151
;of Windows Adaptation Guide):
;
if      debug_mono
        push    ax
        mov     ax,0e35h
        int     10h
        pop     ax
endif
        add     dx,BreakExtra           ;
        mov     ax,BreakRem             ;
        or      ax,ax                   ;is there a breakrem ?
        jz      PCSLCheckClip
        sub     BreakErr,ax             ;
        jg      PCSLCheckClip            ;
        inc     dx                      ;
        mov     ax,BreakCount           ;
        add     BreakErr,ax             ;
;
public  PCSLCheckClip
PCSLCheckClip:
        pop     eax                      ;get back y-clip corrected address
        test    byte ptr Count+1,80h    ;do we care about clipping?
        jnz     PCSLEndofLoop            ;nope, we only want the Count
if      debug_mono
        push    ax
        mov     ax,0e37h
        int     10h
        pop     ax
endif
;
;Now, handle the X-clipping on the left:
;
;At this point:
;       AX contains the y-clip corrected address of code point.
;       BX contains the code point's width.
;       DX contains the DstxEnd + 1 for this character.
;       DI contains the DstxOrg for this character.
;
        xor     cx,cx                   ;assume no left side clipping
        mov     si,OurClipRect          ;get starting X of clip rect
        sub     si,di                   ;now SI = nbr of pixels to clip off
        jle     PCSLCheckRightSideClip   ;if <= 0, there's no left side clip
        sub     bx,si                   ;BX has corrected nbr of pixels to paint
        jg      PCSLAdjustLeftSideClip   ;if <=0, there's nothing to draw
;
;This character is completely clipped!  Reduce our count and bump out of this
;run of the loop.
;
        mov     DstxOrg,dx              ;update DstxOrg to new start
        dec     CharCount               ;eliminate this character
        jmp     short PCSLEndofLoop      ;and go get the next one
;
public  PCSLAdjustLeftSideClip
PCSLAdjustLeftSideClip:
;
;At this point:
;       AX contains the Y-clip corrected byte offset of start of character.
;       BX contains nbr of pixels to paint in X.
;       DX contains the DstxEnd for this character.
;       DI contains the DstxOrg for this character.
;       SI contains the amount that we need to clip off the left side.
;
        add     di,si                   ;now DI = starting X on dest (clipped)
        add     DstxOrg,si              ;correct for left clipping
        mov     cx,si                   ;get this for bit offset calc
        shr     si,3                    ;get nbr of bytes to clip off
;
;Now, multiply by the font height to get the proper slice of the font
;bitmap where our starting X is:
;
        push    dx
        shl     esi,16                      ;best save ending X-coordinate
        shr     esi,16
        xchg    eax,esi                   ;get nbr of bytes to clip off in AX
                                        ;save starting byte offset in SI
        mul     SrcFontHeight           ;now AX = byte offset of start X
        pop     dx                      ;restore saved ending X-coordinate
;
;By adding the byte offset of the starting X to the Y-clip corrected
;starting byte offset, we obtain the X and Y clip corrected byte offset
;of the starting byte in the source font.
;
        add     eax,esi                   ;this is ready to be compiled now
;
;Now we need the bit offset of the clipped starting-X:
;
        and     cl,07h                  ;now CL has the bit offset
;
public  PCSLCheckRightSideClip
PCSLCheckRightSideClip:
;
;At this point:
;       AX contains the starting byte offset of the code point (clip corrected).
;       BX contains the width of the code point (clip corrected).
;       CL contains the starting bit offset of the code point (clip corrected).
;       DX has the DstxEnd of the character.
;       DI contains the DstxOrg of the character (clip corrected).
;
        mov     si,OurClipRect+4        ;get right side clip

        add     bx,di                   ; Make bx point to end str
        cmp     bx,dx
        jl      PCSLUseDX
        sub     si,bx                   ;anything to clip?
        jge     PCSLclipok              ;nope, continue
        neg     si                      ;now SI has nbr of pixels to clip
        sub     bx,si                   ;back up out ending x accumulator
        jle     PCSLdumpcharacter
        cmp     dx,bx
        jle     PCSLclipok
        mov     dx,bx
        jmp     short PCSLclipok
PCSLUseDX:
        sub     si,dx                   ;anything to clip?
        jge     PCSLclipok              ;nope, continue
        neg     si                      ;now SI has nbr of pixels to clip
        sub     dx,si                   ;back up out ending x accumulator
        jle     PCSLdumpcharacter
        cmp     bx,dx
        jle     PCSLclipok
        mov     bx,dx
PCSLclipok:
        sub     bx,di                   ; Turn BX back into charw
        jg      PCSLFinishCharCompile   ; If any width left, then blit it
PCSLdumpcharacter:
        dec     CharCount                      ;dump this character
        jmp     short PCSLEndofLoop      
public  PCSLFinishCharCompile
PCSLFinishCharCompile:
;
;At this point:
;       AX contains the starting offset of the code point bitmap.
;       BL contains the width of the code point corrected for X-clipping
;       CL contains the bit offset of the start of the code point bitmap
;          corrected for left clipping
;       DX contains the DstxEnd + 1 (clip corrected).
;       DI contains the DstxOrg (clip corrected).
;
        push    eax                      ;we can compile this now
        mov     ch,bl                   ;
        push    cx                      ;compile these
        push    di                      ;compile the starting-X
;
public  PCSLEndofLoop
PCSLEndofLoop:
        mov     di,dx                   ;get start of next character
        dec     CharLoopCounter         ;do a loop maneuver
        jz      PCSSaveBoundingRect      ;
        jmp     PCSLoop                  ;go do next character
;
public  PCSSaveBoundingRect
PCSSaveBoundingRect:
;
;At this point:
;       SS:SP --> beginning of compiled string.
;
;Save the string's bounding rectangle in case we need to draw an opaque
;background:
;
        mov     cx,DstxOrg              ;get starting X
        mov     OurBoundingBox,cx       ;

;       add     cx,bx
;       mov     OurBoundingBox+4,cx     ;save ending X + 1

        mov     bx,DstyOrg              ;get starting Y
        mov     OurBoundingBox+2,bx     ;
   
        mov     OurBoundingBox+4,di     ;save ending X + 1

        mov     dx,DstFontHeight        ;return height of string
        add     bx,dx                   ;get ending Y + 1
        mov     OurBoundingBox+6,bx     ;save ending Y + 1
;
;We return the xExt of string in AX and the yExt of string in DX:
;
        mov     dx,SrcFontHeight        ;return height of string
        mov     ax,di                   ;get endingX + 1 into AX
        sub     ax,DstxOrg              ;now AX has xExt of string
        jmp     SMCompileFinished       ;we must JMP back instead of RETurning
;
cEnd    <nogen>
;
;
subttl          General Bitmap Calculations
page +
cProc           DestinationBitmapCalcs,<NEAR,PUBLIC>
;
cBegin
;
;Entry:
;       SS:DI --> a rectangle data structure to draw.
;Exit:
;       SS:DI are preserved.
;       DS:SI --> Destination BITMAP structure
;
        lds     si,lpDstDev             ;DS:SI --> dest's BITMAP data structure
        mov     al,[si+9]               ;get destination colour format
        mov     DstColourFormat,al      ;
        mov     ax,ss:[di+2]            ;get the starting Y-coordinate
        xor     bx,bx                   ;assume bitmap isn't huge
        xor     dx,dx                   ;
        mov     cx,[si+22]              ;get huge bitmap flag

if      no_hard_inc
        mov     DstSegmentAdjust,cx
endif   ;no_hard_inc

        jcxz    DBCCalcStartingLine     ;if bitmap not huge, continue
;
;Since we always draw the opaqueing rectangle first, we can save the bitmap
;starting X & Y stuff here.  The string draw stuff will replace any of the
;opaque stuff that might exist.
;
        call    far ptr GetHugeBitmapParams     ;
;
DBCCalcStartingLine:
        mov     DstScanlinesLeftInSeg,cx;
        mov     DstScanlinesPerSeg,dx   ;save returned parameters
        mov     dx,[si+6]               ;get nbr of bytes per line
        mov     DstBytesPerLine,dx      ;
        mul     dx                      ;now AX has address of starting line
        mov     dx,[si+12]              ;get to proper segment in bitmap
        add     dx,bx                   ;
        mov     seg_DstBitmapAddr,dx    ;
        mov     dx,[si+10]              ;get to line's offset in bitmap
        add     dx,ax                   ;
        mov     off_DstBitmapAddr,dx    ;
;
DBCExit:
cEnd
;
;
subttl          Rectangle Draw Dispatcher
page +
cProc           DrawRect,<NEAR,PUBLIC>
;
cBegin
        mov     al,DstColourFormat      ;we dispatch via colour format
        cmp     al,1                    ;are we mono?
        jne     DR8                     ;nope
        cCall   DrawRect_1              ;
        jmp     short DRExit            ;
;
DR8:
        cmp     al,8                    ;are we 8 bpp?
        jne     DR4                     ;nope
        cCall   DrawRect_8              ;
        jmp     short DRExit            ;
;
DR4:
        cCall   DrawRect_4              ;
;
DRExit:
cEnd
;
;
subttl          Huge Bitmap Processing
page +
cProc           GetHugeBitmapParams,<FAR,PUBLIC>
;
cBegin          <nogen>
;
;Entry:
;       AX contains the starting Y-coordinate.
;       CX contains the segment-to-segment increment (always = 1000H).
;       DS:SI points at the BITMAP data structure.
;Exit:
;       AX will contain the scanline offset into the correct segment.
;       BX contains "adder" to be added to get the starting segment of bitmap.
;       CX has nbr of lines left till the end of our segment.
;       DX contains scanlines per segment.
;       DS:SI will still point at the BITMAP data structure.
;
;First determine the starting segment:
;
        assumes ds,nothing
        mov     dx,[si+24]              ;Get # scans per segment
        xor     bx,bx                   ;BX will contain final segment adder
                                        ;to add to starting bitmap segment
;
GHBHugeBitmapSegmentLoop:
        add     bx,cx                   ;add segment-to-segment increment
        sub     ax,dx                   ;if AX becomes negative, we
                                        ;have reached the proper 64K
        jns     GHBHugeBitmapSegmentLoop;Not in current segment, try next
        add     ax,dx                   ;AX will now have Y-coordinate
                                        ;within our segment
        sub     bx,cx                   ;and BX will have adder to
                                        ;correct segment
        mov     cx,dx                   ;get total # of scanlines in
                                        ;segment
        sub     cx,ax                   ;now CX has nbr of scanlines
                                        ;that we can do in our 1st segment
        retf                            ;return to caller
cEnd            <nogen>
;
sEnd            Code
end
