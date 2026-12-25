;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: GETFONT.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with the installation and   ;
;  removal of fonts. The following routines are defined here:            ;
;                                                                        ;
;  StrBltDummy() - Dummy process to setup stack frame                    ;
;  LoadFont()    - Install a font into 340 cache                         ;
;  RemoveFont()  - Remove a font from 340 cache                          ;
;------------------------------------------------------------------------;
;  03/08/91 - Cleanup/Name changes, savescreen references removed - JGL  ;
;  03/20/91 - Implemented glyph at a time architecture- Jeffrey Ort      ;
;  03/25/91 - Calculates total glyph width for non-tt - J.Ort            ;
;  03/27/91 - Bug fix for default char                - J.Ort            ;
;  03/27/91 - Enabled non-tt font width calculation   - JGL              ;
;  03/28/91 - Aborts on invalid character (TMPFIX)    - J.Ort            ;
;  04/19/91 - Partial rewrite, fix for 0 width chars  - JGL              ;
;  04/23/91 - FontMaxWidth no longer mult by 8        - JGL              ;
;  04/30/91 - AddChar now dm_cmd, ids <= FONTMAX ok   - JGL              ;
;  05/01/91 - Forgot to clear ah if defaultchar       - JGL              ;
;  06/14/91 - >64K font support added                 - JOrt             ;
;  08/16/91 - >64K font support fix                   - MAD              ;
;  09/26/91 - if max_alloc performed flag set not to cache- J.Ort        ;
;  02/10/92 - WidthBytes added for cache detect               - J.Ort	 ;
;------------------------------------------------------------------------;
.286c
;
trace_fonts     equ     0
PCharTableIndex  equ     82
CharTableIndex  equ     52
;
.xlist
include         debug.inc
include         cmacros.inc
include         tiga.inc
include         externs.inc
.list
;
sBegin          Data
externB         LastUsedFont            ;in strblt.asm
externW         FontCharTable           ;in strblt.asm
externW         NoCache                 ;in strblt.asm
externW         FontCacheTable
externW         MRUCounter
externW         FontSegTable
externW         FontInfoTable
NbrofEntries    equ    FONTMAX
;
public  NextFontIndex
NextFontIndex   db      0               ;this is the next to be defined
sEnd            Data
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data
externW         _cstods                 ;in BITBLT.ASM
;
;------------------------------------------------------------------------;
;  StrBltDummy() - This routine exists to set up a stack frame so        ;
;  subroutines can stare a common stack frame with strblt. It is never   ;
;  called but allows us to make near calls to StrBlt subroutines.        ;
;------------------------------------------------------------------------;
cProc           StrBltDummy,<FAR>
include         strblt.inc                      
cBegin          <nogen>
cEnd            <nogen>
;
;------------------------------------------------------------------------;
;  LoadFont() - Load font to 340                                         ;
;                                                                        ;
;    Entry: DS -> Data                                                   ;
;     Exit: DS -> Data (preserved)                                       ;
;           DL contains ID for font just defined                         ;
;------------------------------------------------------------------------;
cProc   LoadFont,<NEAR,PUBLIC>
cBegin
        push    es
        push    ds
        mov     lfNewSelector,0
        mov     ax,FontMaxWidth         
        mov     dx,FontHeight
        mul     dx
        mov     lfMaxSize,ax
        mov     al,NextFontIndex        ;get next available font index
        cmp     al,FONTMAX              ;q: too many fonts?
        jbe     LFSetFont               ;n: we're OK
        cCall   RemoveFont              ;y: go remove one
;------------------------------------------------------------------------;
;  If font has not been allocated, do so now                             ;
;------------------------------------------------------------------------;
LFSetFont:
        mov     ax,CurrentIndex    
        cmp     ax,-1              ;q: is font allocated?
        je      LFAllocFont        ;n: allocate it
        jmp     LFAddGlyphs        ;y: add glyphs
;------------------------------------------------------------------------;
;  Ask 340 to allocate room for Font.                                    ;
;                                                                        ;
;  FontAlloc( MaxWidth, TotalWidth, Default, Height, Width, Break,       ;
;             Last, First )                                              ;
;------------------------------------------------------------------------;
LFAllocFont:
if      trace_fonts
        push    ax
        mov     ax,0e00h+'F'
        int     10h
        pop     ax
endif
        mov     ax,FontMaxWidth         
        push    ax                      ;push MaxWidth
        cmp     WidthBytes,0            ;q: is font TrueType?
        jne     NormalFont
;------------------------------------------------------------------------;
;  For TrueType Fonts, the total width of all fonts cannot be            ;
;  determined. So we push 0, which instructs the 340 to use              ;
;  (FontMaxWidth * num chars defined in font) for mem alloc purposes.    ;
;------------------------------------------------------------------------;
        xor     ax,ax     
        jmp     short SendTotalWidth
;------------------------------------------------------------------------;
;  For non-TrueType Fonts, sum up the total width of all defined         ;
;  characters. This allows the 340 to alloc memory more efficiently.     ;
;------------------------------------------------------------------------;
NormalFont:
        push    ds
        lds     si,lpFont               ;get pointer to font
        xor     ch,ch                   ;set up number of characters
        mov     cl,LastChar
        sub     cl,FirstChar
        inc     cx
        add     si,CharTableIndex       ;point to CharWidth table
        mov     dx,4
        push    ds
        mov     ds,cs:_cstods
        cmp     eBigFont,0
        pop     ds
        jz      NoPadding
        add     dx,2
        add     si,30
NoPadding:
        mov     ax,0                    
widthl:
        add     ax,[si]                 ;sum up all widths
        add     si,dx                   ; DX = 4 if 64k, 6 if > 64k
        loop    widthl
        pop     ds
SendTotalWidth:
        push    ax                      ;push Total Width
        mov     al,DefaultChar          
        xor     ah,ah                   
        push    ax                      ;push default character
        push    FontHeight              ;push font height
        push    FixedFontWidth          ;push fontwidth (propfont = 0)
        mov     al,BreakChar            
        xor     ah,ah                   
        push    ax                      ;push break character
        mov     al,LastChar             
        push    ax                      ;push last character
        mov     al,FirstChar            
        push    ax                      ;push first character;
        push    8                       ;this is the arguments length
        push    FontAlloc               
        cCall   _dm_ret                 
        add     sp,20                   ;fix the stack
        cmp     ax,-1                   ;q: was FontAlloc successful?
        jne     LFFontAllocDone         ;y: go update our local data
        cmp     NextFontIndex,0         ;q: all fonts deleted?
        jne     LFMakeRoom              ;n: delete another and try again
        jmp     LFErrorExit             ;y: we're screwed
LFMakeRoom:
        cCall   RemoveFont              
        jmp     LFSetFont               
LFFontAllocDone:                            
        cmp     ax,1000
        jl      GoodAlloc
        sub     ax,1000
        mov     cx,1
        mov     NoCache,cx
GoodAlloc:
        mov     CurrentIndex,ax         ;reinitialize FontCharTable
        assumes es,Data
        mov     si,DataOFFSET FontCacheTable
        shl     ax,1
        add     si,ax
        mov     dx,ds:[si]
        mov     ax,MRUCounter
        cmp     ax,dx
        jz      exit_mru
        inc     ax
        jnz     no_reset_count
        dec     ax
        shr     ax,3
        mov     MRUCounter,ax
        push    si
        mov     si,DataOFFSET FontCacheTable
        mov     cx,NbrofEntries
reset_loop:
        mov     ax,ds:[si]
        shr     ax,3
        mov     ds:[si],ax
        inc     si
        inc     si
        loop    reset_loop
        pop     si
        mov     ax,MRUCounter
        inc     ax
no_reset_count:
        mov     MRUCounter,ax
        mov     ds:[si],ax
exit_mru:
;------------------------------------------------------------------------;
;  Clear FontCharTable (1 bit flag per glyph, 256 bits kept per font)    ;
;------------------------------------------------------------------------;
        mov     ax,CurrentIndex         ;reinitialize FontCharTable
        shl     ax,5                    ;index into table (ax * (256/8))
        mov     di,DataOFFSET FontCharTable
        add     di,ax
        mov     ax,ds
        mov     es,ax                   ;ES:DI -> 256 bit flag table 
        mov     cx,256/16               ;table size in words
        xor     ax,ax
        rep     stosw                   ;zero out table
;------------------------------------------------------------------------;
;  Update font index, and copy some FONTINFO parms to a local table      ;
;  for font compares by subsequent strblts.                              ;
;------------------------------------------------------------------------;
        mov     ax,CurrentIndex;        ;AL has ID of font just defined
        mov     LastUsedFont,al         ;save as the last used font
        mov     bl,NextFontIndex                   ;save this for return value
        inc     bl                      ;get next font index
        mov     NextFontIndex,bl        ;update index
        cbw                             ;make current font's index a word
        mov     dx,ds                   ;save DS --> Data
        mov     es,dx
        assumes es,Data
        lds     si,lpFont               ;get FontInfo structure into DS:SI
        assumes ds,nothing
        mov     bx,ax
        shl     bx,1
        mov     di,DataOFFSET FontSegTable
        add     di,bx
        mov     bx,ds
        mov     es:[di],bx
        mov     bx,ax
        shl     bx,1
        mov     di,DataOFFSET FontInfoTable
        add     di,bx
        shl     bx,1
        add     di,bx
        mov     bx,ds:[si+22]
        mov     es:[di],bx
        mov     bx,ds:[si+14]
        mov     es:[di+2],bx
	mov	bx,[si+33]		
        mov     es:[di+4],bx
        mov     ds,dx                   ;DS --> Data
        assumes ds,Data
        mov     dl,al                   ;now DL has current font's index
;------------------------------------------------------------------------;
;  Parse the string we are to render, and assure that all glyphs         ;
;  required are cached in 340 memory.                                    ;
;------------------------------------------------------------------------;
LFAddGlyphs:
        mov     ax,Count                ;get count 
        mov     lCount,ax               ;save as local
        or      ax,ax                   ;q: does string exist?
        jne     LFCheckString           ;y: check it...
        jmp     LFGoodExit              ;n: get out now
public LFCheckString
LFCheckString:
        mov     ax,ds
        mov     es,ax
        lds     si,lpString             ;get ptr to string
        assumes ds,nothing
        mov     di,DataOFFSET FontCharTable
        mov     ax,CurrentIndex
        shl     ax,5
        add     di,ax
;------------------------------------------------------------------------;
;  Following must be preserved during InstallChar loop:                  ;
;  ds:si -> string[char], es->data                                       ;
;------------------------------------------------------------------------;
LFInstallChar:
        xor     ah,ah                
        lodsb                           ;al=*str++
        cmp     al,LastChar
        ja      invalid
        mov     bl,FirstChar
        sub     bh,bh                   ;clear bh and sign bit
        sub     ax,bx                   ;last-char
        jns     valid
invalid:    
        mov     al,DefaultChar
        xor     ah,ah
valid:
        mov     CharCode,ax             ;save character offset
;------------------------------------------------------------------------;
;  If character glyph is not cached on 340, then add it                  ;
;------------------------------------------------------------------------;
        mov     cx,ax
        and     cx,7
        shr     ax,3
        mov     bx,1
        shl     bx,cl
        push    di
        add     di,ax
        mov     dl,es:[di]              ;get cached flag byte
        and     dl,bl                   ;q: this glyph already cached?
        jz      LFCacheIt               ;n: cache it
        pop     di  
        jmp     LFGlyphCached           ;y: check next char
;------------------------------------------------------------------------;
;  Glyph needs to be cached. Set bit indicating it is cached in our      ;
;  table, then upload the data to the 340 os buffer, and call the 340    ;
;  FontAddGlyph to add it to the font.                                   ;
;------------------------------------------------------------------------;
LFCacheIt:
        or      es:[di],bl              ;indicate char is cached
        pop     di
;
if      trace_fonts
        push    ax
        mov     ax,0e00h+'C'
        int     10h
        pop     ax
endif
        push    ds
        push    si
        mov     al,lfBigFont
        cmp     al,0
        jz      OldStructure
        lds     si,lpFont               ;ds:si -> font
        add     si,PCharTableIndex       ;ds:si -> font.cwtbl
        mov     ax,CharCode
        shl     ax,1  ;multiply ax by 6
        mov     bx,ax
        shl     ax,1
        add     ax,bx
        jmp     NewStructure
OldStructure:
        lds     si,lpFont               ;ds:si -> font
        add     si,CharTableIndex       ;ds:si -> font.cwtbl
        mov     ax,CharCode
        shl     ax,2        
NewStructure:
        add     si,ax                   ;ds:si -> font.cwtbl[char]
        mov     ax,[si]                 ;get char width
        or      ax,ax                   ;q: does it have width?
        jz      LFCached           ;n: consider it cached
        mov     CurrentWidth,ax
        mov     al,lfBigFont
        cmp     al,0
        jz      LFGoodGlyph
        mov     dx,[si+4]
        or      dx,dx
        jz      LFInSegment
        cCall   NewSelector
        jc      LFSelectorErr           ;Abort if failed
        mov     lfNewSelector,ax
        jmp     LFGoodGlyph
LFInSegment:        
        mov     dx,[si+2]               ;get offset for later
        add     dx,lfMaxSize
        jnc     LFGoodGlyph
        cCall   NewSelector
        jc      LFSelectorErr           ;Abort if failed
        mov     lfNewSelector,ax
LFGoodGlyph:
        mov     dx,[si+2]
        pop     si
        pop     ds
        mov     ax,CurrentWidth
        add     ax,7
        shr     ax,3
        mov     bx,FontHeight
        push    dx
        mul     bx
        pop     dx
;------------------------------------------------------------------------;
;  Upload glyph to 340 os buffer                                         ;
;------------------------------------------------------------------------;
        push    es
        push    1                       ;push swizzle flag (on)
        push    ax                      ;push data length
        mov     ax,es:OffScreenAddr+2                        
        push    ax                      ;push msw 340 address
        mov     ax,es:OffScreenAddr        
        push    ax                      ;push lsw 340 address
        cmp     lfNewSelector,0
        jz      LFSameSelector
        push    lfNewSelector
        push    0
        jmp     LFNewSPushed
LFCached:
        pop     si
        pop     ds
LFSelectorErr:
        jmp     LFGlyphCached
LFSameSelector:
        push    seg_lpFont              ;push seg font data
        push    dx                      ;push off font data
LFNewSPushed:
        cCall   _synchronize           
        cCall   _host2gsp
        add     sp,12
;------------------------------------------------------------------------;
;  Now ask 340 to install it                                             ;
;------------------------------------------------------------------------;
        push    CharCode
        push    CurrentWidth
        push    CurrentIndex
        push    3
        push    AddChar
        cCall   _dm_cmd                 
        add     sp,10
        cmp     lfNewSelector,0
        jz      LFNothingNew
        mov     ax,lfNewSelector
        cCall   FreeSelect
        mov     lfNewSelector,0
LFNothingNew:        
        pop     es
LFGlyphCached:
        dec     lCount
        je      LFGoodExit
        jmp     LFInstallChar
LFGoodExit:
        mov     dx,CurrentIndex
        clc                             ;set error free
        jmp     short LFExit            ;and get out
LFErrorExit:
        stc                             ;indicate unable to define
LFExit:
        pop     ds
        pop     es
cEnd    
;
;------------------------------------------------------------------------;
;  RemoveFont() - delete a font from the 340 cache                       ;
;     Entry: DS -> Data                                                  ;
;      Exit: DS,ES are preserved                                         ;
;------------------------------------------------------------------------;
cProc   RemoveFont,<NEAR,PUBLIC>
cBegin
if      trace_fonts
        push    ax
        mov     ax,0e00h+'R'
        int     10h
        pop     ax
endif
        assumes ds,Data
        mov     si,DataOFFSET FontCacheTable
        mov     cx,NbrofEntries
        mov     bx,-1
        xor     dx,dx
        inc     dh  ; skip the first (system) font
        dec     cx
        inc     si
        inc     si
check_loop:
        mov     ax,ds:[si]
        or      ax,ax
        jz      continue_check
        cmp     ax,bx
        jae     continue_check
        mov     bx,ax
        mov     dl,dh
continue_check:
        inc     dh
        inc     si
        inc     si
        loop    check_loop
        xor     dh,dh
        mov     si,DataOFFSET FontCacheTable
        mov     ax,dx
        shl     ax,1
        add     si,ax
        xor     ax,ax
        mov     ds:[si],ax
        mov     si,DataOFFSET FontSegTable
        mov     ax,dx
        shl     ax,1
        add     si,ax
        xor     ax,ax
        mov     ds:[si],ax
        push    dx
        push    1                       ;no arguments for this command
        push    DeleteFont              ;send the command
        cCall   _dm_cmd                 ;call TIGA
        add     sp,6                    ;fix the stack
        mov     al,NextFontIndex
        dec     al
        mov     NextFontIndex,al
cEnd
;
;
;______________________________________________________________;
; NewSlector()-                                                ;
; This function allocates a new selector for >64K fonts if     ;
; the font crosses a segment boundary.                         ;
; Entry: ds:si points to charwidth table entry for character   ;
; Exit: AX = new selector                                      ;
; Registers Trashed:AX,BX,CX,DX                                ;
;--------------------------------------------------------------;
cProc   NewSelector,<NEAR,PUBLIC>
cBegin
        
        mov     ax,6
        mov     bx,seg_lpFont
        int     31h     ;get segment base address
        jc      NSErrorExit
        add     dx,[si+2]
        adc     cx,[si+4]   ;calculate new base address
        mov     bx,cx
        xor     ax,ax
        mov     cx,1
        int     31h     ;get a selector from ldt
        jc      NSErrorExit
        mov     cx,bx
        mov     bx,ax
        mov     ax,7
        int     31h     ;set selector base address
        jc      NSErrorExit
        mov     ax,8
        xor     cx,cx
        mov     dx,-1
        int     31h     ;set selector limit to 64K
        jc      NSErrorExit
        mov     ax,bx
        clc
        jmp     NSExit
NSErrorExit:
        stc
NSExit:
cEnd
;
;
;
;-------------------------------------------------------------------
; FreeSelect- Frees an allocated selector
; Entry- AX = selector to free
;-------------------------------------------------------------------
cProc   FreeSelect,<NEAR,PUBLIC>
cBegin
        mov     bx,ax
        mov     ax,1
        int     31h
cEnd
sEnd            Code
end
