;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  File: FONTMAN.ASM - Font manager routines                             ;
;                                                                        ;
;  This module contains routines to install, maintain, and remove        ;
;  Fonts. The following routines are defined here:                       ;
;                                                                        ;
;  FontAlloc()    - Allocate space for font. Return reference handle     ;
;  FontAddGlyph() - Add a bitmap character glyph to a font               ;
;  FontDelete()   - Delete font                                          ;
;                                                                        ;
;------------------------------------------------------------------------;
;  03/15/91   Original Version Written                    J.G.Littleton  ;
;  03/15/91   Font structure removed, now in include file JGL            ;
;  03/19/91   NextGlyph offset cleared at FontAlloc time  JGL            ;
;  03/20/91   Added check for chardata table overflow     JGL            ;
;  03/25/91   Fixed overflow in TotalWidth calculation    JGL            ;
;  03/27/91   Removed FONTMAX and HDRSIZE constants       JGL            ;
;  04/15/91   FontAddGlyph handles 0 width characters     JGL            ;
;  04/21/91   Fonts limited to 64K                        JGL            ;
;  05/02/91   Adjusted allocation pitch for >64K fonts    JGL            ;
;  09/20/91   Alloc max_heap if cannot get total width    JO             ;
;  09/30/91   Modified max_heap alloc logic               JGL            ;
;  11/12/91   Handle Based MM used                        JO		 ;
;  02/14/92   Fontmove/Fontdelete problems                JGL	 	 ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _font, _posbuf, _font_index
        .globl  _gsph_falloc, _gsph_free, _gsph_maxheap
        .globl  _gsph_deref, _gsph_memtype, _gsph_compact
        .globl  _fonthand
                
                        
;  Global Definitions
        .globl  _FontAlloc, _FontAddGlyph, _FontDelete
        .globl  _FontMove

;  Register Usage
Rarg    .set    A0
Rpitch  .set    A1                   ;must be odd register   
Rsize   .set    A2
Rcnt    .set    A3
Rid     .set    A4
Rtmp2   .set    A5                   ;must be odd register
Rmbuf   .set    A6                   ;malloc'd buffer
Rsdata  .set    A7
Rtmp    .set    A8
Rdow    .set    A9
Rchars  .set    A10
Rflags  .set    A11

F_PALLOC .set   1000
;
;------------------------------------------------------------------------;
;  FontAlloc() arguments                                                 ;
;------------------------------------------------------------------------;                                        
a       .struct
First      .field 16            ;First Character Defined
Last       .field 16            ;Last Character Defined
Break      .field 16            ;Break Character
Width      .field 16            ;Font image width (0=prop)
Height     .field 16            ;Font image height
Default    .field 16            ;Default character
TotalWidth .field 16            ;0 if unknown (truetype)
MaxWidth   .field 16            ;Max char width
        .endstruct

;------------------------------------------------------------------------;
;  FontAddGlyph() arguments                                              ;
;------------------------------------------------------------------------;                                        
aa      .struct
FontId      .field  16          ;Font identifier
Width       .field  16          ;Width of character
CharIndex   .field  16          ;Character index (ascii-firstchar)
        .endstruct

;------------------------------------------------------------------------;
;  FontAlloc - Allocate memory for font in TMS340 memory. Return font    ;
;  index to host. This index will be used by the host to reference the   ;
;  font hereafter.                                                       ;
;                                                                        ;
;  1) Check font array for open slot. If none available, exit with       ;
;     failure code (-1).                                                 ;
;  2) Determine memory requirements for font and allocate. If not        ;
;     enough memory, exit with failure.                                  ;
;  3) Place target address of font in font array and update index.       ;
;  4) Fill in font header and zero out the OW table to indicate          ;
;     that there is no character data (font glyphs) installed.           ;
;------------------------------------------------------------------------;
_FontAlloc:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        setf    16,0,0
        clr     Rflags
        Popc    Rarg                    ;pop pointer to args
;------------------------------------------------------------------------;
;  Make sure there is enough room in the installed font array to         ;
;  contain the font we are about to install.                             ;
;------------------------------------------------------------------------;
        xor     Rid,Rid
        movi    _fonthand,A8
keep_check:
        move    *A8+,Rtmp2,1
        jrz     found_slot
        inc     Rid
        cmpi    FONTMAX,Rid
        jrlt    keep_check
        movi    -1,A8
        jruc    ExitFontAlloc
found_slot:
        move    Rid,@_font_index,0
open_slot:
;------------------------------------------------------------------------;
;  Calculate memory required to store font. There are 3 components to    ;
;  a font. The header, the offset/width table, and the character data    ;
;  table.                                                                ;
;                                                                        ;
;  Header size is HDRSIZE (bytes)                                        ;
;  OWTBL  size is ((alast-afirst+1) * 16) (bytes)                        ;
;  Data   size is ((alast-afirst+1) * amaxwidth * aheight) / 8) (bytes)  ;
;  The data table is padded as necessary to be a multiple of 16 bits     ;
;------------------------------------------------------------------------;
;  Start with sizeof header
        movk    HDRSIZE,Rsize
;  Then calc and add sizeof ow table
        move    *Rarg(a.Last),Rtmp,0
        move    *Rarg(a.First),Rtmp2,0
        sub     Rtmp2,Rtmp
        addk    1,Rtmp                  ;total number of entries
        move    Rtmp,Rchars             ;save for later
        sll     4,Rtmp                  ;mult by 16 (sizeof single entry)
        add     Rtmp,Rsize              ;ow table size
        move    Rsize,Rsdata            
        sll     3,Rsdata                ;save bit length of hdr/owtbl
;  Finally calc and add size of data
        move    *Rarg(a.TotalWidth),Rtmp,0
        jrz     TotalWidthUnknown
        move    Rtmp,Rtmp2
        addk    15,Rtmp2
        andni   15,Rtmp2
        jruc    TotalWidthSet
TotalWidthUnknown:
        move    *Rarg(a.MaxWidth),Rtmp,0
        move    Rchars,Rtmp2
        mpyu    Rtmp,Rtmp2
        addk    15,Rtmp2                ;pad width to multiple of 16
        andni   15,Rtmp2                
TotalWidthSet:
        move    Rtmp2,Rpitch            ;save pitch
        move    *Rarg(a.Height),Rtmp,0
        mpyu    Rtmp,Rtmp2
        srl     3,Rtmp2
        add     Rtmp2,Rsize
;------------------------------------------------------------------------;
;  Allocate memory for FONT                                              ;
;------------------------------------------------------------------------;
malloc_font:
        Push    STK
        movi    BLK_FUNCMOVE,A8
        pushc   A8
        movi    _FontMove,A8
        pushc   A8
        Pushc   Rsize
        calla   _gsph_falloc
	setf	16,0,0
        move    A8,A8
        jrnz    malloc_ok
;------------------------------------------------------------------------;
;  Font alloc failed. If there are still fonts that can be deleted by    ;
;  the host, then exit. If not, allocate all available mem for font and  ;
;  indicate such to the host.                                            ;
;------------------------------------------------------------------------;
        move    Rid,Rid
        jrz     critical_font
        movi    -1,A8
        jruc    ExitFontAlloc
critical_font:
        calla   _gsph_maxheap
	setf	16,0,0
        move    A8,Rsize
        move    A8,Rpitch
        move    *Rarg(a.Height),A8,0
        divu    A8,Rpitch
        andni   15,Rpitch
        movi    F_PALLOC,Rflags         ;indicate partial alloc
        jruc    malloc_font
malloc_ok:
        move    Rid,Rtmp2               ;save font handle
        sll     5,Rtmp2
        addi    _fonthand,Rtmp2
        move    A8,*Rtmp2,1
        push    STK
        pushc   A8
        calla   _gsph_deref
	setf	16,0,0
        move    A8,Rmbuf                ;save malloc'd buffer address
;------------------------------------------------------------------------;
;  Insert font address into installed font array slot                    ;
;------------------------------------------------------------------------;
        move    Rid,Rtmp
        addk    1,Rtmp
        move    Rtmp,@_font_index,0     ;update font index
        move    Rid,Rtmp
        sll     5,Rtmp
        addi    _font,Rtmp              ;index into font table
        move    Rmbuf,*Rtmp,1           ;save font address in table
;------------------------------------------------------------------------;
;  Validate the font header and zero out the 'OWTBL', as no character    ;
;  data is installed yet. Each glyph needed will be installed by the     ;
;  host by calling a seperate function.                                  ;
;------------------------------------------------------------------------;
        move    *Rarg(a.First),*Rmbuf(First),0
        move    *Rarg(a.Last),*Rmbuf(Last),0
        move    *Rarg(a.Break),*Rmbuf(Break),0
        move    *Rarg(a.Width),*Rmbuf(Width),0
        move    *Rarg(a.Height),*Rmbuf(Height),0
        move    *Rarg(a.Default),*Rmbuf(Default),0
        move    Rpitch,*Rmbuf(Pitch),0
        add     Rmbuf,Rsdata
        move    Rsdata,*Rmbuf(Data),1   ;save font data start address
        clr     Rtmp
        move    Rtmp,*Rmbuf(NextGlyph),0;reset start glyph offset
;  Clear the OWTBL to indicate there are no characters installed
        move    Rmbuf,Rsdata
        addi    OwTbl,Rsdata
        clr     Rtmp
        move    Rchars,Rtmp2
        sll     2,Rtmp2                 ;size of owtbl in lwords
clear_owtbl:
        move    Rtmp,*Rsdata+,1
        dsjs    Rtmp2,clear_owtbl       
        move    Rid,A8
        add     Rflags,A8
ExitFontAlloc:
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        rets    2


;------------------------------------------------------------------------;
;  FontMove() - This font is called by the memory manager just before    ;                                                                     
;  it moves a font. We are required to fixup the abs addresses in our    ;                                                                     
;  font table, and in the font header/offset width table.                ;                                                                     
;------------------------------------------------------------------------;
_FontMove:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        Popc    Rdow			;pop handle
        Popc    A8			;pop flags (move or delete)
        Popc    Rmbuf			;new phys address
        Push    STK
        Pushc   Rdow
        calla   _gsph_deref
	setf	16,0,0
	move	A8,Rsdata	
	clr	Rid
	movi	_fonthand,A8
lookfont:
        move    *A8+,Rtmp2,1		;get handle from our table
	cmp	Rdow,Rtmp2		;q: is it one being moved?
	jrz	indexfound  		;y: 
	addk	1,Rid
	cmpi	8,Rid
	jrge	ExitFontMove
	jruc	lookfont
indexfound:
	sll	5,Rid			;index into abs font array
	addi	_font,Rid		;add offset of array
	move	Rmbuf,*Rid,1		;update with target address
;
	move	Rsdata,Rdow
        sub     Rmbuf,Rsdata		;reloc delta = old - new
        move    *Rdow(Data),A8,1	;get address of data table
        sub     Rsdata,A8		 
        move    A8,*Rdow(Data),1
        move    *Rdow(Last),Rcnt
        move    *Rdow(First),A8
        sub     A8,Rcnt
	addk	1,Rcnt
        addi    OwTbl,Rdow
loop_char:
        move    *Rdow(owOOFFSET),A8,1
        jrz     noaddress
        sub     Rsdata,A8
        move    A8,*Rdow(owOOFFSET),1
        move    *Rdow(owTOFFSET),A8,1
        sub     Rsdata,A8
        move    A8,*Rdow(owTOFFSET),1
noaddress:
        addi    128,Rdow
        dsjs    Rcnt,loop_char
ExitFontMove:
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        rets    2

;------------------------------------------------------------------------;
;  FontAddGlyph - Add a character glyph to an installed font             ;
;------------------------------------------------------------------------;
_FontAddGlyph:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10
        Push    DPTCH
        setf    16,0,0
        Popc    Rarg                    ;get ptr to arguments
        move    *Rarg(aa.FontId),Rdow,0 ;get font id
        sll     5,Rdow
        addi    _font,Rdow
        move    *Rdow,Rdow,1            ;get font address
        move    *Rdow(Pitch),Rpitch,0   ;get font pitch
        move    Rpitch,DPTCH
        move    *Rdow(Height),A8,0      ;get font height
        move    A8,DYDX
        sll     16,DYDX                 ;DYDX=Height:0
        move    Rdow,B10
        move    *B10(Data),DADDR,1      ;get font data start
        move    *B10(NextGlyph),B11,0   ;get glyph insertion offset
        add     B11,DADDR
        move    *Rarg(aa.CharIndex),A8,0 ;get character index
        sll     7,A8
        add     Rdow,A8
        addi    OwTbl,A8                
        move    A8,Rdow                 
        move    @_posbuf,SADDR,1        ;address of GDI glyph
        move    *Rarg(aa.Width),A8,0    ;get character width
        jrz     AbortGlyph
        move    A8,B12
        add     B12,B11
        cmp     B11,DPTCH               ;q: past end chardata tbl?
        jrlt    AbortGlyph              ;y: don't do it
        move    B11,*B10(NextGlyph),0   ;update glyph offset
        move    A8,B10
        movx    B10,DYDX                ;DYDX=Height:Width
        addk    7,A8
        andni   7,A8
        move    A8,SPTCH
        callr   FillinTrans
        callr   TranslateChar
AbortGlyph:
        Pop     DPTCH
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10
        rets    2
        
;------------------------------------------------------------------------;
;  FillinTrans - Fill in fields in the NEW ow table entry that will      ;
;  be used in the case of a transparent StrBlt command. These fields     ;
;  are:                                                                  ;
;                                                                        ;
;     owTALL - height of character without ascending and descending      ;
;              white space.                                              ;
;     owYADJ - Adjusted starting line of font (offset from top)          ;
;  owDWSPACE - Descending white space line count                         ;
;  owTOFFSET - Absolute address of starting non-white space data         ;
;                                                                        ;
;  Upon entry, the following is assumed:                                 ;
;                                                                        ;
;  SADDR  - Address of font character (GDI format)                       ;
;  SPTCH  - Pitch of font character (always a multiple of 8)             ;
;  DADDR  - Address of font character (GSP)                              ;
;  DYDX   - [Height:Width] of character                                  ;
;  Rarg   - pointer to arguments                                         ;
;  Rdow   - Address of characters NEW 'ow' structure                     ;
;  Rpitch - Pitch of font (GSP format)                                   ;
;                                                                        ;
;  Note: This subroutine is ONLY called from FontAddGlyph                ;
;------------------------------------------------------------------------;
FillinTrans:
        move    DYDX,Rtmp               ;get [DY:DX] of char
        zext    Rtmp,0                  ;[0:DX]
        move    Rtmp,*Rdow(owWIDE),0    ;save in dst
        move    DADDR,Rtmp
        move    Rtmp,*Rdow(owOOFFSET),1
;------------------------------------------------------------------------;
;  Count Ascending lines of white space                                  ;
;------------------------------------------------------------------------;
        move    DYDX,Rcnt
        srl     16,Rcnt                 ;set character height as count
        move    Rcnt,B13
        sll     3,B13                   ;dist to next byte of char
        move    SADDR,Rtmp2             ;save SADDR for use within loop
        setf    8,0,0                   ;we're gonna examine bytes
anextline:
        move    SPTCH,Rtmp
        srl     3,Rtmp                  ;bytes per line of character
        move    Rtmp2,B11                                        
acontline:
        move    *B11,B12,0              ;get byte of GDI font line
        jrnz    anotwhite               ;if not whitespace, exit
        add     B13,B11
        dsjs    Rtmp,acontline          ;cont line check
;  Move down to next line of character
        addk    8,Rtmp2                
        dsjs    Rcnt,anextline
anotwhite:        
        setf    16,0,0
        move    Rcnt,B14                ;save ascending count
;------------------------------------------------------------------------;
;  Count Descending lines of white space                                 ;
;------------------------------------------------------------------------;
        move    DYDX,Rcnt               ;set character height as count
        srl     16,Rcnt                 ;[0:Height]
        move    Rcnt,B13
        sll     3,B13                   ;height * 8 = offset to row
        move    Rcnt,Rtmp2
        subk    1,Rtmp2
        sll     3,Rtmp2
        move    SADDR,Rtmp
        add     Rtmp,Rtmp2
        setf    8,0,0
dnextline:
        move    SPTCH,Rtmp
        srl     3,Rtmp                  ;set width in bytes
        move    Rtmp2,B11
dcontline:
        move    *B11,B12,0
        jrnz    dnotwhite
        add     B13,B11
        dsjs    Rtmp,dcontline          ;cont line check
;  Move up to next line of character
        subk    8,Rtmp2
        dsjs    Rcnt,dnextline
dnotwhite:
        setf    16,0,0
        move    Rcnt,B13
;------------------------------------------------------------------------;
;  R13 contains descending remainder, B14 contains ascending remainder   ;
;  Use these to calculate the 4 NEW 'ow' entries.                        ;
;------------------------------------------------------------------------;        
        move    DYDX,Rtmp
        srl     16,Rtmp                 ;get font height
;
        move    Rtmp,B10
        move    Rtmp,B11
        move    Rtmp,B12
;
        sub     B13,B11                 ;descending count
        sub     B14,B12                 ;ascending count
        move    B12,B14
        add     B11,B14                 ;descend + ascend = total white count
        sub     B14,B10                 ;total height of font
        jrp     has_height
;------------------------------------------------------------------------;
;  Font character has no height, in this case we will fill in the        ;
;  entries as follows:                                                   ;
;                                                                        ;
;     owTALL = 0                                                         ;
;     owYADJ = Height                                                    ;
;  owDWSPACE = 0                                                         ;
;  owTOFFSET = 0                                                         ;
;------------------------------------------------------------------------;  
        clr     B10                     ;char has no transparent height
        move    B10,Rtmp
        move    Rtmp,*Rdow(owTALL),0
        move    Rtmp,*Rdow(owDWSPACE),0
        move    Rtmp,*Rdow(owTOFFSET),1
        move    DYDX,Rtmp
        srl     16,Rtmp
        move    Rtmp,*Rdow(owYADJ),0
        jruc    exit_FillinTrans
;------------------------------------------------------------------------;
;  Font character has height                                             ;
;------------------------------------------------------------------------;  
has_height:
        move    B10,Rtmp
        move    Rtmp,*Rdow(owTALL),0    ;set trans height
        move    B12,Rtmp                
        move    Rtmp,*Rdow(owYADJ),0    ;save ascending lines
        move    B11,Rtmp                        
        move    Rtmp,*Rdow(owDWSPACE),0 ;save descending lines
        move    B12,B12                 ;if ascending count
        jrnz    compute_toffset         ;compute transparent start addr
;  Else TOFFSET is same as OOFFSET
        move    DADDR,Rtmp
        move    Rtmp,*Rdow(owTOFFSET),1
        jruc    exit_FillinTrans
compute_toffset                        
        move    Rpitch,B13
        mpyu    B12,B13
        add     DADDR,B13
        move    B13,Rtmp
        move    Rtmp,*Rdow(owTOFFSET),1
exit_FillinTrans:
        rets    0

;------------------------------------------------------------------------;
;  TranslateChar - At this point we are all setup for a pixblt B,L.      ;
;                                                                        ;
;  Upon entry, the following is assumed:                                 ;
;                                                                        ;
;  SADDR  - Address of font character (GDI format)                       ;
;  SPTCH  - Pitch of font character (always a multiple of 8)             ;
;  DADDR  - Address of font character (GSP)                              ;
;  DPTCH  - Pitch of font (GSP format)                                   ;
;  DYDX   - [Height:Width] of character                                  ;
;  Rarg   - pointer to arguments                                         ;
;                                                                        ;
;  Note: This subroutine is ONLY called from DefineFont                  ;
;------------------------------------------------------------------------;
TranslateChar:
        move    DYDX,Rcnt
        srl     16,Rcnt                 ;height of character
        move    Rcnt,B13
        sll     3,B13                   ;offset to next row byte
moverow:
        move    DADDR,B11
        move    SADDR,B14
        move    SPTCH,Rtmp              ;pitch of GDI char
        srl     3,Rtmp                  ;   divided by 8 = bytes
        move    DYDX,B10
        zext    B10,0                   ;width of character
        jrz     noextent
movebyte:
;  Determine amount of xfer, either a byte or whats left
        movk    8,B12                   ;assume 8 bits for xfer amount
        cmp     B12,B10                 ;   unless there's less left
        jrge    xamount_set             ;   in which case
        move    B10,B12                 ;   set remainder as xfer
xamount_set:                        
        exgf    B12,0
        move    *B14,*B11,0
        exgf    B12,0
        sub     B12,B10                 ;sub xfer amount
        add     B12,B11                 ;update DST
        add     B13,B14                 ;update SRC
        dsjs    Rtmp,movebyte
;  Point SADDR and DADDR to next row of character
        addk    8,SADDR                 ;update SRC
        add     DPTCH,DADDR             ;update DST
        dsjs    Rcnt,moverow
noextent:
        rets    0

;------------------------------------------------------------------------;
;  FontDelete - Remove the most recently defined font and return its     ;
;  allocated memory to the free memory pool.                             ;
;------------------------------------------------------------------------;
_FontDelete: 
        mmtm    SP,A0,A1,A5
        setf    16,0,0
        Popc    A0
        move    *A0,A0,0		;get index to delete
        sll     5,A0
	move	A0,A1
        addi    _fonthand,A1
        move    *A1,A8,1              	;get font handle
	clr	A5
        move    A5,*A1,1		;fonthand[i] = 0
	addi	_font,A0
	move	A5,*A0,1		;font[i] = 0;	
        push    STK
        pushc   A8
        calla   _gsph_free
        mmfm    SP,A0,A1,A5
        rets    2
