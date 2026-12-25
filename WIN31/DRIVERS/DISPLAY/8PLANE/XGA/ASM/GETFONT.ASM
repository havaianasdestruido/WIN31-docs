page    ,132
;**************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: GetFont
;
; Description:  Contains the cache manager code for the ExtTextOut function.
;               The 'Public' routines in this module are called only from
;               the adapter string blit code in module StrBlt.Asm
;
; Windows Entry Points: None
;
; Publics: StartCache
;          CacheMiss
;
; Externals: None
;
; Local Routines: CacheCharacter
;                 ResetCacheTable
;
; Programmer: G.Thulbourn
;
; Version: 2.01
;
; Date: 3 April 1990
;
; Change Activity: 29/1/90 PRH Definitive setup of Eway Memory Access Mode.
;                  30/1/90 PRH Corrected placement of above for system font.
;                   2/2/90 PRH Corrected register usage for above(AL vs AX)
;                  0.05 14/2/90 Code segment changed to _TEXT
;                  1.00 22/2/90 Speedup to ResetCacheTable
;                  1.01 15/3/90 Added reset of ScreenBitmapSaved flag to
;                       CacheCharacter.
;                  1.02 19/3/90 Amend 1.01 to take care of case where cache
;                       is reset. Modify cache loop to save some cycles.
;                       Fix bugs whereby DX was trashed by ioregwrite macro.
;                  2.00 3/4/90 Support for >64K fonts in 386 Protect Mode
;                  2.01 10/4/90 Moved code to segment ETOCODE
;                <D016> 26/4/90 Revised algorithm for checking presence of font
;                <D017>  2/5/92 Improve check for system font             
;
;**************************************************************************

.286                    ;make 16-bit segments
.xlist
        include         cmacros.inc
        include         xmac.inc        ; Global defintions
        include         xequ.inc
        include         xdata.inc
        include         xgdidefs.inc
.list



createSeg   _ETOCODE, tCode, word, public, CODE

sBegin  tCode
        assumes     cs, tCode
        assumes     ds, Data
        assumes     es, nothing



; Stack definition
; This exists so we set up a common stack frame. It's never called, but it
; allows us to make references to variables on the stack frame
cProc   ExtTextOutDummy,<FAR>
.xlist
include textout.inc                     ;stack frame definitions
.list
cBegin  <nogen>
cEnd    <nogen>

.386                    ;allow use of 80386 instruction set

;******************************************************************************
;
; Routine Name: StartCache
;
; Routine Type: Public
;
; Purpose: Take the FONTINFO parameter structure and set up cache ready for
;          its use.
;          If the font is the System Font then it is cached if this has not
;          already been done and the stack variable spCurrentFontTable is
;          set to point to the system font cache table.
;          If the font is the secondary font then the stack variable
;          spCurrentFontTable is set to point to the ssecondary font cache
;          table. If the font has been cached (or partially cached) then
;          StartCache has finished. If not the cache table is cleared.
;
; Variables:  SystemFontCached
;             SystemFontTable
;             SecondaryFontTable
;             SecondaryFontName
;             SecondaryFontNameLen
;             SecondaryFontEnd
;             SystemFontHeight
;             SystemFontPoints          <D016>
;             SystemFontWidth           <D016>
;             SecondaryFontHeight
;             SecondaryFontPoints       <D016>
;             SecondaryFontWidth        <D016>
;
; Stack Variables: sFontHeight
;                  spCurrentFontTable
;
; Assumptions: Eway is set up to work with a 64K window
;
; On Entry: ES:EDI -> FONTINFO
;           DS     -> Our data area
;
; On Exit: CF cleared if font was cached OK
;          or CF set if font could not be cached
;          All registers trashed except for BX, EDI, and segment regs
;*****************************************************************************


cProc           StartCache, <NEAR, PUBLIC>
cBegin
        push    bx                      ;save regs to be preserved
        push    di                      ;only DI is touched, no need to save EDI

        assumes ds,Data                 ;tell assembler that DS -> data segment

;------------------------------------------------------------------------------
; First check to see whether the System font has been cached yet. If not then
; cache this font as the System Font. (This test MUST be done first in case an
; OldApp has been run (which may have trashed the adapter VRAM), in which case
; the re-entry code will turn off the SystemFontCached flag (and set
; SecondaryFontHeight and SecondaryFontPoints to 0) to tell us so).
; If the System font has been cached, then see if this is the System font. If
; it is, then load the pointer and return, otherwise go to sort out what to do
; for the secondary font.


        cmp     SystemFontCached,TRUE   ;is the System font cached yet?
        jne     SCLoadSystemFont        ;no, cache this font as System

        mov     ax,sFontHeight          ;<D016>get the FONTINFO fields for
        mov     bx,es:[di].dfPoints     ;<D016> the compares
        mov     dx,es:[di].dfAvgWidth   ;<D016>

        ;  MOH  Has system font changed ?

        cmp     es:[di].dfType.high_byte,SYSTEMFONTFLAG ;is it the System font?
        jne     short SCCheckSecondaryFont         ;no, try the secondary font

        cmp     SystemFontHeight,ax     ;<D016>is the pixel height the same?
        jne     short SCCheckSecondaryFont    ;no, try the secondary font

        cmp     SystemFontPoints,bx     ;<D016>is the point size the same?
        jne     short SCCheckSecondaryFont    ;no, try the secondary font

        cmp     SystemFontWidth,dx      ;<D016>is the width the same?
        jne     short SCCheckSecondaryFont    ;no, try the secondary font

        mov     ax, di                       ;<D017 save DI during header compare
        mov     cx, 16                       ;<D017 32 bytes will do
        mov     si,offset SystemFontHdr      ;<D017 get pointer to old header
        repe    cmpsw                        ;<D017 are the headers the same?
        mov     di, ax                       ;<D017 (restore DI before answering)
        jne     short SCCheckSecondaryFont   ;<D017 no, try the secondary font


; The font really is the System Font:-

        mov     spCurrentFontTable,offset SystemFontTable ;load pointer for
        jmp     SCGoodExit                                ; System Font and
                                                          ; return  to caller


;==============================================================================
; The font is a secondary font. See if it's already cached.
; Set up the pointer to the secondary font cache table, and then compare
; pixel heights and font names of this font and the cached font.
; BX = Fontheight
;

SCCheckSecondaryFont:
        mov     spCurrentFontTable, offset SecondaryFontTable ;load pointer for

        cmp     SecondaryFontHeight,ax     ;<D016>is the pixel height the same?
        jne     short SCCacheSecondaryFont ;<D016>no, then it needs to be cached

;*************************************************************** MOHMOH
;<D008  cmp     SecondaryFontPoints,bx     ;<D016>is point size the same?
;<D008  jne     short SCCacheSecondaryFont ;<D016>no, then it needs to be cached

;<D008  cmp     SecondaryFontWidth,dx      ;<D016>is the width the same?
;<D008  jne     short SCCacheSecondaryFont ;<D016>no, then it needs to be cached

        ; <D008 Check FONTINFO Headers

        mov     ax, di                       ;<D008 save DI during header compare
        mov     cx, 16                       ;<D008 32 bytes will do
        mov     si,offset SecondaryFontHdr   ;<D008 get pointer to old header
        repe    cmpsw                        ;<D008 are the headers the same?
        mov     di, ax                       ;<D008 (restore DI before answering)
        jne     short SCRecoverFontHeight    ;<D008 no, go to cache the new font
;***************************************************************

        ; Check Face Name
        mov     ax,di                      ;save DI during facename compare

        mov     cx,SecondaryFontNameLen        ;get length of current name
        mov     di,word ptr es:[di].dfFace     ;get pointer to new name
        mov     si,offset SecondaryFontName    ;get pointer to current name
        repe    cmpsb                          ;are the facenames the same?

        mov     di,ax                        ;(restore DI before answering)
        jne     short SCRecoverFontHeight    ;<D016>no, go to cache the new font

;------------------------------------------------------------------------------
; This secondary font is already cached. Set the memory mode for cacheing,
; put the VRAM window around SecondaryFontEnd in case it's needed by CacheMiss,
; and return to caller
;

SCUseSecondaryFont:
        mov     al,motorola+one_bit_per_pixel   ;set memory mode for cacheing
        ioregwrite  mem_access_mode,al

        mov     al,byte ptr [SecondaryFontEnd.high_word] ;get VRAM window number
        ioregwrite  pc_vram_indx,al                      ;ask for that window

        jmp     SCGoodExit                               ;good return

;------------------------------------------------------------------------------
; The requested secondary font needs to be cached in place of the existing
; font. Copy new font name, height, and point size into save variables, clear
; the cache table, and return to the caller.



SCRecoverFontHeight:
        mov     ax,sFontHeight          ;<D016>get pixel height again

SCCacheSecondaryFont:
        mov     SecondaryFontHeight,ax  ;<D016>save new pixel size
        mov     SecondaryFontPoints,bx  ;<D016>save new point size
        mov     SecondaryFontWidth,dx   ;<D016>save new width
;************************************************************************MOHMOH
                ; <D008 Save this font header for font change checking
        push    ds                      ; Save segment registers for swapping
        push    es
        mov     ax, ds
        push    es
        pop     ds
        mov     es, ax                  ; exchanged  ds and es
        push    di;                     ; Save di                          <D008
        mov     si, offset SecondaryFontHdr ;                               <D008
        xchg    si, di
        mov     cx, 16                  ; Save 16 words                    <D008
    rep movsw                           ; Copy to header save area.
        pop     di;                     ; restore di. ds, es
        pop     es
        pop     ds
;*************************************************************************

        ; Save this font name for font change checking;

        mov     si,word ptr es:[di].dfFace  ;get offset of new facename
        xor     bx,bx                     ;we'll use BX as offset into the name
SCNextChar:
        mov     al,es:[si+bx]                   ;get a byte
        mov     SecondaryFontName[bx],al        ;copy to save variable
        inc     bx                              ;point to next character
        or      al,al                           ;have we just copied the null?
        jne     short SCNextChar                ;no, copy the next character

        mov     SecondaryFontNameLen,bx         ;save name length

        cCall   ResetCacheTable                 ;clear secondary font table

        mov     al,motorola+one_bit_per_pixel   ;set memory mode for cacheing
        ioregwrite  mem_access_mode,al

        jmp     SCGoodExit


;==============================================================================
; The font is going to be the System Font. Cache the whole font -- we are not
; too concerned about how long this takes as we only ever do it once.
;
; First set the pointer to the system font cache table, then get the correct
; VRAM window and set up for the loop to cache all codepoints in the font.
;

SCLoadSystemFont:
        mov     al,motorola+one_bit_per_pixel   ;set memory mode for cacheing
        ioregwrite  mem_access_mode,al

        mov     spCurrentFontTable,offset SystemFontTable ;load pointer for
                                                          ;system font

        mov     al,byte ptr ds:[VramCacheOffset.high_word] ;get window number
        ioregwrite      pc_vram_indx,al                    ;ask for window

        movzx   ecx,sLastChar           ;Determine how many characters to cache
        sub     cl,sFirstChar           ;CL = no. of characters - 1
        jbe     short SCLessThanOneChar ;quit if less than one codepoint
        mov     esi,VramCacheOffset     ;cache the font at the start of our VRAM
        add     di,dfCharTable          ;ES:EDI -> FONTINFO.dfCharTable
        add     di,CharTableDelta       ;adjust DI for >64K/64K fonts
        xor     edx,edx                 ;ensure high word is zero for >64K font

;------------------------------------------------------------------------------
; Now copy all the codepoints into the cache. CacheCharacter fills in the cache
; table entries for us.
; Note that we cache 'backwards', i.e. starting with the
; last character and proceeding towards the first - this is purely for
; convenience as we cache by codepoint offset from sFirstChar, and we've just
; computed the offset of the last character above.
;

SCNextCode:
        cmp     CharTableDelta,0        ;is it a >64K font?
        jne     short SCGetHugeWidth    ;yes, then go off to get pixel_width

        mov     dx,es:[edi+(ecx*4)]     ;Get the pixel width

SCTestWidth:
        or      dx,dx                   ;is the pixel width zero?
        jz      short SCDecrementCode   ;yes, dont try to cache this one

        cCall   CacheCharacter          ;Place codepoint no. ECX, width DX,
                                        ;in the cache
        jc      short SCFontWontFit     ;CF set? -- then we've run out of VRAM
SCDecrementCode:
        sub     cl,1                    ;decrement codepoint number
        jnc     short SCNextCode        ;keep going until we've got PAST zero

        sub     di,CharTableDelta       ;adjust DI for >64K/64K fonts
        sub     di,dfCharTable          ;restore ES:EDI -> FONTINFO

;------------------------------------------------------------------------------
; The System font has now been cached. Label the font as the System font, set
; the SystemFontCached flag, and set up the pointers so that when a secondary
; font is cached it will be placed after the System font just cached.
;

;       MOH     Sets cached font specifics ?

        mov     es:[di].dfType.high_byte,SYSTEMFONTFLAG ;label font as system
        mov     SystemFontCached,TRUE   ;flag that System font has loaded

        mov     ax,sFontHeight          ;<D016>
        mov     SystemFontHeight,ax     ;<D016>save font height

        mov     ax,es:[di].dfPoints     ;<D016>
        mov     SystemFontPoints,ax     ;<D016>save font point size

        mov     ax,es:[di].dfAvgWidth   ;<D016>
        mov     SystemFontWidth,ax      ;<D016>save font width

        mov     SecondaryFontStart,esi  ;set pointer for secondary cache
        mov     SecondaryFontEnd,esi    ;we've not got a secondary cached yet

                                        ;<D017
                                        ;<D017 [ Begin
                                        ;<D017
        ; <D017 Save this font header for font change checking
        push    ds                      ; Save DS
        push    es                      ; Save ES
        mov     ax, ds
        push    es                      ; Setup DS:SI -> FONTINFO and
        pop     ds                      ;       ES:DI -> SystemFontHdr in DATA seg
        mov     es, ax                  ;
        mov     si, offset SystemFontHdr ;
        xchg    si, di
        mov     cx, 16                  ; Save 16 words
    rep movsw                           ; Copy to header save area.
        pop     es                      ; Restore ES
        pop     ds                      ; Restore DS
                                        ;<D017
                                        ;<D017 End ]
                                        ;<D017

        jmp     short SCGoodExit


;------------------------------------------------------------------------------
; We are dealing with a >64K font, where the CharTable is 6 bytes wide.

SCGetHugeWidth:
        mov     dx,cx
        shl     dx,1                    ;offset * 2
        add     dx,cx                   ;offset * 3
        shl     dx,1                    ;offset * 6
        mov     dx,es:[edi+edx]         ;get font character pixel width
        jmp     short SCTestWidth       ;back to main line

;==============================================================================
; The exit points for StartCache
;

SCLessThanOneChar:
          ; FAIL : How can I cache a font with < 1 char in it?
SCFontWontFit:
          ; FAIL : There is NOT enough room for the system font in memory

        stc                             ;indicate failure
        jmp     short SCExit

SCGoodExit:
        clc                             ;indicate success

SCExit:
        pop     di                      ;restore preserved regs
        pop     bx
cEnd


;******************************************************************************
;
; Routine Name: CacheMiss
;
; Routine Type: Public
;
; Purpose: To place a character into the cache after a cache miss
;
; Variables: SecondaryFontEnd          - To set appropriate 64K window
;            SecondaryFontTable        - To look up character location
;
; Stack Variables: None
;
; Assumptions: It was a secondary font character which missed - the whole
;              System Font is cached so we can't miss on that font.
;              Character pixel width is non-zero.
;              The 64K PC VRAM window is set to include the location given
;              in SystemFontEnd
;
; On Entry: EAX = Zero extended, range checked codepoint offset from FirstChar
;           GS:BX  -> adapter
;           DX  = pixel width of character
;           ES:EDI -> FONTINFO.dfCharTable
;           DS     -> Our data segment
;
; On Exit: Absolute PC address of cached character in font table if character
;          was cached successfully.
;          NOTPRESENT value in font table for uncachable characters
;          ECX is destroyed, ALL other registers are preserved unchanged.
;
;******************************************************************************

cProc           CacheMiss, <NEAR, PUBLIC>
cBegin
        push    eax                     ;preserve these regs -- do it this way
        push    esi                     ;because cMacros don't support 32-bit
                                        ;registers

        assumes ds,Data                 ;tell assembler that DS -> data segment

        mov     ecx,eax                 ;get offset of codepoint to ECX
        mov     esi,SecondaryFontEnd    ;get offset of cache end in VRAM

        cCall   CacheCharacter          ;cache the character
        jnc     short CMGoodCacheMiss   ;character cached? yes, then carry on

CMCacheFull:
        cCall   ResetCacheTable         ;trash all previously cached characters
        mov     esi,SecondaryFontEnd    ;get offset of start of cache

        waitshort                       ;wait till adapter has finished any
                                        ;previous blit to avoid scribbling over
                                        ;a character in the process of being
                                        ;blitted

        cCall   CacheCharacter          ;could we cache the character this time?
        jc      short CMExit            ;no, return with empty cache table


CMGoodCacheMiss:
        mov     SecondaryFontEnd,esi    ;update end of cache

CMExit:
        pop     esi                     ;restore these regs -- do it this way
        pop     eax                     ;because cMacros don't support 32-bit
                                        ;registers
cEnd

;******************************************************************************
;
; Routine Name: CacheCharacter
;
; Routine Type: Local
;
; Purpose: To place a character into the cache, (system or secondary)
;
; Variables: VramAreaFillOffset  - musn't trespass past this offset
;            VramBase            - add to offsets to get absolute PC address
;                                  for cache table entries
;
; Stack Variables:  sFontHeight         - the font height in pixels
;                   spCurrentFontTable  - pointer to the font table to use
;
; Assumptions: Character pixel width is non-zero (most important!)
;              Characters >64KB are not supported
;              Stopping chars from crossing a 64K window won't waste too much
;              memory
;              The PC VRAM window is set to include the destination given in
;              ESI: this code then only worries about CROSSING into the next
;              VRAM window.
;              Fonts of height zero are filtered out before getting here
;
; On Entry: ES:EDI -> FONTINFO.dfCharTable for the current font
;           ECX = zero extended codepoint offset from FirstChar
;           DX  = Codepoint font pixel width
;           ESI = offset in VRAM at which to cache the character
;
; On Exit:  ESI = offset in VRAM of next cache location
;           CF cleared if character was cached
;           CF set if character could not be cached
;           BX, CX, DI, and Segment registers preserved
;           All other registers trashed
;
;******************************************************************************

cProc   CacheCharacter
cBegin
        push    edx                     ;save registers we want to use
        push    bx                      ;throughout

        assumes ds,Data                 ;tell assembler that DS -> data segment

;        waitshort                       ;!!!!!!! re-instate this for EWAY-2

;------------------------------------------------------------------------------
; The character is cached as a bitmap with the x-dimension a whole number of
; bytes. This is because of the complexity of writing non-modulo-8 contiguous
; fields to VRAM. The first thing to do is to calculate the number of whole
; bytes per scan-line of the character (in BX for the cache loop).
;

        mov     bx,dx                   ;move character pixel width
        add     bx,0111b                ;round up for partial bytes
        shr     bx,3                    ;convert to length in bytes

;------------------------------------------------------------------------------
; Now work out how many bytes (char_length) we need to cache this character,
; and see if we've got this many bytes left in our cache area.
;

        mov     ax,sFontHeight
        mul     bx                      ;char_length = bytes/line * lines
        jc      CCBadExit               ;char_length >64KB? yes, quit now

        mov     dx,ax                   ;copy char_length to DX
        dec     dx                      ;DX = char_length - 1
        mov     eax,esi                 ;set character end = character start

        add     ax,dx                 ;EAX = VRAM offset of last byte of char
        jc      CCMoveWindow          ;64KB boundary crossed? yes, move window

CCWindowOK:
        cmp     VramAreaFillOffset,eax    ;is last byte outside our cache area?
        jle     CCBadExit                 ;yes, fail -- out of memory

        push    eax                       ;save last byte offset for later,
                                          ; it will be popped to ESI

;------------------------------------------------------------------------------
; Now we know we can cache the character. Put the absolute PC address of the
; start of this character in the cache table -- this address is what the user
; needs to write to the adapter Pixel Map Base register.
; Reset the ScreenBitmapSaved flag so that SaveScreen will know that we have
; extended the cache.

        mov     eax,esi                 ;convert VRAM offset of cached
        add     eax,VramBase            ;character to absolute address
        movzx   edx,spCurrentFontTable  ;get pointer to cache table
        mov     [edx+(ecx*4)],eax       ;put absolute address in cache table

        cmp     SaveScreenBufferBase,eax ;are we going to trample on the buffer?
        ja      short CCCacheLoopSetup   ;no, just cache the character
        mov     ScreenBitmapSaved,FALSE  ;else say we've extended the cache

;------------------------------------------------------------------------------
; Now copy the character data from the Windows bitmap to the adapter VRAM.
; The Windows bitmap is copied by column rather than by scan-line as this
; results in much faster code - characters are NxM, and when N is converted
; to bytes it is very much smaller than M.
;
; ESI = VRAM offset of start of character cache  (32-bit)
; BX  = width of character in bytes
; ECX = offset into font of codepoint to be cached (zero extended 16-bit)
;
; Register Useage:
; AX  = Pointer to start address of current destination column
; BX  = Width of character in bytes
; CX  = Row counter
; DX  = Column counter
; EDI = Pointer to next destination byte -- actually 16-bit as we already know
;       this will not cross a 64KB window boundary, but needs a 32-bit reg for
;       the 'movs' instruction
; ESI = Pointer to next source byte


CCCacheLoopSetup:

        push    fs                      ;preserve these registers
        push    es
        push    edi
        push    cx

        mov     di,si                    ;we only want the low word of ESI
        xor     esi,esi
        lfs     si,lpFont
        add     si,dfCharTable
        cmp     CharTableDelta,0        ;is it a >64K font?
        jne     short CCGetHugeOffset   ;yes, then go off to get offset

        mov     si,fs:[esi+(ecx*4).high_word] ;get pointer to the source

CCSetVramWindow:
        mov     es,VramWindow           ;set up to access VRAM window
        mov     dx,bx                   ;initialise column loop control
        dec     bx                      ;decrement adder for the 'movs'
        mov     ax,di                   ;save address of first destination byte


CCCopyColumns:
        mov     cx,sFontHeight          ;initialise row loop control

CCCopyAColumn:
        movs    byte ptr es:[edi],byte ptr fs:[esi] ;copy a byte to VRAM
        add     di,bx                   ;move onto next destination byte
        dec     cx                      ;decrement row counter
        jnz     short CCCopyAColumn     ;continue until row counter = 0

        inc     ax                      ;point to first byte of next column
        mov     di,ax                   ;set up destination pointer
        dec     dx                      ;decrement column counter
        jnz     short CCCopyColumns     ;continue until column counter = 0


        pop     cx                      ;restore saved registers
        pop     edi
        pop     es
        pop     fs

        pop     esi                     ;retrieve address of last byte cached
                                        ;(was pushed from EAX at CCWindowOK)
        inc     si                      ;get address of next free cache byte
        clc                             ;indicate character was cached
        jnz     short CCExit            ;return now if still in this window

;------------------------------------------------------------------------------
; The character has been cached, but the next byte after this character is
; in the next VRAM PC window. The current window is set to include the this
; byte.

CCNextWindow:
        add     esi,010000h             ;add in the carryout of SI
        mov     eax,esi                 ;work on this address

        shr     eax,16                  ;get the new VRAM window number to AL
        ioregwrite  pc_vram_indx,al     ;ask for that window
        clc                             ;indicate character was cached
        jmp     short CCExit            ;return to caller

;-------------------------------------------------------------------------------
; We are dealing with a >64K font, where the CharTable is 6 bytes wide and the
; offset is a 32-bit value.

CCGetHugeOffset:
        add     si,CharTableDelta       ;adjust SI for >64K font
        mov     dx,cx
        shl     cx,1                    ;char offset * 2
        add     cx,dx                   ;offset * 3
        shl     cx,1                    ;offset * 6
        mov     esi,fs:[esi+ecx+2]      ;get pointer to the source
        jmp     short CCSetVramWindow   ;back to main line

;------------------------------------------------------------------------------
; Cacheing the character would cross a 64K window boundary. We handle this
; crudely by wasting the memory up to the boundary, and starting to cache the
; character at the first byte in the next window.
;

CCMoveWindow:
        add     eax,010000h             ;increment to next window
        xor     ax,ax                   ;start at the first byte in that window
        mov     esi,eax                 ;set this as the start address

        shr     eax,16                  ;get the new VRAM window number to AL

        push    dx                      ;save DX across the macro
        ioregwrite  pc_vram_indx,al     ;ask for that window
        pop     dx                      ;recover DX

        mov     eax,esi                 ;set character end = character start
        add     ax,dx                   ;EAX = VRAM offset of last byte of char
        jnc     CCWindowOK              ;64KB boundary crossed? no, carry on
                                        ;this can't ever fail, but never mind!

CCBadExit:
        stc                             ;Indicate the character was not cached

CCExit:
        pop     bx                      ;restore the saved registers
        pop     edx
cEnd


;******************************************************************************
;
; Routine Name: ResetCacheTable
;
; Routine Type: Local
;
; Purpose: To clear the secondary font cache table and set the PC VRAM
;          window to include the start of the secondary font cache area.
;
; Variables: SecondaryFontStart  - To set VRAM window and SecondaryFontEnd
;            SecondaryFontEnd    - To be set equal to start of this cache
;
; Stack Variables: sFirstChar
;                  sLastChar
;
; Assumptions:
;
; On Entry: DS -> our data area
;
; On Exit: EAX is trashed
;
;******************************************************************************

cProc  ResetCacheTable,<NEAR, PUBLIC>,<cx, dx, di, es>
cBegin
        assumes ds,Data                 ;tell assembler that DS -> data segment

        mov     al,byte ptr SecondaryFontStart.high_word ;get window number
        ioregwrite  pc_vram_indx,al                      ;ask for that window

        mov     eax,SecondaryFontStart  ;set cache end = cache start
        mov     SecondaryFontEnd,eax

;------------------------------------------------------------------------------
; The cache table is cleared in an economical way by setting each entry
; corresponding to a codepoint in the new font to zero.
;

        lea     di,SecondaryFontTable   ;DI -> offset of font cache table
        mov     cx,ds
        mov     es,cx                   ;now ES:DI -> cache table for the 'stos'

        xor     eax,eax                 ;we set the entries to zero
        movzx   cx,sLastChar            ;calculate number of codepoints in
        sub     cl,sFirstChar           ;the new font
        inc     cx

rep     stosd                           ;clear the table entries

RCTExit:
cEnd

sEnd    tCode
        end
