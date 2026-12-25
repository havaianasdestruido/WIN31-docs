page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: StrBlt
;
; Entry Points: None
;
; Publics: AdapterStrBlt
;
; Externals: StartCache (in getfont.asm)
;            CacheMiss  (in getfont asm)
;
; Local Routines: ASBStandardBlit
;                 ASBJustifiedBlit
;                 ASBCharWidthsBlit
;                 ASBDrawTextBackground
;
; Assumptions:
;
; Programmer: P.R.Hardman
;
; Version: 3.00
;
; Date: 24 July 1991
;
; Change Activity:
;                 <P040> 30/4/90 Correct draw of background rectangle - set the
;                                correct extent to Eway.
;                 <P021> 16/5/90 Display last character of font!
;                 <P101>  6/6/90 Test for a valid background rectangle
;                 <P141> 12/7/90 1)Increment of CharWidths table pointermoved so
;                                that the increment is not done for Case 4 & 5
;                                if we are banding for MemoryStrBlt.
;                                2)Overlapping characters in CharWidths drawn in
;                                full.
;                 <B027< 15/7/91 Overlapping characters in opaque Justified
;                                text drawn in full.
;             Version 3.00 PRH   A major rewrite to blit opaque backgrounds on
;                                the fly instead of in full before drawing the
;                                text. EnBolding is supported as part of this
;                                change.
;            <P910< 9/Oct/91 PRH Correct algorithm for drawing ending opaque
;                                rectangle.
;          <P2210< 22/Oct/91 PRH Correct CharWidth blit. Do not try to cache or
;                                draw a zero width character.
;
;******************************************************************************

.286                    ;make 16-bit segments
.xlist
include cmacros.inc
include xdata.inc
include xequ.inc
include xmac.inc
include xgdidefs.inc
.list

createSeg   _ETOCODE, tCode, word, public, CODE

sBegin   tCode

externNP        StartCache              ;in GETFONT.ASM
externNP        CacheMiss               ;in GETFONT.ASM
externNP        GetStringxExtent        ;in STREXT.ASM

assumes cs,tCode
assumes ds,Data

;******************************************************************************
;This routine exists so that we set up a stack frame which is correct for
;our common ExtTextOut stack frame.  It's never called but allows us to make
;references to stuff on the stack frame.

cProc   ExtTextOutDummy,<FAR>
.xlist
include  textout.inc                    ;contains stack definitions
.list
cBegin  <nogen>
cEnd    <nogen>
page

.386                                    ;allow use of 80386 register set


cProc   AdapterStrBlt,<NEAR,PUBLIC>
cBegin

        assumes ds,Data

;==============================================================================
; Part 1:
; Initialise some local variables.
;
; Entry: ES:EDI -> FONTINFO
;        GS:BX  -> Adapter memory reg base
;

ASBSetLocals:
        mov     sTextMix,text_opaque_mix     ;assume opaque text

        cmp     sOpaqueFlag,OPAQUE           ;IF NOT opaque
        je      short ASBClearFlags
        mov     sTextMix,text_transp_mix     ; THEN load the transparent mix

ASBClearFlags:
        and     sBlitFlags, NOTOPAQUEND ;clear some flags
        and     sBlitFlags, NOTKERNING

;==============================================================================
; Part 2:
; Test to see if we have to draw an Opaque rectangle, and if so then draw it.
; If the y coordinates of the rectangle coincide with those of the string
; then we will only draw that part of the opaque rectangle to the left of
; the string for now.
;
; GS:BX  -> Adapter memory base address

ASBTestForOpaqueRect:

        test     Options.low_word,02h   ;IF there is an opaque rect
        jz       ASBStartCache

                                        ; THEN get some rectangle parameters
        mov     ax,sOurOpaqueRect.rwidth        ;get the width
        dec     ax                              ;decrement it for the hardware
        mov     cx,sOurOpaqueRect.top           ;get the top
        mov     dx,sOurOpaqueRect.rheight       ;get the height


; Test if we can draw an Anti-Flash type rectangle
        cmp     Count,0                       ;IF there is text to draw
        je      short ASBDrawOpaqueRectangle

        cmp     sOpaqueFlag, OPAQUE           ; AND IF text is opaque
        jne     short ASBDrawOpaqueRectangle

        cmp     cx, DestyOrg                  ; AND IF rect.top = destination
        jne     short ASBDrawOpaqueRectangle

        cmp     dx, sPattyExt                 ; AND IF rect.height = text height
        jne     short ASBDrawOpaqueRectangle


public ASBDrawShortRectangle
ASBDrawShortRectangle:                        ;THEN we can do anti-flash

        or      sBlitFlags, OPAQUEND          ; need to check the end later!

        mov     ax,DestxOrg                   ;get the width to draw
        sub     ax, sOurOpaqueRect.left
        dec     ax                            ;decrement it for the hardware
        jl      short ASBStartCache           ; no left rectangle to draw!



ASBDrawOpaqueRectangle:
;                         AX = h/w width
;                         CX = rect.top
;                         DX = rect.height

        waitshort                       ;check the adapter isn't busy

        memregwrite  dim1,ax            ;set width to the adapter

        dec     dx                      ;decrement height for the hardware
        memregwrite  dim2,dx            ;set height to the adapter

        shl     ecx,16                  ;shift y-origin to high word
        mov     cx,sOurOpaqueRect.left          ;get the x-origin
        memregwrite  dest_map,ecx               ;set the y/x-origins

        mov     ax,sBackgroundColour            ;set foreground = background
        memregwrite  fg_colour,ax
        memregwrite  bg_colour,ax

        memregwrite  mix, text_opaque_mix       ;set the mix

        mov     eax, sOurPixelOp                ;get the destination map
        memregwrite  pixel_op, eax              ;blit the opaque rectangle

ASBCheckForNoText:
        cmp     Count,0                         ;is that all we have to do?
        je      ASBGoodExit                     ;yes, get out now

;==============================================================================
; Part 3:
; Call the Cache Manager to take care of cacheing the font.
; If the current font is to be the System Font it will be cached now, otherwise
; a blank FontTable will be set up ready for demand cacheing in the character
; blit loops.
; At Call   --  ES:EDI -> FONTINFO
;               GS:BX -> Adapter memory register base
; At Return --  CF set if the font could not be cached
;               CF cleared and a near pointer to the FontTable in
;               spCurrentFontTable if the cacheing was successful
;
public ASBStartCache
ASBStartCache:

        cCall   StartCache              ;call the Cache Manager
        jc      ASBFontError            ;get out if font could not be cached

;==============================================================================
; Part 4:
; Initialise the adapter with scissor rectangle, map, colours, etc.
;
; ES:EDI -> FONTINFO
; GS:BX  -> Adapter memory base address

ASBSetClipRect:
; First load some regs to reduce the wait time if we drew an opaque rectangle..

        movzx   ecx,sOurClipRect.left   ;get y/x-origin to ECX (y-org = 0)

        mov     ax,sOurClipRect.right
        sub     ax,cx                   ;calculate mask map width
        dec     ax                      ;adjust width for adapter

        mov     dx,sBackgroundColour    ;get bg colour

        waitshort                       ;now make sure the adapter is not busy

        memregwrite  pi_map_index,maskmap  ;point to the mask map

        memregwrite mask_org,ecx        ;set the mask Y/X-origin to the adapter

        memregwrite  pi_map_width,ax    ;set width to the adapter

        memregwrite  pi_map_height,4095 ;set maximum Eway height to the adapter

        memregwrite  bg_colour,dx       ;set bg colour to adapter

        mov     ax,sForegroundColour    ;set fg colour
        memregwrite  fg_colour,ax       ; to adapter

        memregwrite  pi_map_index,mapc  ;Map C will be the only map referenced
                                        ; throughout the blits

        memregwrite  pi_map_format,motorola+one_bit_per_pixel   ;set map format

        mov     ax,sFontHeight
        dec     ax                      ;decrement for the adapter
        memregwrite  pi_map_height,ax   ;set height of map

        mov     ax,sPattyExt
        dec     ax                      ;decrement for the adapter
        memregwrite  dim2,ax            ;set y-extent

;==============================================================================
; Part 5:
; Initialise common pointers etc. and jump to the appropriate blit routine
;
; ES:EDI -> FONTINFO
; GS:BX  -> Adapter memory base address

ASBInitialiseForBlit:

        mov     ax, DestyOrg                     ;copy y-origin to local
        mov     word ptr sCharOrgs.ycoord, ax     ;variable

        movzx   esi,spCurrentFontTable  ;DS:ESI -> FontTable

        add     di,dfCharTable          ;ES:EDI -> FONTINFO.dfCharTable
        add     di,CharTableDelta       ;adjust DI for >64K/64K fonts

        xor     edx,edx
        lfs     dx,lpString             ;FS:EDX -> String

        mov     word ptr sOurPixelOp,TEXT_BLIT   ;set up the pixel op

        cmp     seg_lpCharWidths,0      ;IF there is a Character Widths table
        jne     ASBCharWidthsBlit       ; THEN do that sort of blit

ASBTryJustified:
        cmp     sJustifyFlag,0          ;IF there is justification to be done
        jne     ASBJustifiedBlit        ; THEN do that sort of blit

ASBTryCharExtra:
        cmp     sCharExtra,0            ;IF there is CharExtra space to add
        jne     ASBJustifiedBlit        ; THEN do that sort of blit

                                        ; ELSE it's a Standard blit

;******************************************************************************
;
; Routine Name: ASBStandardBlit
;
; Routine Type: Local
;
; Purpose: To blit the character string from the font cache to the destination
;          map as set by the caller of AdapterStrBlt.
;          Characters are spaced on the destination according to the widths
;          given in the FONTINFO data structure.
;          The Expressway scissor is only used to clip those characters which
;          lie across the clip rectangle left and right boundaries.
;          There are five possible positions wrt the ClipRect for each font
;          character:-
;            Case 1 -- the character is entirely to the left of the ClipRect
;            Case 2 -- the character overlaps the left edge of ClipRect
;            Case 3 -- the character is entirely within the ClipRect
;            Case 4 -- the character overlaps the right edge of ClipRect
;            Case 5 -- the character is entirely to the right of ClipRect
;
;          The string is taken one character at a time and the location of
;          each character is identified. The character is then either discarded
;          (Case 1), blitted with scissoring (Cases 2 and 4) or blitted
;          without scissoring (Case 3). If Case 5 is detected then the blit is
;          finished and we return to the main line.
;          The Count is decremented in all cases. The DestxOrg is updated in
;          all cases except 4 and 5. This is done for MemoryStrBlt.
;          The code is optimised for the fastest path in Case 3 (the most
;          common case). This makes for some untidy code, but you can't have
;          it all ways! This 'Scissor when needed' adds 12 cycles over the
;          vanilla 'scissor always' code, and saves nnuS on a 12x20 character.
;
;
; Variables:
;
; Stack Variables: sDestxOrg, sDestyOrg, sPattyOrg,
;                  sFirstChar, sLastChar, sDefaultChar
;                  sOurPixelOp
;                  String, Count
;
; Assumptions:
;
; At Entry:  DS:ESI -> current FontTable          (in our Data segment)
;            ES:EDI -> FONTINFO.dfCharTable       (Who knows where)
;            FS:EDX -> String                     (Who knows where)
;            GS:BX  -> Adapter register base      (Who knows where)
;
; At Exit: String, DestxOrg, and Count will be modified by this routine
;
;******************************************************************************

public ASBStandardBlit
ASBStandardBlit:

;------------------------------------------------------------------------------
; Get the codepoint and validate it
;

ASBSLoop:
;        mov     dx,off_lpString         ;get the pointer offset
        movzx   edx,off_lpString        ;<XX< get the pointer offset
        movzx   eax,byte ptr fs:[edx]   ;get the next codepoint
        inc     off_lpString            ;increment pointer offset

; AL = codepoint

        cmp     sLastChar,al            ;is the codepoint off end of font?
        jb      ASBSUseDefault    ;<P021> yes, replace with the default
        sub     al,sFirstChar           ;subtract off first code point in set
        jb      ASBSUseDefault    ;if codepoint is bad, replace it

;------------------------------------------------------------------------------
; Get the character width from FONTINFO and the x-origin for this character.
; Update the DestxOrg for the next character and keep current x-origin
;
; EDX HIGH = 0
; AL = codepoint offset

ASBSGetWidth:
        mov     dx,ax                   ;we'll use DX for the offset
        shl     dx,1                    ;char offset * 2
        cmp     CharTableDelta,0        ;is it a >64K font?
        je      short ASBSGetFontWidth
        add     dx,ax                   ;char offset * 3

ASBSGetFontWidth:
        mov     dx,es:[edi+(edx*2)]     ;get font character pixel width

ASBSGetxOrg:
        mov     cx, sBoldExtra          ;get any extra width
        add     cx, dx                  ;add on the font width
        xchg    DestxOrg, cx            ;swap width and this_destXorg
        add     DestxOrg, cx            ;update DestxOrg for next character

ASBSTestIfBlit:
        or      dx,dx                   ;IF the font pixel_width is zero
        jz      ASBSLoopEnd             ; THEN no need to draw the character

;------------------------------------------------------------------------------
; Now set scissor on or off as required.
;
; AL  = codepoint offset
; CX  = this_destXorg
; DX  = font pixel_width

ASBSSetScissor:
        mov     word ptr sCharOrgs.xcoord, cx ;save this_destXorg for blit

        cmp     sOurClipRect.left,cx    ;IF case 1 or 2 (clip.l r of x-org)
        jg      ASBSCases1And2          ; THEN sort those out

        mov     cx, DestxOrg            ;get the next blit origin

        cmp     sOurClipRect.right,cx   ;IF case 4 or 5 (clip.r l of next x-org)
        jl      ASBSCases4And5          ; THEN sort those out

                                        ; ELSE it's case 3 -- set scissor off
        mov     byte ptr sOurPixelOp,SCISSOR_OFF

;------------------------------------------------------------------------------
; Now we know we have to blit this character. Get the pixel map base address
; from the Font Table
;
; AL  = codepoint offset
; DX  = font pixel_width

ASBSGetCacheAddress:
        mov     ecx,ds:[esi+(eax*4)]    ;get the Font Table entry
        or      ecx,ecx                 ;IF character is not cached
        jz      ASBSCacheMiss           ; THEN call the cache manager

;------------------------------------------------------------------------------
; Now we can at last blit the character from the cache to the screen.
;
; AL = codepoint offset (no longer needed)
; DX  = font pixel_width
; ECX = pixel map base address
;

ASBSDoBlit:
        waitshort                               ;wait until adapter is idle

        memregwrite    pi_map_base_ptr,ecx      ;set start of map

        mov     cx, sTextMix                    ;set the correct mix
        memregwrite    mix, cx

        mov     cx,sPattyOrg                    ;get pattern y-origin
        shl     ecx,16                          ;pattern x-origin = 0
        memregwrite    patt_map,ecx             ;set pattern y/x-origin

        mov     ax,dx                           ;copy pixel-width
        dec     ax                              ;decrement width for hardware
        memregwrite    dim1,ax                  ;set character font pixel_width

; Round up font pixel_width to give pattern map pixel_width - 1
        or      al,07h                          ;yes, it does work!

        memregwrite    pi_map_width,ax          ;set pattern pixel map width

        mov      ecx, sCharOrgs
        memregwrite    dest_map,ecx             ;set destination y/x-origin


        mov     eax,sOurPixelOp                 ;get the text blit constant
        memregwrite    pixel_op,eax             ;do the blit

; Now enbold the character if required
;
; EAX = pixel op
; ECX = Char dest origin
; DX  = font width
;
         test    sBlitFlags, BOLDING    ;IF we must enbold (extra width)
         jz      short ASBSLoopEnd

         cmp     sOpaqueFlag,OPAQUE      ;THEN IF in opaque mode
         jne     short ASBSEnBold        ;

public ASBSBlitExtra
ASBSBlitExtra:                          ;     THEN draw the extra BG pixel
        add     cx,dx                   ; add font width to dest x-origin
        mov     ax,sBackgroundColour    ; get colour
        waitshort                       ;wait until adapter is idle
        memregwrite    dim1, BOLD_EXTRA ; set the extra width+1 to the h/ware
        memregwrite    dest_map,ecx     ;set destination y/x-origin

        memregwrite  fg_colour,ax       ;set foreground = background

        mov     eax, sOurPixelOp
        mov     ah, BG_BLIT             ; set pattern = fg
        memregwrite    pixel_op,eax     ;do the blit
        sub     cx,dx                   ;point back to character origin


public ASBSEnBold
ASBSEnBold:

                                        ;ELSE enbold the character..
        dec     dx                      ;decrement font width for h/w
        inc     cx                      ;blit char one pixel to right
        mov     ax,sPattyOrg            ;get pattern y-origin
        shl     eax,16                  ;pattern x-origin = 0

;         EAX = pattern y/x origin
;         ECX = Char dest origin
;         DX  = font width

        waitshort                       ;now wait until adapter is idle
        memregwrite    dim1,dx          ; set the width to the h/ware

        memregwrite    patt_map, eax    ;set pattern y/x-origin

        memregwrite    dest_map, ecx    ;set destination y/x-origin

        memregwrite    mix, text_transp_mix ;set the mix

        mov     cx,sForeGroundColour    ;set foreground colour
        memregwrite  fg_colour,cx

        mov     eax, sOurPixelOp        ;load pixel op
        memregwrite    pixel_op,eax     ;do the blit


ASBSLoopEnd:
        dec     Count
        jnz     ASBSLoop               ;do next character if there is one

;------------------------------------------------------------------------------
; We come here if we find we have nothing more to do - either the count is
; zero or we've fallen off the right of the Clip Rectangle.
; Just leave to the Adapter String Blt good exit point.
;

ASBSGoodExit:
        jmp     ASBGoodExit       ;we've done it all

;------------------------------------------------------------------------------
; The codepoint was outwith the defined font. Replace it with the Default
; character offset.

ASBSUseDefault:
        mov     al,sDefaultChar         ;load up the default character offset
        jmp     ASBSGetWidth      ;back to main line

;------------------------------------------------------------------------------
; Here we differentiate between scissor cases 1 and 2
;

ASBSCases1And2:
        mov     cx, DestxOrg            ; get the next blit origin

        cmp     sOurClipRect.left,cx    ;IF it's case 2 (clip.l l of next x-org)
        jl      ASBSGetCacheAddress     ; THEN  get on with the blit
        jmp     short ASBSLoopEnd       ;  ELSE it's case 1 - try next char

;------------------------------------------------------------------------------
; Here we differentiate between scissor cases 4 and 5. If we are banding for
; MemoryStrBlt then we don't blit the character in either case.
;

ASBSCases4And5:
        cmp     sBanding,TRUE            ;IF we are banding
        je      short ASBSCases4And5Exit ; THEN exit now

        mov     byte ptr sOurPixelOp,SCISSOR_ON ;ELSE assume case 4

        mov     cx, word ptr sCharOrgs.xcoord;get this char's x-org back
        cmp     sOurClipRect.right,cx   ;IF it's case 4 (clip.r right of x-org)
        jg      ASBSGetCacheAddress     ; THEN get on with the blit
                                        ;  ELSE it's case 5
ASBSCases4And5Exit:
        mov     cx, word ptr sCharOrgs.xcoord ;get this char's x-org back
        mov     DestxOrg, cx            ;restore DestxOrg for MemoryStrBlt
        jmp     short ASBSGoodExit      ;and get out as we've finished

;------------------------------------------------------------------------------
; We come here if there was a cache miss (cache table entry was zero). Call
; the cache manager to try to cache the character. If, when we return from
; that, the character is still not cached then we leave to the Adapter String
; Blt bad exit.
;

ASBSCacheMiss:
        cCall   CacheMiss               ;call the cache manager
        mov     ecx,ds:[esi+(eax*4)]    ;try the Cache Table entry again
        or      ecx,ecx                 ;IF the character got cached
        jnz     ASBSDoBlit              ; THEN carry on with the blit
        jmp     ASBFontError            ;  ELSE leave via the error exit


;******************************************************************************
;
; Routine Name: ASBJustifiedBlit
;
; Routine Type: Local
;
; Purpose: To blit the character string from the font cache to the destination
;          map as set by the caller of AdapterStrBlt.
;          Justification has to be done on the string according to the
;          algorithm given in a note to the DRAWMODE structure description in
;          the Microsoft Windows 3.0 DDK.
;          If either CharExtra or BreakExtra are negative and Opaque text is
;          specified then the background for each character is drawn on the fly
;          before drawing the character. The character is then drawn in
;          transparent mode so that it can overlap preceding characters.
;          If CharExtra/BreakExtra are positive then any extra background pixels
;          are drawn on the fly after the character has been drawn.
;          Enbolding consists of adding an extra pixel between each character
;          and redrawing the character transparently, shifted one pixel to the
;          right.
;
; Variables:
;
; Stack Variables: sDestxOrg, sDestyOrg, sPattyOrg,
;                  sOpaqueFlag, sJustifyFlag
;                  sFirstChar, sLastChar, sDefaultChar, sBreakChar
;                  sBreakExtra, sBreakRem, sCharExtra
;                  String, Count
;
; Assumptions:
;
; At Entry:  DS:ESI -> current FontTable          (in our Data segment)
;            ES:EDI -> FONTINFO.dfCharTable       (Who knows where)
;            FS:EDX -> String                     (Who knows where)
;            GS:BX  -> Adapter register base      (Who knows where)
;
; At Exit: String, DestxOrg, and Count will be modified by this routine
;
;******************************************************************************


;------------------------------------------------------------------------------
; First test to see if we need to kern opaque text.
;

ASBJustifiedBlit:
        cmp     sOpaqueflag, OPAQUE             ;IF we are in OPAQUE
        jne     short ASBJLoop

        cmp     sCharExtra,0                    ; AND IF Char Extra is neg
        jl      short ASBJSetupForKerning

        cmp     sBreakExtra,0                    ; OR IF BreakExtra is neg
        jge     short ASBJLoop

ASBJSetupForKerning:
        or      sBlitFlags, KERNING           ;set the flag
        mov     sTextMix, text_transp_mix     ;set the mix for the character
        mov     ax, DestxOrg                  ;initialise LastCharEnd
        mov     sLastCharEnd, ax


;------------------------------------------------------------------------------
; Get the codepoint and validate it
;

ASBJLoop:
        movzx   edx,off_lpString         ;get the pointer offset
        movzx   eax,byte ptr fs:[edx]   ;get the next codepoint
        inc     off_lpString            ;increment pointer offset

; AL = codepoint

        cmp     sLastChar,al            ;is the codepoint off end of font?
        jb      short ASBJUseDefault    ;<P021> yes, replace with the default
        sub     al,sFirstChar           ;subtract off first code point in set
        jb      short ASBJUseDefault    ;if codepoint is bad, then replace it

;------------------------------------------------------------------------------
; Now we compute the extra width of this character and update the DestxOrg
; parameter.
;
; AL  = codepoint offset
;

ASBJGetExtraWidth:
        mov     cx,sCharExtra           ;initialise with any CharacterExtra

        cmp     sBreakChar,al           ;IF the character is the break char
        jne     short ASBJSaveExtraWidth
        cmp     sJustifyFlag,0          ; THEN IF justify is on
        je      short ASBJSaveExtraWidth

                                        ;  THEN perform DDA
        add     cx,sBreakExtra          ;width = width + BreakExtra
        mov     dx,sBreakErr            ;BreakErr = BreakErr - BreakRem
        sub     dx,sBreakRem
        ja      short ASBJSkipInc       ;if BreakErr now <= 0
        inc     cx                      ;then width = width + 1
        add     dx,sBreakCount          ;     BreakErr = BreakErr + BreakCount
ASBJSkipInc:
        mov     sBreakErr,dx            ;endif -- save new BreakErr


ASBJSaveExtraWidth:
        add     cx, sBoldExtra          ;add on any enbolding extra
        mov     sExtraWidth,cx          ;save the extra width for the blit

;------------------------------------------------------------------------------
; Next get the character width from FONTINFO and increment the x-origin for
; the next character.
;
; AL = codepoint offset

ASBJCalcOffset:
        mov     dx,ax                   ;we'll use DX for the offset
        shl     dx,1                    ;char offset * 2
        cmp     CharTableDelta,0        ;is it a >64K font?
        je      short ASBJGetFontWidth
        add     dx,ax                   ;char offset * 3

ASBJGetFontWidth:
        mov     dx,es:[edi+(edx*2)]     ;get font character pixel width

ASBJGetxOrg:
        add     cx,dx                   ;add pixel_width to extra_width
        xchg    DestxOrg,cx             ;swap width and this_destXorg
        add     DestxOrg,cx             ;update DestxOrg for the next character

ASBJTestIfBlit:
        or      dx,dx                   ;IF the font pixel_width is zero
        jz      short ASBJLoopEnd             ; THEN there is nothing to draw

;------------------------------------------------------------------------------
; Now set the scissor on or off as required.
;
; AL  = codepoint offset
; CX  = this_destXorg
; DX  = font pixel_width

ASBJSetScissor:

        mov     word ptr sCharOrgs.xcoord, cx ;save this_destXorg for blit

        cmp     sOurClipRect.left,cx    ;IF case 1 or 2 (clip.l right of x-org)
        jg      short ASBJCases1And2          ; THEN sort those out

        mov     cx, DestxOrg            ;get the next blit origin

        cmp     sOurClipRect.right,cx   ;IF case 4 or 5 (clip.r l of next x-org)
        jl      short ASBJCases4And5          ; THEN sort those out

                                        ;  ELSE it's case 3 -- set scissor off
        mov     byte ptr sOurPixelOp,SCISSOR_OFF

;------------------------------------------------------------------------------
; Now we know we have to blit this character. Get the pixel map base address
; from the Font Table
;
; AL  = codepoint offset
; DX  = font pixel_width
; Stack = this_destXorg

ASBJGetCacheAddress:
        mov     ecx,ds:[esi+(eax*4)]    ;get the Font Table entry
        jecxz   short ASBJCacheMiss
;        or      ecx, ecx                ;IF character is not cached
;        jz      ASBJCacheMiss           ; THEN call the cache manager

;-----------------------------------------------------------------------------
; Call the justified blit subroutine to do the blit, then check the count
;
ASBJDoBlit:
        cCall   ASBPerformJustifiedBlit


ASBJLoopEnd:
        dec     Count
        jnz     ASBJLoop                ;do next character if there is one

;------------------------------------------------------------------------------
; We come here if we find we have nothing more to do - either the count is
; zero or we've fallen off the right of the Clip Rectangle.
; Just leave to the Adapter String Blt good exit point.
;

ASBJGoodExit:
        jmp     ASBGoodExit       ;we've done it all

;------------------------------------------------------------------------------
; The codepoint was outwith the defined font. Replace it with the Default
; character offset.

ASBJUseDefault:
        mov     al,sDefaultChar         ;load up the default character offset
        jmp     ASBJGetExtraWidth       ;back to main line

;------------------------------------------------------------------------------
; Here we differentiate between scissor cases 1 and 2
;

ASBJCases1And2:
        mov     cx, DestxOrg            ;get the next blit origin

        cmp     sOurClipRect.left,cx    ;IF case 2 (clip.l left of next x-org)
        jl      short ASBJGetCacheAddress     ; THEN get on with the blit
        jmp     short ASBJLoopEnd       ;  ELSE it's case 1 - try next char

;------------------------------------------------------------------------------
; Here we differentiate between scissor cases 4 and 5. If we are banding for
; MemoryStrBlt then we don't blit the character in either case.
;

ASBJCases4And5:
        cmp     sBanding,TRUE            ;IF we are banding
        je      short ASBJCases4And5Exit ; THEN  get out now

        mov     byte ptr sOurPixelOp,SCISSOR_ON ;ELSE assume case 4

        mov     cx, word ptr sCharOrgs.xcoord;get this char's x-org back
        cmp     sOurClipRect.right,cx    ;IF it's case 4 (clip.r right of x-org)
        jg      short ASBJGetCacheAddress      ; THEN get on with the blit
                                         ;  ELSE it's case 5

ASBJCases4And5Exit:
        mov     cx, word ptr sCharOrgs.xcoord ;get this char's x-org back
        mov     DestxOrg, cx            ;restore DestxOrg for MemoryStrBlt
        jmp     short ASBJGoodExit      ;and get out as we've finished

;------------------------------------------------------------------------------
; We come here if there was a cache miss (cache table entry was zero). Call
; the cache manager to try to cache the character. If, when we return from
; that, the character is still not cached then we leave to the Adapter String
; Blit bad exit.
;

ASBJCacheMiss:
        cCall   CacheMiss               ;call the cache manager
        mov     ecx,ds:[esi+(eax*4)]    ;try the Cache Table entry again
        or      ecx,ecx                 ;IF the character was cached
        jnz     short ASBJDoBlit              ; THEN carry on with the blit
        jmp     ASBFontError            ;  ELSE leave via the error exit


;******************************************************************************
;
; Routine Name: ASBCharWidthsBlit
;
; Routine Type: Local
;
; Purpose: To blit the character string from the font cache to the destination
;          map as set by the caller of AdapterStrBlt.
;          Characters are spaced on the destination according to widths given
;          in the CharWidths table passed to ExtTextOut.
;          If a table width is less than the font pixel width and Opaque text is
;          specified then the background for each character is drawn on the fly
;          before drawing the character. The character is then drawn in
;          transparent mode so that it can overlap preceding characters.
;          If the table width is positive then any extar background pixels
;          are drawn on the fly after the character has been drawn.
;          Enbolding consists of adding an extra pixel between each character
;          and redrawing the character transparently, shifted one pixel to the
;          right.
;
; Variables:
;
; Stack Variables: sDestxOrg, sDestyOrg, sPattyOrg,
;                  sFirstChar, sLastChar, sDefaultChar
;                  String, Count
;
; Assumptions: The widths in CharWidths are in word size entries.
;
; At Entry:  DS:ESI -> current FontTable          (in our Data segment)
;            ES:EDI -> FONTINFO.dfCharTable       (Who knows where)
;            FS:EDX -> String                     (Who knows where)
;            GS:BX  -> Adapter register base      (Who knows where)
;            FS:EDX will be used to point alternately to String and CharWidths
;
; At Exit: String, DestxOrg, and Count will be modified by this routine
;
;******************************************************************************


ASBCharWidthsBlit:


;==============================================================================
; Initialise for the blit.
; FS:EDX will be used to point alternately to String and CharWidths
; (The high word of EDX was set to zero at ASBInitialiseBlitPointers)

        mov     ax, DestxOrg            ;initialise LastcharEnd
        mov     sLastCharEnd, ax        ;in case of kerning
        mov     sBoldExtra, 0           ;pixels have been added by the caller!!

;------------------------------------------------------------------------------
; Get the codepoint and validate it
;

ASBCLoop:
        xor     edx, edx                ;make sure high word is zero
        lfs     dx,lpString             ;load up the current String pointer
        movzx   eax,byte ptr fs:[edx]   ;get the next codepoint
        inc     off_lpString            ;increment pointer offset

; AL = codepoint


        cmp     sLastChar,al            ;is the codepoint off end of font?
        jb      short ASBCUseDefault      ;<P021> yes, replace with the default
        sub     al,sFirstChar           ;subtract off first code point in set
        jb      short ASBCUseDefault      ;if codepoint is bad, then replace it

;------------------------------------------------------------------------------
; Now get the offset to the next character from the CharWidths table and
; update the DestxOrg parameter.
;
; AL  = codepoint offset
;

ASBCGetOffset:
        lfs     dx,lpCharWidths         ;load up current pointer
        mov     dx,fs:[edx]             ;get width of this character
        ;<P141< Increment moved to ASBCLoopEnd in case we are banding

        or      dx,dx                   ;IF table width is negative or zero
        jle     short ASBCLoopEnd             ; THEN no need to draw this one

        mov     sExtraWidth, dx         ;save total width for now

        mov     cx,DestxOrg             ;get this_destXorg
        add     dx,cx                   ;compute next character's origin
        mov     DestxOrg,dx             ;update stack variable for next char

;------------------------------------------------------------------------------
; Next get the character width from FONTINFO
;
; AL = codepoint offset
; CX = this_destXorg

ASBCGetWidth:
        mov     dx,ax                   ;we'll use DX for the offset
        shl     dx,1                    ;char offset * 2
        cmp     CharTableDelta,0        ;is it a >64K font?
        je      short ASBCGetFontWidth
        add     dx,ax                   ;char offset * 3

ASBCGetFontWidth:
        mov     dx,es:[edi+(edx*2)]     ;get font character pixel width

;------------------------------------------------------------------------------
; Compute the extra width and test for kerning. There is no test for font width
; <P2210< here as we must draw at least the background regardless.

public ASBCOpaqueBGSetup
ASBCOpaqueBGSetup:
        cmp     sOpaqueFlag, OPAQUE     ;IF the draw is opaque
        jne     short ASBCSetScissor

        sub     sExtraWidth, dx         ; THEN compute extra width
        jge     short ASBCSetScissor    ;IF extra width is negative

ASBCSetupForKerning:
        or      sBlitFlags, KERNING     ; THEN set the kerning flag
        mov     sTextMix, text_transp_mix  ;and set the mix for the character


;------------------------------------------------------------------------------
; Now set the scissor on or off as required.
;
; AL  = codepoint offset
; CX  = this_destXorg
; DX  = font pixel_width

ASBCSetScissor:

        mov     word ptr sCharOrgs.xcoord, cx ;save this_destXorg for blit

        cmp     sOurClipRect.left,cx    ;IF case 1 or 2 (clip.l right of x-org)
        jg      short ASBCCases1And2          ; THEN sort those out

        mov     cx, DestxOrg            ;get the next blit origin

        cmp     sOurClipRect.right,cx   ;IF case 4 or 5 (clip.r l of next x-org)
        jl      short ASBCCases4And5          ; THEN sort those out

                                        ;  ELSE it's case 3 -- set scissor off
        mov     byte ptr sOurPixelOp,SCISSOR_OFF

;------------------------------------------------------------------------------
; Now we know we have to blit this character. Get the pixel map base address
; from the Font Table
;
; AL  = codepoint offset
; DX  = font pixel_width
; Stack = this_destXorg

ASBCGetCacheAddress:
        cmp     dx, 0                   ;<P2210< IF fontwidth is  > zero
        je      short  ASBCDoBlit       ;<P2210<

        mov     ecx,ds:[esi+(eax*4)]    ;THEN get the Font Table entry
        jecxz   short ASBCCacheMiss     ;IF character is not cached
                                        ; THEN call the cache manager

;-----------------------------------------------------------------------------
; Call the justified blit subroutine to do the blit, then check the count
;
ASBCDoBlit:
        cCall   ASBPerformJustifiedBlit


ASBCLoopEnd:
        add     off_lpCharWidths,2    ;<P141< increment pointer for next time
                                      ;<P141< moved here in case we are banding
        dec     Count
        jnz     ASBCLoop              ;do next character if there is one

;------------------------------------------------------------------------------
; We come here if we find we have nothing more to do - either the count is
; zero or we've fallen off the right of the Clip Rectangle.
; Just leave to the Adapter String Blt good exit point.
;

ASBCGoodExit:
        jmp     ASBGoodExit       ;we've done it all

;------------------------------------------------------------------------------
; The codepoint was outwith the defined font. Replace it with the Default
; character offset.

ASBCUseDefault:
        mov     al,sDefaultChar         ;load up the default character offset
        jmp     short ASBCGetOffset           ;back to main line

;------------------------------------------------------------------------------
; Here we differentiate between scissor cases 1 and 2
;

ASBCCases1And2:
        mov     cx, DestxOrg            ;get the next blit origin

        cmp     sOurClipRect.left,cx    ;IF case 2 (clip.l left of next x-org)
        jl      short ASBCGetCacheAddress     ; THEN get on with the blit
        jmp     short ASBCLoopEnd       ;  ELSE it's case 1 - try next char

;------------------------------------------------------------------------------
; Here we differentiate between scissor cases 4 and 5. If we are banding for
; MemoryStrBlt then we don't blit the character in either case.
;

ASBCCases4And5:
        cmp     sBanding,TRUE           ;IF we are banding
        je      short ASBCCases4And5Exit; THEN get out now

        mov     byte ptr sOurPixelOp,SCISSOR_ON ;ELSE assume case 4

        mov     cx, word ptr sCharOrgs.xcoord;get this char's x-org back
        cmp     sOurClipRect.right,cx    ;IF it's case 4 (clip.r right of x-org)
        jg      short ASBCGetCacheAddress      ; THEN get on with the blit
                                         ;  ELSE it's case 5

ASBCCases4And5Exit:
        mov     cx, word ptr sCharOrgs.xcoord ;get this char's x-org back
        mov     DestxOrg, cx            ;restore DestxOrg for MemoryStrBlt
        jmp     short ASBCGoodExit      ;and get out as we've finished


;------------------------------------------------------------------------------
; We come here if there was a cache miss (cache table entry was zero). Call
; the cache manager to try to cache the character. If, when we return from
; that, the character is still not cached then we leave to the Adapter String
; Blt bad exit.
;

ASBCCacheMiss:
        cCall   CacheMiss               ;call the cache manager
        mov     ecx,ds:[esi+(eax*4)]    ;try the Cache Table entry again
        or      ecx,ecx                 ;IF the character was cached
        jnz     short ASBCDoBlit              ; THEN carry on with the blit
                                        ;  ELSE fall through to error exit



;******************************************************************************


;==============================================================================
; Part 8:
; The world ends here - DX:AX must contain the return code for Windows.
; This is 8000:0000h if the font could not be cached, otherwise it is
; 0000:0000h.
; The clip (adapter mask map) is set to full screen in case we altered it.
; (remeber we only ever altered the x-coordinates).

ASBFontError:
        mov     dx,8000h                ;set DX = font error
        jmp     short ASBExit

public ASBGoodExit
ASBGoodExit:
        test    sBlitFlags, OPAQUEND    ;IF we need to finish the opaque
        jz      short ASBNoEndingRect   ;  rectangle

        mov     cx,sOurOpaqueRect.top   ;<P910< THEN get the y-origin
        shl     ecx,16                  ;<P910<
        mov     cx,sOurOpaqueRect.left  ;<P910< get the rectangle x-origin


        mov     ax,sOurOpaqueRect.rwidth  ;<P910< get the width to draw

        mov     dx,DestxOrg             ;<P910< IF rect origin is to right of
        sub     dx,cx                   ;<P910<             end of text
        jl      short ASBDecEndWidth    ;<P910< THEN width is what we draw

        sub     ax,dx                   ;<P910< ELSE correct width
        mov     cx,DestxOrg             ;<P901<  and x-origin

ASBDecEndWidth:
        dec     ax                      ;<P910< decrement width for the hardware
        jl      short ASBNoEndingRect   ;<P910< no rectangle to draw!



        mov     dx, sOurOpaqueRect.rheight ;get the height
        dec     dx                       ;decrement it for the hardware


        waitshort                       ;check the adapter isn't busy

        memregwrite  dim1,ax            ;set width to the adapter
        memregwrite  dim2,dx             ;set height to the adapter

        memregwrite  dest_map,ecx       ;set the y/x-origins

        mov     ax,sBackgroundColour            ;set foreground = background
        memregwrite  fg_colour,ax
        memregwrite  mix, text_opaque_mix       ;set the mix

        mov     eax,sOurPixelOp                 ;get the destination map
        mov     ax, OPAQUE_BLIT                 ; set pattern = fg, scissor off
        memregwrite  pixel_op,eax               ;blit the opaque rectangle

ASBNoEndingRect:
        xor     dx,dx                   ;set DX = good

ASBExit:
        xor     ax,ax                   ;clear AX
                                        ; and exit the routine
cEnd


;******************************************************************************
;
; Routine Name: ASBPerformJustifiedBlit
;
; Routine Type: Local
;
; Purpose: To blit a character with extra positive or negative pixels.
;          Enbolding is performed if required.
;
; Variables:
;
; Stack Variables: DestxOrg, sOurClipRect
;
; Assumptions:
;
; At Entry:
;            ECX  = pixel map base address
;            DX   = font pixel_width
;            GS:BX -> adapter memory regs base
;
; At Exit:   EAX, ECX, EDX destroyed
;
;
; Changes: <P2210< Don't blit character if font-width is zero
;
;
;******************************************************************************

cProc   ASBPerformJustifiedBlit
cBegin

;------------------------------------------------------------------------------
; Blit the character from the cache to the screen. If the
; kerning flag is set then we have a negative offset with opaque text. In this
; case we must draw the background first, then draw the character on top.
;
; DX  = font pixel_width
; ECX = pixel map base address
;

public ASBPDoBlit
ASBPDoBlit:
;         See if we must blit the background first

        test    sBlitFlags, KERNING                ;IF we are kerning
        jz      short ASBPBlitChar

public ASBPDrawBackground
ASBPDrawBackground:                             ;   THEN draw the bg first
        mov     ax, word ptr sCharOrgs.xcoord   ;get this_DestXOrg
        add     ax, dx                          ;add font width
        add     ax, sBoldExtra                  ;add enbolding
        add     ax, sBoldExtra                  ; width+1
        sub     ax, sLastCharEnd                ;subtract last character end
        dec     ax                              ;for the h/w
        jl      short ASBPBlitChar              ;skip draw if zero or neg width

        waitshort                               ;wait until adapter is idle
        memregwrite dim1, ax                    ;set the width
        memregwrite mix, text_opaque_mix        ; set the mix

        mov     ax, sBackgroundColour           ;  set foreground = background
        memregwrite  fg_colour,ax

        mov     eax, sCharOrgs                  ;get y/x orgs
        mov     ax, sLastCharEnd                ;change x-org
        memregwrite    dest_map,eax             ;set destination y/x-origin

        mov     eax, sOurPixelOp
        mov     ah, BG_BLIT             ; set pattern = fg
        memregwrite    pixel_op,eax             ;do the blit



public ASBPBlitChar
ASBPBlitChar:
        cmp     dx, 0                           ;<P2210< IF width > 0
        je      short ASBPBTestIfOpaque         ;<P2210<

        mov     ax, sTextMix                    ;         THEN get the mix
        waitshort                               ;wait until adapter is idle

        memregwrite    pi_map_base_ptr,ecx      ;set start of map

        memregwrite    mix, ax                  ;set the correct mix

        mov     cx,sPattyOrg                    ;get pattern y-origin
        shl     ecx,16                          ;pattern x-origin = 0
        memregwrite    patt_map,ecx             ;set pattern y/x-origin

        mov     ax,dx                           ;temp save pix-width

        dec     ax                              ;decrement width for hardware
        memregwrite    dim1,ax                  ;set character font pixel_width

; Round up font pixel_width to give pattern map pixel_width - 1
        or      al,07h                          ;yes, it does work!
        memregwrite    pi_map_width,ax          ;set pattern pixel map width

        mov     ecx, sCharOrgs
        memregwrite    dest_map,ecx             ;set destination y/x-origin

        mov     ax,sForegroundColour            ;set foreground colour in case
        memregwrite  fg_colour,ax               ;kerning changed it

        mov     eax,sOurPixelOp                 ;get the text blit constant
        memregwrite    pixel_op,eax             ;do the blit


ASBPBTestIfOpaque:
;        Blit the intercharacterspace if opaque

        add     cx,dx                   ;add font width to dest x-origin
        cmp     sOpaqueFlag,OPAQUE      ;IF we are in opaque mode
        jne     short ASBPEnBold


public ASBPBlitExtra
ASBPBlitExtra:                          ; THEN draw the extra width pixels
    ; Must preserve ECX, DX
        mov     sLastCharEnd, cx        ;save end of this cell for kerning
        mov     ax, sExtraWidth         ;get the width
        add     ax, sBoldExtra          ;if bolding need width+1
        dec     ax                      ;for the h/w
        jl      short ASBPEnBold        ;no draw if zero or negative width
        waitshort                       ;wait until adapter is idle
        memregwrite    dim1,ax          ;set extra blit width
        memregwrite    dest_map,ecx     ;set destination y/x-origin
        memregwrite    mix, text_opaque_mix ;set the mix
        mov     ax,sBackgroundColour    ;set foreground = background
        memregwrite  fg_colour,ax
        mov     eax, sOurPixelOp
        mov     ah, BG_BLIT             ; set pattern = fg
        memregwrite    pixel_op,eax     ;do the blit


public ASBPEnBold
ASBPEnBold:
        test    sBlitFlags, BOLDING     ;ELSE IF we must enbold
        jz      short ASBPExit

        sub     cx,dx                   ; THEN point back to character origin
                                        ;      and redraw char offset 1 pixel
        ; ECX = Char dest origin
        ; DX  = font width

        dec     dx                      ;decrement font width for h/w
        jl      short ASBPExit          ;<P2211< don't draw zero width char

        inc     cx                      ;blit char one pixel to right
        mov     eax, sOurPixelOp        ;refresh the pixel op
        mov     ah, BOLD_BLIT           ; set pattern = map C in PixelOp

        waitshort                       ;wait until adapter is idle
        memregwrite    dim1,dx          ; set the width to the h/ware

        mov     dx,sPattyOrg            ;get pattern y-origin
        shl     edx,16                  ;pattern x-origin = 0
        memregwrite    patt_map,edx     ;set pattern y/x-origin

        memregwrite    dest_map,ecx     ;set destination y/x-origin

        memregwrite    mix, text_transp_mix ;set the mix

        mov     cx,sForeGroundColour    ;set foreground colour in case the
        memregwrite  fg_colour,cx       ; extra blit changed it

        memregwrite  pixel_op,eax       ;do the blit


ASBPExit:

cEnd                                    ;return to caller


sEnd    tCode
        end
