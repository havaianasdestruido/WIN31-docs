        .width    132
;-------------------------------------------------------------------------;
;                                  TIGA                                   ;
;           Copyright (c) 1990 Texas Instruments Incorporated.            ;
;                          All Rights Reserved                            ;
;-------------------------------------------------------------------------;
;   TIGA - MS Windows driver, Graphics Manager                            ;
;-------------------------------------------------------------------------;
;                                                                         ;
; _BBstart and _BBcont functions                                          ;
;                                                                         ;
;     These two routines form the TMS340-resident portion of the TIGA     ;
;     implementation of the MS Windows bitblt function.                   ;
;                                                                         ;
;     If the pixmaps (source and destination) are too large to blit in a  ;
;     single step, the software running on the host processor partitions  ;
;     the pixmaps into smaller horizontal bands, each of which is the     ;
;     full width of the original pixmap but which contains only as many   ;
;     rows of the original as can be processed in a single step.          ;
;                                                                         ;
;     The _BBstart routine is called to begin processing the first band   ;
;     of a new pixmap.  Thereafter, the _BBcont routine is called as many ;
;     times as necessary to process successive bands of the same pixmap.  ;
;     If the pixmap is small enough to process in a single step, only the ;
;     _BBstart routine is called.                                         ;
;-------------------------------------------------------------------------;
;  History                                                                ;
;    09/18/90...Original version written.................Jerry Van Aken   ;
;    10/01/90...Expand mono source: 1->BgColor,0->FgColor...J. Van Aken   ;
;    10/02/90...Update copy of pkt in B14 if banding used...J. Van Aken   ;
;    10/17/90...Fixed typos in ROPs 0x13,0x3B,0x5C,0x5E.....J. Van Aken   ;
;    10/22/90...Special-cased 2-operand ROPs for 340x0......J. Van Aken   ;
;    11/02/90...Fixed PBV problem in 2-operand PIXBLTs......J. Van Aken   ;
;    11/07/90...Fixed uninitialized pattern pointer bug.....J. Van Aken   ;
;    11/29/90...Band if dest onscreen and source null.......J. Van Aken   ;
;    03/01/91...Fixed translation problems..................Mike Asal     ;
;    03/01/91...Eliminated potential problem in start edge..Mike Asal     ;
;    03/06/91...Restricted xlate to scr>mem & mem>scr repl..Mike Asal     ;
;    03/07/91...Fixed problem with offscreen buffer case....Mike Asal     ;
;    04/10/91...mono patns to 1bpp dst use c0/c1 (s/c only) J.G.Littleton ;
;    07/15/91...fastxlate exited without scanlines in dy    Mike Asal     ;
;    09/23/91...Fixed bug in shrink src                     Graham Short  ;
;-------------------------------------------------------------------------;
;
; Debug flag for this routine
Debug_MSWblit   .set   0
;
; Declare externally defined global variables
;
        .ref      _winxlate           ;display color translation enable
        .ref      _winpsize           ;OEM display pixel size
        .ref      _xlate              ;256-byte color translation table
        .ref      _ixlate             ;256-byte inverse translation table
        .ref      _posbuf             ;pointer to offscreen buffer area
        .ref      _ossize             ;size of offscreen buffer in bytes
        .ref      _ppatnbuf           ;pointer to 8x8 pattern buffer
        .ref      _target             ;HW present information
;
; Declare externally defined subroutines
;
        .ref      _lcpfill            ;fill with color pattern
        .ref      _lmpfill            ;expand monochrome to color
;
; Declare globals defined in this module
;
        .def      _BBstart,_BBcont    ;two entry points
;
; Define maximum OEM display pixel size (1, 4, 8, 16, or 32 bits).
;                                               ; typedef struct {
PSIZEMAX         .set   8        ;maximum OEM display pixel size
;
; Define fields in BBPACKET data packet.
;
bb               .struct                         ; typedef struct {
DstBm            .field 32                       ;     long   DstBm;
DstX             .field 16                       ;     short  DstX;
DstY             .field 16                       ;     short  DstY;
SrcBm            .field 32                       ;     long   SrcBm;
SrcX             .field 16                       ;     short  SrcX;
SrcY             .field 16                       ;     short  SrcY;
Xext             .field 16                       ;     short  Xext;
Yext             .field 16                       ;     short  Yext;
Rop              .field 32                       ;     long   Rop;
FgColor          .field 32                       ;     long   FgColor;
BgColor          .field 32                       ;     long   BgColor;
Flags            .field 16                       ;     short  Flags;
Scans            .field 16                       ;     short  Scans;
FgBrush          .field 32                       ;     long   FgBrush;
BgBrush          .field 32                       ;     long   BgBrush;
sizeof           .field 1                        ;
                 .endstruct                      ; } BBPACKET;

; Statically allocate buffers for bitblt routines.
;
        .even     32
        .bss      _Pptr,32,1            ;pointer to brush pattern
        .bss      _Pbuf,8*8*PSIZEMAX,1  ;retain 8x8 pattern for brush
        .bss      _bbpktbuf,bb.sizeof,1 ;store packet info
;
; Blit status flag bit definitions
;
BR0FLAG .set      1       ;brush format field (bits 1-3):
BR1FLAG .set      2       ;  0 = solid, 1 = null, 2 = mono 8x8
BR2FLAG .set      3       ;  3 = hatch 8x8, 4 = color 8x8
SCFFLAG .set      4       ;source color format: 0=mono, 1=OEM color
DCFFLAG .set      5       ;dest'n color format: 0=mono, 1=OEM color
PTNFLAG .set      6       ;set if brush is 8x8 pattern (color, mono)
SRCFLAG .set      7       ;set if source pixmap exists
SNONFLAG .set     8       ;set if source pixmap is not onscreen
DNONFLAG .set     9       ;set if dest'n pixmap is not onscreen
SPFFLAG .set      10      ;set to prefetch first source word in row
CONTFLAG .set     12      ;set if entry point is _BBcont
BANDFLAG .set     13      ;set if bitblt divided into horiz. bands
OVLPFLAG .set     14      ;set if screen overlap forces bottom-up banding
XLATE_RES  .set   15      ;set if result must be translated
IXLATE_SRC .set   16      ;set if source must be inverse translated
XLATE_SRC  .set   17      ;set if source must be translated
IXLATE_DST .set   18      ;set if destination must be inverse translated
COMPBLT  .set     30      ;set if composite blt
NO_VFILL .set     31      ;set if destination supports block write
;
; Symbolic A-file register name definitions
;
Sptr    .set      A0      ;pointer to source pixmap
Spitch  .set      A1      ;pitch of source pixmap
Srowinc .set      A1      ;source row increment (pitch - width)
Dptr    .set      A2      ;pointer to destination pixmap
Drowinc .set      A3      ;destination row increment (pitch - width)
Dpitch  .set      A3      ;pitch of destination pixmap
Pptr    .set      A4      ;pointer into 8x8 fill pattern (or "brush")
psize   .set      A5      ;OEM display pixel size
Prowend .set      A5      ;pointer to end of current row
Pend    .set      A6      ;pattern end address (initial Pptr + Plength)
Bptr    .set      A6      ;pointer to offscreen buffer
Rptr    .set      A6      ;pointer to onscreen result pixmap
Plength .set      A7      ;length in bits of entire 8x8 pattern
Bpitch  .set      A7      ;offscreen buffer pitch
Browinc .set      A7      ;offscrn buffer row increment (pitch-width)
Rrowinc .set      A7      ;onscreen result pixmap row increment
log2ps  .set      A8      ;shift count = log2(display pixel size)
Ppitch  .set      A8      ;pitch of 8x8 brush pattern
temp    .set      A9      ;temporary register
temp2   .set      A10     ;temporary register 2
ptr1    .set      A10     ;temporary pointer
BACK    .set      A10     ;address for jump to ROP routine
temp3   .set      A11     ;temporary register 3
ptr2    .set      A11     ;temporary pointer
pxlate  .set      A11     ;base address of xlate[] or ixlate[] table
ROP     .set      A11     ;address for jump back from ROP routine
nloops  .set      A12     ;no. of 32-bit fetches per row (minus one)
width   .set      A12     ;width of destination pixmap in bits
nrows   .set      A13     ;no. of rows in current band of pixmap
pkt     .set      A14     ;pointer to BBPACKET argument
;
; Symbolic B-file register name definitions
;
S       .set      B1      ;source pixel value
D       .set      B3      ;destination pixel value
Btemp   .set      B4      ;temporary register
count2  .set      B4      ;auxiliary loop counter
flags   .set      B5      ;blit status flags (see FLAG constants)
count   .set      B6      ;loop counter
PADDR   .set      B7      ;pattern address register
PPTCH   .set      B8      ;pattern pitch (8 times pixel size)
P       .set      B9      ;pattern (brush) pixel value
PRWEND  .set      B10     ;end address of current row of pattern
npixels .set      B10     ;number of pixels in row of pixmap
R       .set      B11     ;result pixel value
rowcount .set     B11     ;number of rows remaining
xormask .set      B12     ;all 1s to simulate ROP > 127
clipmask .set     B13     ;concat. clipping masks for left/right edges
Salign  .set      B14     ;shift amount to align source to dest'n
;
; Standard 340x0 B-file register names
;
SADDR   .set      B0      ;PixBlt source address
SPTCH   .set      B1      ;PixBlt source pitch
DADDR   .set      B2      ;PixBlt dest'n address
DPTCH   .set      B3      ;PixBlt source pitch
OFFSET  .set      B4      ;address of pixel at screen x-y origin
WSTART  .set      B5
WEND    .set      B6
DYDX    .set      B7      ;PixBlt width, height
COLOR0  .set      B8      ;background color
COLOR1  .set      B9      ;foreground color
;
; Symbolic TMS340x0 I/O register name definitions
;
CONTROL .set      0C00000B0h          ;PPOP, T, W, PBH, PBV, etc.
PSIZE   .set      0C0000150h          ;pixel size register

 .copy "wingsp.inc"
;------------------------------------------------------------------------
;----------------------[ _BBcont ENTRY POINT ]---------------------------
;------------------------------------------------------------------------
_BBcont:

        mmtm      SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
        mmtm      SP,DPTCH,OFFSET,WSTART,WEND
        move      *-A14,temp,1        ;get pointer to scans argument
;
; Fetch scans argument (number of scan lines in current horizontal band).
;
        setf      16,0,0              ;
        move      *temp,temp,0        ;fetch scans argument
        movi      _bbpktbuf,pkt       ;load address of bitblt packet
        move      temp,*pkt(bb.Scans),0 ;update scans field in packet
;
; Get flag bits from BBPACKET data structure.
;
        setf      6,0,0               ;
        move      pkt,B14             ;
        move      *B14(bb.Flags),flags,0 ;get blit status flags
        ori       1<<CONTFLAG,flags   ;set "continue bitblt" flag
;
; Clear Pptr register to indicate that _Pptr location contains pointer.
;
        clr       Pptr                ;pointer in _Pptr is valid
        setf      16,0,0              ;
        jr        common_ep           ;jump to common entry point


;------------------------------------------------------------------------
;------------------------[ _BBstart ENTRY POINT ]------------------------
;------------------------------------------------------------------------
_BBstart:

        mmtm      SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
        mmtm      SP,DPTCH,OFFSET,WSTART,WEND
        move      *-A14,pkt,1         ;get pointer to data packet
;
; Get flag bits from BBPACKET data structure.
;
        setf      6,0,0               ;
        move      pkt,B14             ;

 .if Debug_MSWblit
 .globl _solid_fill
 .globl _xor_fill
 .globl _expand_blt
 .globl _overlap_blt
 .globl _normal_blt 
 .globl _solid_brush
 .globl _mono_pattern
 .globl _color_pattern
 .globl _expand_pattern
 .globl _shrink_pattern
 .globl _no_pattern
 .globl _needband
 .globl _mem2screen
 .globl _screen2mem
 .globl _scrn2scrn
 .globl _fast_xlate
 .globl _translate_dest
 .globl _translate_src
 .globl _expand_source
 .globl _shrink_source
 .globl _screen_overlap
 .globl _ROP_check
 .globl _MSWblit

    mmtm    SP,SPTCH,DPTCH,COLOR0,COLOR1
    move    *B14(bb.SrcBm),SADDR,1
    move    *B14(bb.SrcX),SPTCH,1
    move    *B14(bb.DstBm),DADDR,1
    move    *B14(bb.DstX),DPTCH,1
    move    *B14(bb.Xext),DYDX,1
    move    *B14(bb.BgColor),COLOR0,1
    move    *B14(bb.FgColor),COLOR1,1
    move    *B14(bb.Rop+16),B10,0 
    move    *B14(bb.Flags),B11,0 
    move    *B14(bb.Scans),B12,0 

_MSWblit:
    mmfm    SP,SPTCH,DPTCH,COLOR0,COLOR1
 .endif

        move      *B14(bb.Flags),flags,0 ;get blit status flags
;
; Get global pointer to current 8x8 brush pattern.
;
        move      @_ppatnbuf,Pptr,1   ;copy global pattern pointer
        move      Pptr,@_Pptr,1       ;make local copy of pointer
        btst      BR2FLAG,flags       ;does ROP use color pattern?
        jrnz      gotpptr             ;if so, jump

        btst      BR1FLAG,flags       ;does ROP use mono pattern?
        jrnz      gotpptr             ;if so, jump

        clr       Pptr                ;this ROP does NOT use a pattern
gotpptr:
;
; Get OEM display pixel size from TMS340x0 hardware register.  Treat
; pixel size of 1 bit the same as monochrome.
;
        move      @PSIZE,psize,0      ;get pixel size in bits
        btst      0,psize             ;pixel size = 1 bit ?
        jrz       psnot1              ;jump if pixel size > 1 bit

        andni     (1<<DCFFLAG)|(1<<SCFFLAG),flags ;clear color flags
        btst      BR2FLAG,flags       ;is brush a color 8x8 pattern?
        jrz       okayps              ;jump if brush is not pattern
;
; Change brush type code from "color pattern" to "monochrome pattern".
;
        subk      (1<<BR2FLAG)-(1<<BR1FLAG),flags  ;set mono patn flag
okayps:
        move      flags,*B14(bb.Flags),0 ;update blit status flags
psnot1:
;
; Determine whether _BBcont will be called later.
;
        setf      16,0,0              ;
        move      *pkt(bb.Scans),temp,0 ;no. of scan lines in "band"
        move      *pkt(bb.Yext),temp2,0 ;full height of blit region
        cmp       temp,temp2          ;SCANS < YEXT ==> _BBcont called
        jreq      common_ep           ;jump if _BBcont not called
; Save bitblt packet information for later call to _BBcont routine.
        ori       1<<CONTFLAG,flags   ;set flag to continue blit later
        move      pkt,ptr1            ;point to packet on stack
        movi      _bbpktbuf,pkt       ;point to static buffer
        move      pkt,B14             ;update copy of pkt pointer
        move      pkt,ptr2            ;copy buffer pointer again
        movk      bb.sizeof/16,count  ;no. of words in packet
copyloop:
        move      *ptr1+,*ptr2+,0     ;copy next word of packet
        dsj       count,copyloop      ;entire packet saved?

;------------------------------------------------------------------------
;
; Common entry point for BBstart and BBcont functions.
;
;------------------------------------------------------------------------
common_ep:
        setf      2,0,0
        clr       Dptr
        move      Dptr,@CONTROL+6,0   ;turn windowing off
        setf      16,0,0

        move      @_target,temp,0
        btst      HPVRAM,temp
        jrnz      vfill_possible
vfill_not_possible:
        ori       (1<<NO_VFILL),flags   

vfill_possible:
        move      *pkt(bb.DstBm),Dptr,1 ;point to dest'n pixmap
        jrz       okaydos             ;jump if dest'n onscreen
        ori       (1<<DNONFLAG)+(1<<NO_VFILL),flags   ;set "dest'n offscreen" flag
okaydos:
        move      *pkt(bb.SrcBm),Sptr,1 ;point to source pixmap
        jrz       okaysos             ;jump if source onscreen
        ori       1<<SNONFLAG,flags   ;set "source offscreen" flag
okaysos:
        inc       Sptr                ;Sptr == -1 ? (null source?)
        jrz       okaysrc             ;jump if source is null
        ori       1<<SRCFLAG,flags    ;set "source exists" flag
okaysrc:
        dec       Sptr                ;restore original Sptr
        move      @PSIZE,psize,0      ;get OEM display pixel size (bits)
        lmo       psize,log2ps        ;convert multiply by psize to shift
        xori      01Fh,log2ps         ;shift amount = log2(pixel size)

;-------------------[ DESTINATION ADDRESS AND PITCH ]--------------------
;
; Calculate destination pixmap base address and pitch.  The pitch is the
; difference in starting addresses of two successive rows of the pixmap.
;
;     if (destination is onscreen) {
;         Dpitch = DPTCH
;         Dptr = cvxyl(DSTX, DSTY)
;     } else {                        /* dest'n is in offscreen buffer */
;         if (destination is monochrome) {
;             width = XEXT
;             xoffset = DSTX & 0xF            /* bit # within word */
;         } else {
;             width = XEXT*psize
;             xoffset = (DSTX*psize) & 0xF    /* bit # within word */
;         }
;         Dptr = DSTBM + xoffset                /* dest'n pointer */
;         Dpitch = 16*((xoffset+width+15)/16)   /* dest'n pitch */
;     }
;
;------------------------------------------------------------------------
        btst      DNONFLAG,flags      ;is dest'n pixmap offscreen?
        jrnz      dstoff              ;if so, jump

; Destination pixmap is onscreen.  Get base address and pitch.
        move      DPTCH,Dpitch        ;pitch of dest'n pixmap
        move      *pkt(bb.DstX),Dptr,1 ;get (DSTX,DSTY)
        cvxyl     Dptr,Dptr           ;address of first dest'n pixel
        jr        okaydptr            ;

; Destination pixmap is offscreen.  Get base address and pitch.
dstoff:
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        move      *pkt(bb.DstX),Dpitch,0 ;starting x coord.
        btst      DCFFLAG,flags       ;dest'n monochrome or color?
        jrz       dmono               ;jump if dest'n is monochrome

        sll       log2ps,width        ;width = XEXT*psize
        sll       log2ps,Dpitch       ;xoffset*psize
dmono:
        movk      0Fh,temp            ;mask for 4 LSBs of address
        and       temp,Dpitch         ;isolate subword address bits
        move      *pkt(bb.DstBm),Dptr,1 ;get dest'n base address
        add       Dpitch,Dptr         ;point to first dest'n pixel
        add       width,Dpitch        ;row width + starting bit no.
        addk      15,Dpitch           ;round up to next word boundary
        andn      temp,Dpitch         ;dest'n pitch (multiple of 16)
okaydptr:

;----------------------[ SOURCE ADDRESS AND PITCH ]----------------------
;
; Calculate source pixmap base address and pitch.  The pitch is the
; difference in starting addresses of two successive rows of the pixmap.
;
;     if (source is onscreen) {
;         Dpitch = DPTCH
;         Dptr = cvxyl(SRCX, SRCY)
;     } else {                        /* source is in offscreen buffer */
;         if (source is monochrome) {
;             width = XEXT
;             xoffset = SRCX & 0xF            /* bit # within word */
;         } else {
;             width = XEXT*psize
;             xoffset = (SRCX*psize) & 0xF    /* bit # within word */
;         }
;         Dptr = SRCBM + xoffset                /* source pointer */
;         Dpitch = 16*((xoffset+width+15)/16)   /* source pitch */
;     }
;
;------------------------------------------------------------------------
        btst      SRCFLAG,flags       ;does source pixmap exist?
        jrz       okaysptr            ;jump if source does not exist

        btst      SNONFLAG,flags      ;is source pixmap offscreen?
        jrnz      srcoff              ;if so, jump

; Destination pixmap is onscreen.  Get base address and pitch.
        move      DPTCH,Spitch        ;pitch of source pixmap
        move      *pkt(bb.SrcX),Sptr,1 ;get (SRCX,SRCY)
        cvxyl     Sptr,Sptr           ;address of first source pixel
        jr        okaysptr            ;

; Destination pixmap is offscreen.  Get base address and pitch.
srcoff:
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        move      *pkt(bb.SrcX),Spitch,0 ;starting x coord.
        btst      SCFFLAG,flags       ;source monochrome or color?
        jrz       smono               ;jump if source monochrome

        sll       log2ps,width        ;width = XEXT*psize
        sll       log2ps,Spitch       ;xoffset*psize
smono:
        movk      0Fh,temp            ;mask for 4 LSBs of address
        and       temp,Spitch         ;isolate subword address bits
        move      *pkt(bb.SrcBm),Sptr,1 ;get source base address
        add       Spitch,Sptr         ;point to first source pixel
        add       width,Spitch        ;row width + starting bit no.
        addk      15,Spitch           ;round up to next word boundary
        andn      temp,Spitch         ;source pitch (multiple of 16)
okaysptr:

;-------------------------[ SPECIAL CASE ROPS ]--------------------------
;
; ROPs that require no more than two operands will be treated as special
; cases in order to make them execute faster.  They will be performed as
; TMS340x0 FILL or PIXBLT instructions.  Three-operand ROPs are not
; special cased; they are handled by generic bitblt code that is not as
; fast, but is general enough to handle all cases correctly.
;
;------------------------------------------------------------------------
;;;;  JR  notspecial  ;---------------[ DEBUG!!! ]-----------------
        move      *pkt(bb.Rop+16),ROP,0 ;get 8-bit ROP code (0-extended)
        cmpi      0CCh,ROP
        jrnz      skip_xcheck
        move      flags,Btemp
        srl       1,Btemp
        xor       flags,Btemp
        btst      SNONFLAG,Btemp
        jrz       skip_xcheck
        btst      SCFFLAG,flags
        jrz       skip_xcheck
        move      @_winxlate,temp,0   ;is pixel translation required?
        jrnz      _xlatecopy          ;if so, jump (xlate special case)
skip_xcheck:
        movi      SPECIALROP,temp     ;point to table of special ROPs
        add       ROP,temp            ;ROP = bit displacement into table
        setf      1,0,0               ;set up for 1-bit move
        move      *temp,temp,0        ;read bit from table
        setf      16,0,0              ;restore field size to word
        jrnz      special             ;jump if ROP is special case
        jr        notspecial          ;else jump to 3-operand code
;
; 256-bit table indicates which 28 of the 256 ROPs are special cased.
;
SPECIALROP:
        .word     8421h,0002h,0004h,0008h,0010h,8421h,0040h,0080h
        .word     0100h,0200h,8421h,0800h,1000h,2000h,4000h,8421h
;
; ROP is to be treated as a special case -- assuming that the source or
; pattern bitmap is not to be "shrunk" (reduced from OEM display pixel
; size to monochrome).  (Shrinking is handled by the generic 3-operand
; code.)  Set up TMS340x0's DYDX register for FILL or PIXBLT instruction.
;
special:
        move      pkt,B14             ;copy pointer to BBPACKET structure
        move      *pkt(bb.Scans-16),nrows,1 ;get height of current band
        move      *pkt(bb.Xext),temp,0 ;get bitblt width Xext
        movx      temp,nrows          ;concatenate Xext, scans
        move      nrows,DYDX          ;set blit width and height
;
; Begin decoding the ROP to determine whether this is one of the 12
; ROPs that use a brush.  If so, the ROP's 2 hex digits do not match.
;
        move      ROP,temp            ;copy 2 hex digits of ROP code
        srl       4,temp              ;align upper, lower hex digits
        xor       ROP,temp            ;compare 2 digits
        sll       32-4,temp           ;do 2 hex digits of ROP match?
        jrnz      usebrush            ;if not, jump (ROP uses a brush)
;
; This is one of the 16 ROPs that do NOT use a brush.  Is this one of
; the 4 ROPs (0x00, 0x55, 0xAA, 0xFF) that also do not use a source?
; If so, the upper and lower 2 bits of each hex digit in the ROP match.
;
        move      ROP,temp            ;copy 2 hex digits of ROP code
        srl       2,temp              ;align upper, lower bit pairs
        xor       ROP,temp            ;compare 2 bit pairs in lower digit
        sll       32-2,temp           ;bit pairs equal if no source
        jrnz      usesource           ;jump if ROP uses a source pixmap
;
; This is one of the 4 ROPs that use neither source nor brush.  ROPs
; 0x00 and 0xFF are implemented as REPLACE FILLs, while ROPs 0x55 and
; 0xAA are implemented as XOR FILLs.  Set up FILL parameters.
;
        move      Dptr,DADDR          ;load start address for fill
        move      Dpitch,DPTCH        ;load pitch for area fill
        btst      DCFFLAG,flags       ;is destination monochrome?
        jrnz      dcfokay             ;jump if dest'n is oem pixel size

        movk      1,temp              ;destination is monochrome
        move      temp,@PSIZE,0       ;set pixel size = 1 bit
        move      @PSIZE,temp,0       ;(I/O register load interlock)
dcfokay:
        move      ROP,temp            ;copy 2 hex digits of ROP code
        srl       1,temp              ;align adjacent pairs of bits
        subb      COLOR1,COLOR1       ;fill color = all 1s or all 0s
        xor       ROP,temp            ;compare pairs of adjacent bits
        sll       32-1,temp           ;do 2 LSBs of ROP code match?
        jrnz      usexorfill          ;if not, jump (do ROP as XOR FILL)
;
; ROP code is either 0x00 or 0xFF.  Implement as REPLACE FILL.
; Default PPOP field in TMS340x0 CONTROL register is REPLACE (0).
;
_solid_fill:
        btst      NO_VFILL,flags
        jrz       use_vfill
use_fill:
        fill      L                   ;fill with solid brush
        jruc      solid_fill_done

use_vfill:
        vlcol
        vfill     L

solid_fill_done:
        jr        finishup            ;
;
; ROP code is either 0x55 or 0xAA.  Implement as XOR FILL.
;
usexorfill:
        setf      5,0,0               ;
        movk      0Ah,temp            ;XOR PPOP code
        move      temp,@CONTROL+10,0  ;set PPOP = XOR
        move      @CONTROL+10,temp,0  ;(I/O register load interlock)
_xor_fill:
        fill      L                   ;fill destination pixmap
        jr        finishup            ;
;
; This is one of the 12 ROPs that require a source but no brush (0x11,
; 0x22, 0x33, 0x44, 0x66, 0x77, 0x88, 0x99, 0xBB, 0xCC, 0xDD, and 0xEE).
; The case of a color source and monochrome destination will NOT be
; treated as a special case; it will be handled by the generic code.
;
usesource:
        btst      DCFFLAG,flags       ;is dest'n color or monochrome?
        jrnz      colordst            ;jump if dest'n is NOT monochrome
        btst      SCFFLAG,flags       ;is source monochrome also?
        jrnz      notspecial          ;if not, jump (not special case)

        movk      1,temp              ;destination is monochrome
        move      temp,@PSIZE,0       ;set pixel size = 1 bit
colordst:
;
; Convert 8-bit Microsoft ROP code to 4-bit TMS340x0 boolean PPOP code.
; The 8 ROP bits (d,c,b,a,d,c,b,a) get converted to (b,a,~d,~c).
;
        movk      0Ch,temp            ;mask to xor 2 MSBs of hex digit
        xor       ROP,temp            ;complement 2 bits
        srl       2,temp              ;right justify 4-bit boolean PPOP
        setf      4,0,0               ;
        zext      temp,0
        jrz       vblt_possible
        ori       1<<NO_VFILL,flags
vblt_possible
        move      temp,@CONTROL+10,0  ;load 4 LSBs of PPOP (MSB is 0)
;
; Is source color format (pixel size) same as that of destination?
;
        btst      DCFFLAG,flags       ;is dest'n color or monochrome?
        jrz       samesize            ;jump if source, dest'n both mono
        btst      SCFFLAG,flags       ;is source monochrome or color?
        jrnz      samesize            ;jump if source, dest'n both color
;
; Source is monochrome and destination is color.  Expand source to color.
;
mono2color:
        move      Dptr,DADDR          ;load start address for fill
        move      Dpitch,DPTCH        ;load pitch for area fill
        move      Sptr,SADDR          ;load source pixmap address
        move      Spitch,SPTCH        ;load source pitch
        btst      NO_VFILL,flags
        jrz       use_vblt
        move      *B14(bb.FgColor),COLOR0,1 ;expand 0s to foreground
        move      *B14(bb.BgColor),COLOR1,1 ;expand 1s to background
_expand_blt:
        pixblt    B,L                 ;expand source bitmap to color dest
        jr        finishup            ;

 .globl _vblt_break
_vblt_break:
use_vblt:
        move      *B14(bb.FgColor),COLOR1,1 ;expand 0s to foreground
        vlcol
        vfill     L

        move      *B14(bb.BgColor),COLOR1,1 ;expand 1s to background
        vlcol
        move      Dptr,DADDR          ;load start address for fill
        move      Sptr,SADDR          ;load source pixmap address
        vblt      B,L
        jr        finishup            ;

;
; Source and dest'n color formats are the same.  If they are both
; onscreen, they may overlap.  Even if they do, they can still be
; treated as special cases through the TMS340x0's PBH,PBV bits.
;
samesize:
        move      Dptr,DADDR          ;load dest'n pixmap address
        move      Dpitch,DPTCH        ;load dest'n pitch
        move      Sptr,SADDR          ;load source pixmap address
        move      Spitch,SPTCH        ;load source pitch
        btst      SNONFLAG,flags      ;is source on or off screen?
        jrnz      nooverlap           ;jump if source is offscreen
        btst      DNONFLAG,flags      ;is dest'n on or off screen?
        jrnz      nooverlap           ;jump if dest'n is offscreen
;
; Source and destination pixmaps are both onscreen.  Need to determine
; whether overlap is a problem -- and it is if SrcX <= DstX < SrcX+Xext
; and SrcY <= DstY < SrcY+Yext.  (In case the bitblt is banded, use Scans
; in place of Yext above.)
;
        move      *pkt(bb.SrcX),temp,1 ;get source x and y coordinates
        move      *pkt(bb.DstX),temp2,1 ;get dest'n x and y coordinates
        cmpxy     temp,temp2          ;compare dest'n, source x and y
        jryn      nooverlap           ;jump if SrcY > DstY (no overlap)
        jryz      pbhcheck            ;jump if SrcY == DstY (horz ovlp?)

        addxy     nrows,temp          ;calculate (SrcX+Xext, SrcY+Scans)
        cmpxy     temp,temp2          ;(DstX,DstY)<(SrcX+Xext,SrcY+Scans)?
        jrynn     nooverlap           ;jump if DstY >= SrcY+Scans (no ovlp)
        jrxnn     nooverlap           ;jump if DstX >= SrcX+Xext (no ovlp)

        subxy     nrows,temp          ;restore (SrcX, SrcY)
        subxy     nrows,temp          ;calculate (SrcX-Xext, SrcY-Scans)
        cmpxy     temp2,temp          ;is SrcX-Xext < DstX ?
        jrxnn     nooverlap           ;jump if SrcX-Xext >= DstX
;
; Source and destination overlap but do NOT begin on same scan line.  Set
; PBV=1 to blit from bottom to top.  Adjust start address accordingly.
;
        srl       16,nrows            ;right justify Scans
        dec       nrows               ;Scans - 1
        mpys      Dpitch,nrows        ;(Scans - 1)*(screen pitch)
        add       nrows,Sptr          ;point to source pixmap bottom edge
        add       nrows,Dptr          ;point to dest'n pixmap bottom edge
        movk      2,temp              ;need to set PBH=0, PBV=1
        jr        dirokay             ;
;
; Source and destination rectangles begin on the same scan line.
; Determine whether horizontal overlap is a problem.
;
pbhcheck:
        jrxn      nooverlap           ;jump if SrcX > DstX
        jrxz      nooverlap           ;jump if SrcX == DstX

        addxy     nrows,temp          ;(SrcX+Xext, SrcY+Scans)
        cmpxy     temp,temp2          ;is DstX < SrcX+Xext ?
        jrxnn     nooverlap           ;jump if DstX >= SrcX+Xext
;
; The source and destination pixmaps overlap and begin on same scan line.
; Set PBH=1 to blit from right to left.  Adjust start address accordingly.
;
        clr       temp2               ;
        movx      nrows,temp2         ;copy Xext
        sll       log2ps,temp2        ;width in bits = Xext*psize
        add       temp2,Sptr          ;point to source pixmap right edge
        add       temp2,Dptr          ;point to source pixmap right edge
        movk      1,temp              ;need to set PBH=1, PBV=0
        jr        dirokay             ;
;
; Deal with overlap problem by reversing bitblt horizontal or vertical
; direction.  Blit from right to left if PBH=1 or from bottom to top
; if PBV=1.  Adjust starting source and dest'n addresses accordingly.
;
dirokay:
        setf      2,0,0               ;
        move      temp,@CONTROL+8,0   ;modify TMS340x0's PBH, PBV bits
        move      @CONTROL+8,temp,0   ;(I/O register load interlock)
        move      Sptr,SADDR          ;load adjusted source start address
        move      Dptr,DADDR          ;load adjusted dest'n start address
_overlap_blt:
        pixblt    L,L                 ;blit source to destination
        jr        finishup            ;
;
; Source and destination do NOT overlap.  Blit source to destination.
;
nooverlap:
        move      @CONTROL+10,temp,0  ;(I/O register load interlock)
_normal_blt:
        pixblt    L,L                 ;blit source to destination
        jr        finishup            ;
;
; This is one of the 12 ROPs that uses a brush, but no source (0x05,
; 0x0A, 0x0F, 0x50, 0x5A, 0x5F, 0xA0, 0xAA, 0xAF, 0xF0, 0xF5, and 0xFA).
; Convert 8-bit Microsoft ROP code to 4-bit TMS340x0 boolean PPOP code.
; The 8 ROP bits (d,c,d,c,b,a,b,a) get converted to (b,a,~d,~c).
;
usebrush:
        move      ROP,temp            ;copy 8-bit Microsoft ROP code
        not       temp                ;take 1s complement of 2 LSBs
        sll       8,temp              ;align LSBs with MSBs of ROP
        or        ROP,temp            ;merge 2 LSBs with NOT of 2 MSBs
        srl       6,temp              ;right justify 4-bit boolean PPOP
        not       temp                ;PPOP = 1s complement of 4 LSBs
        setf      4,0,0               ;
        zext      temp,0
        jrz       repl_ROP
        ori       1<<NO_VFILL,flags
repl_ROP:
        move      temp,@CONTROL+10,0  ;load 4 LSBs of PPOP (MSB is 0)
        setf      16,0,0              ;
;
; Determine whether brush is solid color or 8-by-8 fill pattern.
;
        movk      0Eh,B10             ;mask for 3 brush bits in flags
        and       flags,B10           ;brush flags = 0 if solid brush
        jrnz      patnbrush           ;jump if brush is 8x8 fill pattern
;
; Brush is solid color.  Set COLOR1 to foreground brush color.
;
        move      *B14(bb.FgBrush),COLOR1,1 ;get solid color
        btst      DCFFLAG,flags       ;is dest'n color or monochrome?
        jrnz      solidbrush          ;jump if dest'n is NOT monochrome

        movk      1,temp              ;destination is monochrome
        move      temp,@PSIZE,0       ;set pixel size = 1 bit
        srl       1,COLOR1            ;set carry = 1-bit pixel value
        subb      COLOR1,COLOR1       ;replicate 1-bit pixel 32 times

solidbrush:
        move      Dptr,DADDR          ;load dest'n pixmap address
        move      Dpitch,DPTCH        ;load dest'n pitch
_solid_brush:
        jruc      _solid_fill


;
; The brush is an 8-by-8 fill pattern.  Is the pattern color format
; (i.e., pixel size) the same as that of the destination pixmap?
;
patnbrush:
        cmpi      2,B10
        jrz       nullpatn            ;jump if hollow brush
        move      @_ppatnbuf,SADDR,1  ;source address = pattern pointer
        btst      DCFFLAG,flags       ;is dest'n color or monochrome?
        jrnz      coldest             ;jump if dest'n is not monochrome
        btst      BR2FLAG,flags       ;is pattern also monochrome?
        jrnz      nullpatn            ;jump if pattern color & dest mono

        movk      1,temp              ;destination is monochrome
        move      temp,@PSIZE,0       ;set pixel size = 1 bit
coldest:
        move      *B14(bb.DstX),B10,1 ;load dest'n (x,y) coordinates
;
; Is source color format (pixel size) same as that of destination?
;
        btst      DCFFLAG,flags       ;is dest'n color or monochrome?
        jrz       mono2monoexpand      ;TMP (JGL)
;        jrz       sizesame            ;jump if source, dest'n both mono
        btst      BR2FLAG,flags       ;is source monochrome or color?
        jrnz      sizesame            ;jump if source, dest'n both color
;
; Pattern is monochrome and dest'n is color.  Expand pattern to color.
;
mono2monoexpand:
        move      *B14(bb.BgColor),COLOR1,1 ;expand 0s to background
        move      *B14(bb.FgColor),COLOR0,1 ;expand 1s to foreground
        btst      BR0FLAG,flags       ;is pattern monochrome or hatched?
        jrz       gotcolor1           ;jump if monochrome (not hatched)

        move      *B14(bb.FgBrush),COLOR1,1 ;expand 1s to foreground
        move      *B14(bb.BgBrush),COLOR0,1 
gotcolor1:
        move      Dptr,DADDR          ;load dest'n pixmap address
        move      Dpitch,DPTCH        ;load dest'n pitch

_mono_pattern:
        move      @_lmpfill,temp,1
        call      temp                ;expand monochrome pattern to color
nullpatn:
        jr        finishup            ;
;
; Pattern and dest'n color formats are the same.  Blit pattern to dest'n.
;
sizesame:
        move      Dptr,DADDR          ;load dest'n pixmap address
        move      Dpitch,DPTCH        ;load dest'n pitch
        clr       B14
        btst      NO_VFILL,flags
        jrz       _color_pattern 
        movk      1,B14
_color_pattern:
        move      @_lcpfill,temp,1
        call      temp                ;fill dest'n with color pattern
        jr        finishup            ;

_xlatecopy:
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        sll       log2ps,width        ;row width in bits = XEXT*psize
        move      *pkt(bb.Scans),nrows,0 ;default no. of rows in "band"
        btst      SNONFLAG,flags
        jrnz      _mem2screen

_screen2mem:
        movi      _ixlate,pxlate
        jruc      _fast_xlate         ;special case of ixlate

_mem2screen:
        movi      _xlate,pxlate

_fast_xlate:
        sub       width,Dpitch
        sub       width,Spitch

        move      width,npixels       ;copy width of row in bits
        srl       3,npixels           ;convert width from bits to pixels
        move      nrows,rowcount      ;number of rows in dest'n pixmap
        setf      8,0,0               ;set up for byte moves
x2s_row:
        move      npixels,count       ;count = no. of pixels per row
x2s_pix:
        move      *Sptr+,temp,0       ;get next 8-bit source pixel
        sll       3,temp              ;convert to byte offset
        add       pxlate,temp         ;add base address of xlate table
        move      *temp+,*Dptr+,0     ;copy translated byte to dest.
        dsj       count,x2s_pix       ;more pixels in this row?

        add       Spitch,Sptr         ;point to next "from" row
        add       Dpitch,Dptr         ;point to next "to" row
        dsj       rowcount,x2s_row    ;loop thru each row of dest'n
x2s_done:
        jr        finishup1           ;

;
; Jump here if the ROP is not to be treated as a special case.  It will
; instead be handled (more slowly) by the generic 3-operand bitblt code.
;
notspecial:
        cmpi       0C0h,ROP
        jrz        CompositeBlt
        cmpi       0FBh,ROP
        jrz        CompositeBlt
        jruc       NScontinue

 .globl _NSbreak
_NSbreak:
CompositeBlt:
        btst       COMPBLT,flags
        jrz        first_blt
        move       *pkt(bb.Rop+16),ROP,0
first_blt:
        cmpi       0C0h,ROP
        jrz        MERGECOPY
        cmpi       0FBh,ROP
        jrz        PATPAINT
        clr        DYDX
        jruc       finishup

MERGECOPY:
        btst       COMPBLT,flags
        jrnz       MC2ndBlt
        movi       0CCh,ROP
        ori        1<<COMPBLT,flags
        jruc       special
MC2ndBlt:
        movi       0A0h,ROP                 ;ROP = DPa
        andni      1<<COMPBLT,flags
        jruc       special

PATPAINT:
        btst       COMPBLT,flags
        jrnz       PP2ndBlt                 
        movi       0BBh,ROP                 ;ROP = DSno
        ori        1<<COMPBLT,flags
        jruc       special
PP2ndBlt:
        movi       0FAh,ROP                 ;ROP = DPo
        andni      1<<COMPBLT,flags
        jruc       special


NScontinue:

;---------------------------[ ADJUST PATTERN ]---------------------------
;
; If necessary, adjust pattern array pixel size to match that of the
; destination pixmap.
;
; If the ROP uses a pattern (brush) and the pattern and destination color
; formats differ, the pattern must be converted to the destination's
; color format.  If the pattern is monochrome (1 bit/pixel) and the
; destination is the OEM display pixel size, the pattern
; must be expanded to the pixel size.  If, on the other hand, the pattern
; is the OEM display pixel size and the destination is monochrome, the
; pattern must be collapsed to a monochrome bitmap:
;
;    if an actual 8x8 pattern is used
;        if pattern pixel size != destination pixel size
;            if pattern pixel size is monochrome
;                expand monochrome pattern to destination pixel size
;            else
;                collapse pattern pixels to monochrome
;        else
;            if a solid pattern is used
;                load the solid pattern color into the pattern registers
;
;------------------------------------------------------------------------
        move      @PSIZE,psize,0      ;get OEM display pixel size (bits)
        move      Pptr,Pptr           ;test for pattern pointer = NULL
        jrz       _no_pattern         ;jump if ptr = NULL (no pat adjust)

        btst      BR2FLAG,flags       ;is brush a color 8x8 pattern?
        jrnz      pshrink             ;if so, jump (shrink pattern?)
        btst      BR1FLAG,flags       ;is brush a mono 8x8 pattern?
        jrz       saveflags           ;if not, jump
; Brush is monochrome 8x8 pattern.  Is dest'n also monochrome?
        btst      DCFFLAG,flags       ;test destination color format flag
        jrz       saveflags           ;jump if pattern, dest'n pixels same
;
; Need to expand brush (8x8 pattern) from monochrome to OEM pixel size.
;
_expand_pattern:
        move      *B14(bb.BgColor),COLOR1,1 ;expand 0s to background
        move      *B14(bb.FgColor),COLOR0,1 ;expand 1s to foreground
        btst      BR0FLAG,flags       ;is brush a "hatch" pattern?
        jrz       nothatch            ;if not, jump

        move      *B14(bb.FgBrush),COLOR1,1 ;expand 1s to foreground
        move      *B14(bb.BgBrush),COLOR0,1 
        subk      1<<BR0FLAG,flags    ;turn off "hatch" flag
nothatch:
        move      Pptr,SADDR          ;copy pointer to current brush
        movi      _Pbuf,Pptr          ;point to brush expansion buffer
        move      Pptr,DADDR          ;copy pointer to buffer
        movi      [1,64],DYDX         ;treat 8x8 patn as row of 64 pixels
        pixblt    B,L                 ;expand pattern to color pixmap
        move      Pptr,@_Pptr,1       ;update pattern base address
        addk      (1<<BR2FLAG)-(1<<BR1FLAG),flags ;pattern is now color
        jr        saveflags           ;color pattern is ready for use

; Brush is color 8x8 pattern.  Is dest'n also color?
pshrink:
        btst      DCFFLAG,flags       ;test destination color format flag
        jrnz      saveflags           ;jump if pattern, dest'n pixels same
;
; Need to collapse brush (8x8 pattern) from OEM pixel size to monochrome.
;
_shrink_pattern:
        movk      01Fh,temp           ;load 5-bit field size mask
        and       psize,temp          ;just in case pixel size is 32
        exgf      temp,0              ;field 0 = color pixel size
        move      *pkt(bb.FgBrush),temp2,1 ;brush foreground color
        sll       3+3,ptr1            ;length of 8x8 color pattern
        add       Pptr,ptr1           ;point to end of color pattern
        movi      _Pbuf+64,PADDR      ;point to end of 8x8-bit buffer
        movk      2,count             ;initialize outer loop counter
pouter:
        movk      1,P                 ;set terminate bit in accumulator
pinner:
        move      *-ptr1,temp,0       ;get next odd pixel
        sub       temp2,temp          ;compare pixel to FgBrush value
        neg       temp                ;clear carry if pixel = FgBrush
        addc      P,P                 ;shift carry into accumulator
        move      *-ptr1,temp,0       ;get next even pixel
        sub       temp2,temp          ;compare pixel to FgBrush value
        neg       temp                ;clear carry if pixel = FgBrush
        addc      P,P                 ;shift carry into accumulator
        jrnc      pinner              ;loop until 32-bit accum. full

        not       P                   ;flip all 32 carry bits
        move      P,*-PADDR,1         ;copy next 32 bits of mono brush
        dsjs      count,pouter        ;loop until all 64 bits finished

        move      PADDR,@_Pptr,1      ;update pattern base address
        subk      (1<<BR2FLAG)-(1<<BR1FLAG),flags ;brush is monochrome
        setf      16,0,0              ;
saveflags:
        move      flags,*B14(bb.Flags),0 ;save flags for next "band"
        jr        check_banding
_no_pattern:
        nop

;----------------------[ BANDING OF LARGE PIXMAPS ]----------------------
;
; If necessary, cut source and destination pixmaps into horizontal bands.
; Banding is necessary if the source or destination pixmap is too large
; to fit into one of the offscreen buffers allocated for the bitblt
; function.  Banding is performed by the host-resident portion of the
; bitblt function if either the source or destination pixmap lies in an
; offscreen buffer.  (The host blits the first band by calling BBstart;
; subsequent bands are blitted by calling BBcont.)  The TMS340-resident
; code below bands the bitblt if neither the source nor destination is
; offscreen.  Banding may be performed either by the host or by the
; TMS340 processor, but never by both.
;
;    if source pixmap is not offscreen && dest'n pixmap is not offscreen
;        (1) Determine minimum number of 16-bit words to contain a row of
;            either the destination or source pixmaps, whichever is
;            greater.
;        (2) Determine the maximum number of rows that will fit in the
;            allocated offscreen buffer area.
;        (3) If either the source or destination pixmap is too large to
;            fit into the offscreen buffer,
;            (a) cut pixmap into horizontal bands small enough to fit
;            (b) repeat bitblt routine for each band
;
;------------------------------------------------------------------------
check_banding:
        move      *pkt(bb.Scans),nrows,0 ;default no. of rows in "band"
        btst      DNONFLAG,flags      ;is destination pixmap offscreen?
        jrnz      okayband            ;if so, jump (banding unnecessary)
        btst      SRCFLAG,flags       ;is source pixmap null (undefined)?
        jrz       _needband           ;if so, jump (banding necessary)
        btst      SNONFLAG,flags      ;is source pixmap offscreen?
        jrnz      okayband            ;if so, jump (banding unnecessary)
_needband:
;
; Neither the source nor destination pixmap lies in an offscreen buffer.
; Banding is required if either is too large to fit into the appropriate
; offscreen buffer.
;
; When an onscreen destination pixmap is copied into an offscreen buffer,
; its alignment relative to the 8x8 fill pattern, if one is specified,
; must be maintained.  Each band of the onscreen destination pixmap is
; copied to the offscreen buffer, _Dbuf, so that each row begins on the
; same bit number within the starting word as in the original onscreen
; pixmap.  The variable nrows will contain the number of rows to be
; blitted in the current band.
;
;     if (destination is monochrome) {
;         width = XEXT
;         dx = DSTX & 0xF
;         sx = SRCX & 0xF
;     } else {
;         width = XEXT*psize
;         dx = (DSTX*psize) & 0xF
;         sx = (SRCX*psize) & 0xF
;     }
;     xoffset = max(dx, sx)
;     wprow = (xoffset + width + 15)/16  /* words per row */
;     wpbuf = (buf1 - buf0)/16           /* words per buffer */
;     rpbuf = wpbuf/wprow                /* rows per buffer */
;     if rpbuf < nrows {                 /* banding necessary? */
;         set banding flag               /* need banding */
;         nrows = rpbuf                  /* limit rows per blit */
;     {
;
        move      *pkt(bb.DstX),temp,0 ;get dest'n start x coordinate
        clr       temp2               ;default source offset = 0
        btst      SRCFLAG,flags       ;does source pixmap exist?
        jrz       nullsrc             ;if not, jump (source is null)

        move      *pkt(bb.SrcX),temp2,0 ;get source start x coordinate
nullsrc:
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        btst      DCFFLAG,flags       ;is dest'n monochrome or color?
        jrz       okaywidth           ;jump if dest'n is monochrome

        sll       log2ps,width        ;width = XEXT*psize
        sll       log2ps,temp         ;dx = DSTX*psize
        sll       log2ps,temp2        ;sx = SRCX*psize
okaywidth:
;
; Set xoffset to the bit offset (range 0-15) of the first pixel in the
; first word of the source or dest'n, whichever has the largest offset.
;
        movk      0Fh,temp3           ;load subword address mask
        and       temp3,temp2         ;xoffset = (sx & 0xF)
        and       temp3,temp          ;dx &= 0xF
        cmp       temp,temp2          ;dx > xoffset ?
        jrle      sxledx              ;jump if dx <= sx

        move      temp,temp2          ;xoffset = dx  (because dx > sx)
sxledx:
;
; Is offscreen buffer big enough to hold all nrows of pixmap at once?
;
        add       width,temp2         ;add row width in bits to offset
        addk      15,temp2            ;round up to next word boundary
        srl       4,temp2             ;truncate to no. of words per row
        move      @_ossize,temp,1     ;get size in bytes of both buffers
        srl       2,temp              ;get size in words of each buffer
        divu      temp2,temp          ;rpbuf = no. of rows in buffer
        cmp       nrows,temp          ;will at least nrows fit in buffer?
        jrnn      okayband            ;if so, jump (banding unnecessary)
;
; Need to partition pixmap into two or more horizontal bands.  Set nrows
; to the number of rows to be transferred during the initial blit.
;
        move      nrows,rowcount      ;save full height of bitblt region
        move      temp,nrows          ;update no. of rows in band
        ori       1<<BANDFLAG,flags   ;remember to blit additional bands
        btst      CONTFLAG,flags      ;has BBPACKET already been saved?
        jrnz      issaved             ;jump if BBPACKET already saved
; Save bitblt packet information for later call to _BBcont routine.
        ori       1<<CONTFLAG,flags   ;
        move      pkt,ptr1            ;point to packet on stack
        movi      _bbpktbuf,pkt       ;point to static buffer
        move      pkt,ptr2            ;copy pointer to buffer
        movk      bb.sizeof/16,count  ;no. of words in packet
saveloop:
        move      *ptr1+,*ptr2+,0     ;copy next word of packet
        dsj       count,saveloop      ;entire packet saved?
issaved:
;
; Check whether source and destination pixmaps overlap on screen.  If the
; source and destination pixmaps both lie onscreen, they may overlap in
; such a way that the order in which the bands are blitted must be
; altered to prevent the portion of the source covered by the destination
; from being overwritten before it has been blitted to the destination.
; Bands are by default blitted in top-to-bottom order, but the order can
; be changed to bottom-to-top if necessary.
;
        move      *pkt(bb.DstX),temp,1 ;get (DSTX, DSTY)
        move      *pkt(bb.SrcX),temp2,1 ;get (SRCX, SRCY)
        subxy     temp2,temp          ;(DSTX-SRCX, DSTY-SRCY)
        jryn      okayband            ;jump if DSTY < SRCY
        move      *pkt(bb.Xext),temp2,0 ;get XEXT (pixels/row)
        dec       temp2               ;XEXT - 1
        subxy     temp,temp2          ;(SRCX+XEXT-1-DSTX, SRCY-DSTY)
        jrxn      okayband            ;jump if SRCX + XEXT <= DSTX
        addxy     temp,temp2          ;restore XEXT - 1
        addxy     temp,temp2          ;(DSTX+XEXT-1-SRCX, DSTY-SRCY)
        jrxn      okayband            ;jump if DSTX + XEXT <= SRCX
        sra       16,temp             ;right justify DSTY - SRCY
        move      rowcount,temp2      ;scans = bitblt region full height
        sub       temp2,temp          ;DSTY - SRCY - scans
        jrgt      okayband            ;jump if DSTY > SRCY + scans
; The source and destination pixmaps overlap in a way that may cause
; problems.  Avoid difficulties by blitting bottommost "band" first.
         sub      nrows,temp2         ;y distance nrows from bottom
         sll      16,temp2            ;move into y half of register
         cvxyl    temp2,temp          ;convert (0,y) to linear address
         move     OFFSET,temp2        ;get linear address at (0,0)
         sub      temp2,temp          ;get y*pitch
         add      temp,Sptr           ;adjust source pointer
         add      temp,Dptr           ;adjust dest'n pointer
         ori      1<<OVLPFLAG,flags   ;remember that pixmaps overlap
okayband:
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        sll       log2ps,width        ;row width in bits = XEXT*psize

        jruc      okayxlate
;        move      @_winxlate,temp,0   ;get MS Windows translate flag
;        jrz       okayxlate           ;jump if translation not enabled
;        move      *pkt(bb.Rop+16),temp,0
;        btst      SNONFLAG,flags
;        jrnz      offsrc
;        btst      DNONFLAG,flags
;        jrnz      _screen2mem
;_scrn2scrn:
;        jruc      okayxlate
;        cmpi      0CCh,temp
;        jrz       special             ;no translate if REPLACE 
;        ori       (1<<IXLATE_SRC)|(1<<IXLATE_DST)|(1<<XLATE_RES)|(1<<SNONFLAG)|(1<<DNONFLAG),flags
;        jruc      check_translate
;
;_screen2mem:
;        movi      _ixlate,pxlate
;        cmpi      0CCh,temp
;        jrz       _fast_xlate         ;special case of ixlate
;        jruc      okayxlate
;        ori       (1<<IXLATE_SRC)|(1<<SNONFLAG),flags
;        jruc      check_translate
;
;offsrc:
;        btst      DNONFLAG,flags
;        jrnz      okayxlate           ;no translation if memory to memory
;_mem2screen:
;        movi      _xlate,pxlate
;        cmpi      0CCh,temp
;        jrz       _fast_xlate         ;special case of ixlate
;        jruc      okayxlate
;        ori       (1<<IXLATE_DST)|(1<<XLATE_RES)|(1<<DNONFLAG),flags
;        jruc      check_translate
;
;check_translate:
;-----------------------[ TRANSLATE DESTINATION ]------------------------
;
; If necessary, translate dest'n pixels through MS Windows's xlate[256]
; array.  This can occur only if (1) the dest'n pixmap is on the screen,
; (2) the dest'n pixel size is 8 bits, and (3) the winxlate flag = 1.
;
;    if winxlate flag is set && dest'n is onscreen
;        translate dest'n thru xlate table to offscreen buffer
;        update dest'n pointer Dptr and dest'n pitch Dpitch
;
;------------------------------------------------------------------------
        btst      IXLATE_DST,flags    ;inverse translate destination?
        jrnz      okaydx              ;if so, jump (no translation)
;
; The dest'n pixmap needs to be translated from its onscreen location
; to an offscreen buffer.  Calculate buffer start address and pitch.
;
_translate_dest:
        move      Dpitch,Drowinc      ;copy destination pitch
        sub       width,Drowinc       ;address increment between rows

        move      @_ossize,temp2,1    ;get size in bytes of both buffers
        srl       2,temp2             ;get size in words of 1st buffer
        sll       4,temp2             ;get size in bits of 1st buffer
        move      @_posbuf,Bptr,1     ;get address of offscreen buffer
        add       temp2,Bptr          ;point to start of 2nd buffer

        move      *pkt(bb.DstX),Browinc,0 ;get starting x coord.
        sll       3,Browinc           ;multiply x by pixel size (8 bits)
        movk      0Fh,temp            ;load subword address mask
        and       temp,Browinc        ;bit offset = DSTX*8 & 0xF
        add       Browinc,Bptr        ;point to first byte in 2nd buffer

        add       width,Browinc       ;add row width in bits
        addk      15,Browinc          ;round up to next word boundary
        andn      temp,Browinc        ;buffer pitch (multiple of 16)
        sub       width,Browinc       ;address increment between rows

        move      Bptr,ptr1           ;make copy of pointer to buffer
        move      width,npixels       ;copy width of row in bits
        srl       3,npixels           ;convert width from bits to pixels
        move      nrows,rowcount      ;number of rows in dest'n pixmap
        setf      8,0,0               ;set up for byte moves
dxlate2:
        move      npixels,count       ;count = no. of pixels per row
dxlate:
        move      *Dptr+,temp,0       ;get next 8-bit dest'n pixel
        sll       3,temp              ;convert to byte offset
        add       pxlate,temp         ;add base address of xlate table
        move      *temp+,*ptr1+,0     ;copy translated byte to buffer
        dsj       count,dxlate        ;more pixels in this row?

        add       Drowinc,Dptr        ;point to next "from" row
        add       Browinc,ptr1        ;point to next "to" row
        dsj       rowcount,dxlate2    ;loop thru each row of dest'n
; Buffer becomes new dest'n pixmap.  Copy buffer address and pitch.
        move      Bptr,Dptr           ;new dest'n address
        add       width,Browinc       ;calculate pitch of buffer
        move      Browinc,Dpitch      ;new dest'n pitch
; Set flags:  The new dest'n pixmap is offscreen.  Also remember that
; result must be inverse-translated back to screen following blit.
        setf      16,0,0              ;restore field size 0 to 16 bits
okaydx:

;--------------------------[ TRANSLATE SOURCE ]--------------------------
;
; If necessary, translate source pixels through MS Windows's xlate[256]
; array.  This can occur only if (1) the source pixmap is on the screen,
; (2) the source pixel size is 8 bits, and (3) the winxlate flag = 1.
; (The winxlate flag is already known to be set.  See above.)
;
;    if winxlate flag is set && source is onscreen
;        translate source thru xlate table to offscreen buffer
;        update source pointer Sptr and source pitch Spitch
;
;------------------------------------------------------------------------
        movi      _xlate,pxlate       ;get base address of xlate table
        btst      XLATE_SRC,flags     ;xlate source?
        jrnz      _translate_src
        movi      _ixlate,pxlate      ;get base address of ixlate table
        btst      IXLATE_SRC,flags    ;ixlate source?
        jrz       okayxlate
;
; The source pixmap needs to be translated from its onscreen location
; to an offscreen buffer.  Calculate buffer start address and pitch.
;
_translate_src:
        move      Spitch,Srowinc      ;copy source pitch
        sub       width,Srowinc       ;address increment between rows
        move      *pkt(bb.SrcX),Browinc,0 ;get starting x coord.
        sll       3,Browinc           ;multiply x by pixel size (8 bits)
        movk      0Fh,temp            ;load subword address mask
        and       temp,Browinc        ;bit offset = SRCX*8 & 0xF
        move      @_posbuf,Bptr,1     ;get address of offscreen buffer
        add       Browinc,Bptr        ;point to first byte in buffer

        add       width,Browinc       ;add row width in bits
        addk      15,Browinc          ;round up to next word boundary
        andn      temp,Browinc        ;buffer pitch (multiple of 16)
        sub       width,Browinc       ;address increment between rows

        move      Bptr,ptr1           ;make copy of pointer to buffer
        move      width,npixels       ;copy width of row in bits
        srl       3,npixels           ;convert width from bits to pixels
        move      nrows,rowcount      ;number of rows in source pixmap
        setf      8,0,0               ;set up for byte moves
sxlate2:
        move      npixels,count       ;count = no. of pixels per row
sxlate:
        move      *Sptr+,temp,0       ;get next 8-bit source pixel
        sll       3,temp              ;convert to byte offset
        add       pxlate,temp         ;add base address of xlate table
        move      *temp+,*ptr1+,0     ;copy translated byte to buffer
        dsj       count,sxlate        ;more pixels in this row?

        add       Srowinc,Sptr        ;point to next "from" row
        add       Browinc,ptr1        ;point to next "to" row
        dsj       rowcount,sxlate2    ;loop thru each row of source
; Buffer becomes new source pixmap.  Copy buffer address and pitch.
        move      Bptr,Sptr           ;new source address
        add       width,Browinc       ;calculate pitch of buffer
        move      Browinc,Spitch      ;new source pitch
; Set flag:  The new source pixmap is offscreen.
        setf      16,0,0              ;restore field size 0 to 16 bits
okayxlate:

;---------------------------[ ADJUST SOURCE ]---------------------------
;
; If necessary, adjust the source pixel size to match that of the
; destination pixmap.
;
;    if source pixmap is present
;        if source pixel size != destination pixel size
;            if source pixel size is monochrome
;                expand source to destination pixel size
;            else
;                collapse source pixmap to monochrome
;
; A buffer area is always available to expand the source to the
; destination pixel size.  This buffer is the same size as the buffer
; allocated to contain the destination pixmap; hence, the buffer is
; always large enough to contain the entire expanded source pixmap.
; The adjusted pixmap is always positioned such that its starting
; displacement within the first word of the pixmap is given by
; (SRCX*psize)&0xF.  This is done to maintain uniform alignment with
; the destination pixmap.  This block destroys the contents of the
; DPTCH and OFFSET registers.
;
;-----------------------------------------------------------------------
        btst      SRCFLAG,flags       ;does source pixmap exist?
        jrz       okaysadj            ;jump if no source pixmap
;
; Source pixmap is present.  Are source and destination color formats
; (pixel sizes) the same?
;
        btst      SCFFLAG,flags       ;test source color format flag
        jrnz      sshrink             ;jump if source is OEM pixel size
sexpand:
        btst      DCFFLAG,flags       ;test dest'n color format flag
        jrz       okaysadj            ;jump if source, dest'n pixels same
;
; Need to expand source from monochrome to OEM pixel size.
;
_expand_source:
        move      pkt,B14             ;
        move      *B14(bb.FgColor),COLOR0,1 ;get foreground color
        move      *B14(bb.BgColor),COLOR1,1 ;get background color
        move      *pkt(bb.SrcX),Bpitch,0 ;get starting x coord.
        sll       log2ps,Bpitch       ;convert x coord. to pixel offset
        movk      0Fh,temp            ;load subword address mask
        and       temp,Bpitch         ;get bit offset within 1st word
        move      @_posbuf,Bptr,1     ;get address of offscreen buffer
        add       Bpitch,Bptr         ;point to first pixel in buffer
        add       width,Bpitch        ;bit offset + row width in bits
        addk      15,Bpitch           ;round up to next word boundary
        andn      temp,Bpitch         ;buffer pitch (multiple of 16)

        move      Sptr,SADDR          ;source base address
        move      Spitch,SPTCH        ;pitch of source pixmap
        move      Bptr,DADDR          ;buffer base address
        move      Bpitch,DPTCH        ;pitch of buffer area

        move      nrows,temp          ;number of rows in pixmap (band)
        sll       16,temp             ;shift nrows into 16 MSBs
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        movx      width,temp          ;concatenate pixmap width, height
        move      temp,DYDX           ;width and height of pixmap
        sll       log2ps,width        ;width = XEXT*psize
        pixblt    B,L                 ;expand source bits to color pixels
        move      Bptr,Sptr           ;new source address = buffer address
        move      Bpitch,Spitch       ;new source pitch = buffer pitch
        ori       (1<<SNONFLAG),flags ;remember source is now offscreen
        jr        okaysadj            ;source pixmap is ready for use

sshrink:
        btst      DCFFLAG,flags       ;test dest'n color format flag
        jrnz      okaysadj            ;jump if source, dest'n pixels same
;
; Need to collapse color source pixmap to monochrome bitmap.  Compute
; source pixmap address increment from end of one row to start of next.
;
_shrink_source:
        move      Spitch,Srowinc      ;need to compute address change
        sub       width,Srowinc       ;end of one row to start of next
; Determine starting address and row increment of monochrome pixmap.
        move      *pkt(bb.SrcX),Browinc,0 ;get starting x coord.
        movk      0Fh,temp            ;load 4-bit subword address mask
        and       temp,Browinc        ;bit offset, 1st word in buffer

        move      Sptr,Bptr 
        btst      SNONFLAG,flags
        jrnz      ssrcset
        move      @_posbuf,Bptr,1     ;get offscreen buffer base address
        move      nrows,temp          ;calculate size of destination array
        mpys      Dpitch,temp         ;nrows * Dpitch
        add       temp,Bptr
        movk      0Fh,temp            ;load 4-bit subword address mask
ssrcset:
        add       Browinc,Bptr        ;point to starting bit in buffer
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        add       width,Browinc       ;bit offset + row width in bits
        addk      15,Browinc          ;round up to next word boundary
        andn      temp,Browinc        ;buffer pitch (multiple of 16)
        sub       width,Browinc       ;address increment between rows
; Collapse source pixmap to monochrome in 2 nested loops (rows, pixels).
        move      Bptr,ptr2           ;copy buffer bitmap pointer
        movk      01Fh,temp           ;load 5-bit field size mask
        and       psize,temp          ;just in case pixel size is 32
        exgf      temp,1              ;field 1 = color pixel size
        move      *pkt(bb.BgColor),temp2,1 ;get background color
        setf      1,0,0               ;monochrome pixel size = 1
        move      nrows,rowcount      ;number of rows in pixmap (band)

sconv2:
        move      width,count         ;number of pixels in source row
sconv1:
        move      *Sptr+,temp,1       ;get next color pixel in source
        xor       temp2,temp          ;pixel equals background color?
        dec       temp                ;set carry if pixel == BgColor
        subb      temp,temp           ;stick carry bit back in register
        move      temp,*ptr2+,0       ;write 1 if pixel == BgColor
        dsj       count,sconv1        ;loop thru each pixel in source

        add       Srowinc,Sptr        ;point to next source row
        add       Browinc,ptr2        ;point to next buffer row
        dsj       rowcount,sconv2     ;loop thru each row of source
; Source pixmap is collapsed in buffer.  Update source pointer, pitch.
        move      Bptr,Sptr           ;new source address
        add       width,Bpitch        ;calculate offscreen buffer pitch
        move      Browinc,Spitch      ;new source pitch
; Source has been collapsed.  Restore psize and field size 1.
        ori       (1<<SNONFLAG),flags ;remember source is now offscreen
        setf      32,0,1              ;restore field size 1
        setf      16,0,0              ;restore default field size 0
okaysadj:

;------------------------[ OVERLAPPING PIXMAPS ]-------------------------
;
; If both the source and the destination pixmaps are on the screen, they
; may overlap.  Bitblt direction is always top-to-bottom in the outer
; loop, and left-to-right in the inner loop.  If the onscreen destination
; will overwrite some portion of the onscreen source before it has been
; copied to the destination, need to copy source pixmap to an offscreen
; buffer to prevent this from happening.
;
;     if (source and dest'n pixmaps are both onscreen)
;         if ((DSTX > SRCX && SRCX + XEXT > DSTX)
;                              || (DSTY > SRCY && SRCY + nrows > DSTY)) {
;             copy onscreen source pixmap to offscreen buffer;
;             the offscreen buffer becomes the new source pixmap;
;         }
;
;------------------------------------------------------------------------
        btst      DNONFLAG,flags      ;is dest'n pixmap offscreen?
        jrnz      okayovlp            ;jump if dest'n is offscreen
        btst      SNONFLAG,flags      ;is source pixmap offscreen?
        jrnz      okayovlp            ;jump if source is offscreen
;
;  Both source and destination pixmaps lie onscreen and might overlap.
;
        move      *pkt(bb.DstX),temp,1 ;get (DSTX, DSTY)
        move      *pkt(bb.SrcX),temp2,1 ;get (SRCX, SRCY)
        subxy     temp2,temp          ;(DSTX-SRCX, DSTY-SRCY)
        jryn      okayovlp            ;jump if DSTY < SRCY
        move      *pkt(bb.Xext),temp2,0 ;get XEXT (pixels/row)
        dec       temp2               ;XEXT - 1
        subxy     temp,temp2          ;(SRCX+XEXT-1-DSTX, SRCY-DSTY)
        jrxn      okayovlp            ;jump if SRCX + XEXT <= DSTX
        addxy     temp,temp2          ;restore XEXT - 1
        addxy     temp,temp2          ;(DSTX+XEXT-1-SRCX, DSTY-SRCY)
        jrxn      okayovlp            ;jump if DSTX + XEXT <= SRCX
        sra       16,temp             ;right justify DSTY - SRCY
        sub       nrows,temp          ;DSTY - SRCY - nrows
        jrgt      okayovlp            ;jump if DSTY > SRCY + nrows
;
; The source and destination pixmaps overlap in a way that may cause
; problems.  Avoid difficulties by copying source to offscreen buffer.
;
_screen_overlap:
        move      Sptr,SADDR          ;load SADDR for blit
        move      Spitch,SPTCH        ;load SPTCH for blit

        move      *pkt(bb.Xext),Spitch,0 ;get XEXT = blit width
        sll       16,Spitch           ;shift XEXT to y half of reg.
        movx      nrows,Spitch        ;copy nrows = blit height
        rl        16,Spitch           ;concatenate (XEXT, nrows)
        move      Spitch,DYDX         ;load DYDX for blit

        move      *pkt(bb.SrcX),Sptr,0 ;get SRCX
        sll       log2ps,Sptr         ;SRCX*psize
        movk      0Fh,temp            ;load subword address mask
        and       temp,Sptr           ;bit offset within 1st word
        zext      Spitch,0            ;isolate XEXT
        sll       log2ps,Spitch       ;row width in bits = XEXT*psize
        add       Sptr,Spitch         ;bit offset + width in bits
        addk      15,Spitch           ;round up to next word boundary
        andn      temp,Spitch         ;calculate pitch of buffer
        move      Spitch,DPTCH        ;load DPTCH for blit
        and       temp,Sptr           ;bit offset in 1st word in blit
        move      @_posbuf,temp,1     ;point to offscreen buffer
        add       temp,Sptr           ;address of 1st pixel in buffer

        move      Sptr,DADDR          ;load DADDR for blit
        pixblt    L,L                 ;move source from screen to buf0
        ori       (1<<SNONFLAG),flags ;remember source is now offscreen
okayovlp:

;----------------------[ BLIT LOOP INITIALIZATION ]----------------------
;
; At this point, the source and pattern are converted to the same color
; format (pixel size) as the destination.  Still need to initialize
; several parameters before entering the main bitblt loop:
;     (1) psize, the pixel size of the destination pixmap.  Legal values
;         are 1, 4, 8, 16, and 32 bits.
;     (2) log2ps, the log to the base 2 of the pixel size, psize, of the
;         destination pixmap.  To effectively multiply a parameter x by
;         psize, shift x left by log2ps bits.
;     (3) width, the number of pixels per row of the pixmap times the
;         destination pixel size.
;     (4) nloops, the number of words per row, not counting the first
;         and last words of each row.
;     (5) Salign, the number of bits to shift the source to the left to
;         align it with the destination.
;     (6) a flag to indicate whether to fetch an additional source word
;         at the beginning of each new row of bitblt.
;     (7) clipmask, the concatenated 16-bit clipping masks used on the
;         first and last words of each row.
;     (8) Brush (8x8 pattern) alignment parameters:  Pptr (pointer to
;         starting pixel in pattern), Ppitch (length of row of pattern in
;         bits), Plength (length of entire pattern in bits), and Pend
;         (address at end of pattern).
;     (9) ROP, the jump address of the appropriate raster op routine.
;    (10) xormask, the mask with which the result of the raster op is
;         XORed before being written back to the destination.  If the
;         original ROP < 128, xormask = all 0s.  If the original ROP >
;         127, xormask = all 1s and ROP is replaced by ROP' = 255 - ROP.
;
;------------------------------------------------------------------------
        movk      0Fh,temp3           ;load 4-bit subword address mask
;
; Get dest'n pixel size, row width, and src/dst starting bit offsets.
;
        btst      DCFFLAG,flags       ;is destination monochrome?
        jrnz      dcolor              ;jump if dest'n is OEM pixel size

        movk      1,psize             ;pixel size = 1 bit
        clr       log2ps              ;log2(pixel size) = 0
dcolor:
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        sll       log2ps,width        ;multiply by dest'n pixel size
        move      *pkt(bb.DstX),temp,0 ;get dest'n starting x
        sll       log2ps,temp         ;DSTX*psize
        and       temp3,temp          ;get dest'n bit offset in word
        move      *pkt(bb.SrcX),temp2,0 ;get source starting x
        sll       log2ps,temp2        ;SRCX*psize
        and       temp3,temp2         ;get source bit offset in word
;
; Calculate number of iterations, nloops, of main bitblit loop
; required to transfer one row of destination pixmap.  The row begins
; with a word transfer that may require clipping to the left edge of
; the pixmap.  The row ends with a word transfer that may require
; clipping to the right edge of the pixmap.  The nloops parameter
; specifies the number of words in the row in addition to the starting
; and ending words.  If the row is contained in only two words (the
; starting and ending words), nloops is specified as 0.  If the row
; begins and ends in the same word, nloops is -1.
;
;    if (destination is monochrome)
;        xoffset = DSTX & 0xF
;    else
;        xoffset = (DSTX*psize) & 0xF
;    nloops = (xoffset + width + 15)/16 - 2
;
        move      width,nloops        ;get dest'n width in bits
        add       temp,nloops         ;add dest'n starting bit offset
        addk      15,nloops           ;round up to next word boundary
        srl       4,nloops            ;no. of words containing dest'n row
        subk      2,nloops            ;don't count start and end words
;
; Determine how to far to shift source pixels to align them to
; destination pixels.  This is a function of the destination and source
; initial x coordinates, DSTX and SRCX, and also whether the pixmaps
; are both monochrome (1 bit/pixel) or color (psize bits/pixel).  Also
; determine whether to prefetch an extra source word at the start of each
; row of the pixmap.
;
;     if (destination is monochrome)
;         Salign = (DSTX & 0xF) - (SRCX & 0xF)
;     else                               /* destination is color)
;         Salign = ((DSTX*psize) & 0xF) - ((SRCX*psize) & 0xF)
;     if (Salign < 0) {
;         Salign &= 0xF
;         flags |= (1 << SPFFLAG)    /* set source prefetch word */
;     }
;
        move      temp,Salign         ;copy dest'n bit offset
        move      temp2,Btemp         ;copy source bit offset
        sub       Btemp,Salign        ;(dst bit offset) - (src bit offset)
        jrnn      okaysal             ;jump if alignment >= 0
; Make negative source alignment positive.  Remember to prefetch an
; additional source word at start of each new row of bitblt.
        addk      16,Salign           ;force Salign to be positive
        ori       1<<SPFFLAG,flags    ;remember to prefetch source word
okaysal:

;
; Construct masks for clipping left and right edges of destination pixmap
; to pixel boundaries within first and last words of each row of pixmap.
; Register temp already contains the starting bit offset (the number of
; the first bit in the first word) of the destination pixmap (see above).
; Also, temp3 contains the mask 0Fh.
;
        move      *pkt(bb.Xext),temp2,0 ;get XEXT (pixels/row)
        sll       log2ps,temp2        ;width in pixels = XEXT*psize
        movk      0Fh,temp3           ;
        movi      -1,Btemp            ;initial start clip mask = all 1s
        move      Btemp,clipmask      ;initial end clip mask = all 1s
; Set up start clip mask based on starting bit offset within row.
        and       temp3,temp          ;bit offset in word at left edge
        move      temp,count          ;get dest'n bit offset
        sll       count,Btemp         ;align mask to start of dest'n row
; Set up end clip mask based on ending bit offset within row.
        add       temp2,temp          ;add dest'n width in bits
        and       temp3,temp          ;bit offset in word at right edge
        move      temp,count          ;copy end bit offset
        srl       count,clipmask      ;align mask to end of dest'n row

        move      nloops,nloops       ;does row begin, end in same word?
        jrn       sameword            ;if so, jump

        movy      Btemp,clipmask      ;move all 1s into 16 MSBs
        rl        16,clipmask         ;keep end, start masks separate
sameword:
        and       Btemp,clipmask      ;merge start, end clip masks
;
; Calculate parameters for addressing the brush structure (8x8 pattern)
; given the pixel depth psize, the starting x displacement DSTX, and
; the starting y displacement DSTY.  Pointer Pptr initially contains the
; address of the first word in the pattern.  Align Pptr to the first word
; of the destination pixmap, assuming that the top left corner of the
; pattern is anchored at the x-y origin.  Set pointer Pend to the end of
; the pattern, set parameter Ppitch to the length in bits of each row of
; the pattern, and set parameter Plength to the pattern's length in bits.
;
;     Ppitch = 8*psize;
;     Plength = 8*8*psize;
;     Pend = Pptr + Plength;
;     rowdisp = (DSTY & 7)*8*psize;        /* offset of row in pattern */
;     worddisp = 16*(((DSTX & 7)*psize)/16);  /* offset of word in row */
;     Pptr += rowdisp + worddisp;
;
        btst      BR2FLAG,flags       ;is brush an 8x8 color pattern?
        jrnz      is8x8               ;if so, jump
        btst      BR1FLAG,flags       ;is brush 8x8 monochrome pattern?
        jrnz      is8x8               ;if so, jump
; Brush may be solid color.  If so, load foreground brush color.
        btst      BR0FLAG,flags       ;is brush a solid color?
        jrnz      okaypal             ;jump if brush is null

        move      pkt,COLOR1          ;
        move      *COLOR1(bb.FgBrush),COLOR1,1 ;solid brush color
        jr        okaypal             ;

; Brush is an 8x8 pattern.  Align with starting row of dest'n pixmap.
is8x8:
        ori       1<<PTNFLAG,flags    ;remember brush is 8x8 pattern
        move      @_Pptr,Pptr,1       ;get pointer to pattern
        jrz       done                ;if pointer is null, bail out!
        move      Pptr,Pend           ;copy pattern base address
        move      psize,PPTCH         ;copy dest'n pixel size
        sll       3,PPTCH             ;pattern pitch = 8*psize

        move      *pkt(bb.DstX),temp,1 ;get (DSTX, DSTY)
        movk      7,temp2             ;load mask for 3 LSBs of DSTX
        and       temp,temp2          ;DSTX & 7
        sll       log2ps,temp2        ;(DSTX & 7)*psize
        movk      0Fh,temp3           ;load subword address mask
        btst      BR2FLAG,flags       ;is pattern monochrome or color?
        jrnz      color8x8            ;jump if pattern is color

        srl       1,temp3             ;convert to subbyte address mask
color8x8:
        andn      temp3,temp2         ;discard subword address bits

        sll       16-3,temp           ;left justify 3 LSBs of DSTY
        srl       32-3,temp           ;right justify (DSTY & 7)*8
        sll       3,temp              ;(DSTY & 7)*8
        sll       log2ps,temp         ;rowdisp = (DSTY & 7)*8*psize
        add       temp,Pptr           ;Pptr += rowdisp (start of 1st row)
        move      Pptr,Prowend        ;copy pointer to start of row
        add       temp2,Pptr          ;Pptr += worddisp (1st word in row)

        move      PPTCH,Plength       ;copy pitch (row length in bits)
        add       Plength,Prowend     ;point to end of starting row
        sll       3,Plength           ;pattern length = 8*8*psize
        add       Plength,Pend        ;end of pattern = base + length
        move      PPTCH,Ppitch        ;copy pattern pitch to A file
okaypal:
;
; If ROP > 127, set ROP = 255 - ROP and remember to take 1s complement
; of result before copying it to the destination pixmap.  The 1s
; complement is taken by XORing the result with a mask of all 1s.
;
;     if ROP > 127
;         ROP = 255 - ROP
;         xormask = -1
;     else
;         xormask = 0
;
        movb      *pkt(bb.Rop+16),ROP ;get 8-bit ROP code
        move      ROP,temp            ;copy sign bit of ROP
        sra       31,temp             ;xormask = extended ROP sign bit
        xor       temp,ROP            ;if ROP > 127, set ROP = 255-ROP
        move      temp,xormask        ;save xormask for later
_ROP_check:
        sll       5,ROP               ;convert to long offset
        addi      ROPLUT,ROP          ;add ROP lookup table address
        move      *ROP,ROP,1          ;get address of ROP routine

;---------------------------[ ACTUAL BITBLT ]----------------------------
;
; Perform the actual bitblt operation.  The brush (pattern), source, and
; destination pixmaps have all been converted to a normalized format and
; they are ready to be merged according to the specified ROP (raster op).
;
;------------------------------------------------------------------------
        mmtm      SP,Dptr,nrows       ;save on stack for later
;
; Truncate source and dest'n start addresses to even word boundaries.
;
        movk      0Fh,temp            ;load 4-bit subword address mask
        andn      temp,Dptr           ;truncate dest'n ptr to word bound.
        andn      temp,Sptr           ;truncate source ptr to word bound.
;
; Until done, continue to blit the next row of the destination pixmap.
;
newrow:
        dec       nrows               ;more rows to blit?
        jrn       blitdone            ;jump if blit finished
; Update pointers into source and destination pixmaps.
        move      Sptr,SADDR          ;update source address
        add       Spitch,Sptr         ;point to next row of source
        move      Dptr,DADDR          ;update dest'n address
        add       Dpitch,Dptr         ;point to next row of dest'n
;
; Fetch next row (8 pixels) of pattern if necessary.
;
patncheck:
        btst      PTNFLAG,flags       ;does blit use pattern?
        jrz       startblit           ;jump if no pattern
;
; Point to next row of brush (8x8 fill pattern) array.
;
        move      Pptr,PADDR          ;copy pattern address
        move      *PADDR+,P,0         ;prefetch 1st word of new row
        move      Prowend,PRWEND      ;copy pointer to end of row
        add       Ppitch,Pptr         ;point to next row of pattern
        add       Ppitch,Prowend      ;point to end of new row
        cmp       Pend,Pptr           ;pointing past end of pattern?
        jrlt      okaypptr            ;jump if not past end

        sub       Plength,Pptr        ;point back to 1st row of pattern
        sub       Plength,Prowend     ;point to start of 1st row

okaypptr:
        btst      BR2FLAG,flags       ;is pattern monochrome or color?
        jrnz      startblit           ;jump if 8x8 pattern is color
; Replicate 8-bit row of monochrome pattern to 16 bits.
        move      P,Btemp             ;copy pattern row in 8 LSBs
        sll       24,Btemp            ;shift pattern row to 8 MSBs
        movy      Btemp,P             ;merge 2 copies of 8-bit row
        rl        8,P                 ;2 copies of row in 16 LSBs
        subk      8,PADDR             ;point to next row of pattern
;
; Blit start of new line of pixmap.
;
startblit:
; Determine whether an extra word of source is needed initially.
        clr       S 
        btst      SPFFLAG,flags       ;prefetch first source word?
        jrz       okayspf             ;jump if no source prefetch

        move      *SADDR+,S,0         ;perform source prefetch
        sll       Salign,S            ;
okayspf:
        srl       16,S                ;align source to dest'n
        move      *SADDR+,Btemp,0     ;get first word of source row
        sll       Salign,Btemp        ;align source to dest'n
        or        Btemp,S             ;merge with source prefetch word

        move      *DADDR,D,0          ;get first word of dest'n row
        move      ROP,BACK            ;copy address of ROP routine
        exgpc     BACK                ;jump to ROP; save return address

        xor       xormask,R           ;if ROP > 127, take 1s complement
; Clip result to starting edge of destination pixmap.
        and       clipmask,R          ;apply start clip mask to result
        andn      clipmask,D          ;preserve original pixels at edge
        or        D,R                 ;merge clipped result with original
        move      R,*DADDR+,0         ;write 1st word of dest'n row
; Initialize loop parameters.
        move      nloops,count        ;initialize loop count
        jrn       newrow              ;if count<0, this row is done
        jrz       endrow              ;if count=0, blit last word in row
;
; Each iteration below blits one full word of the pixmap.
;
        movi      backrow,BACK        ;load ROP's jump-back address
blitrow:
        move      *SADDR+,Btemp,0     ;get next 16 bits of source row
        sll       Salign,Btemp        ;align new source to dest'n
        srl       16,S                ;align old source to dest'n
        or        Btemp,S             ;merge 2 chunks of source
        move      *DADDR,D,0          ;get next word of dest'n row
        jump      ROP                 ;result R = ROP(Src, Dst, Pat)
backrow:
        xor       xormask,R           ;if ROP > 127, take 1s complement
        move      R,*DADDR+,0         ;update word of destination pixmap
        dsj       count,blitrow       ;
;
; Blit end of row of pixmap.
;
endrow:
        move      *SADDR+,Btemp,0     ;get last word of source row
        sll       Salign,Btemp        ;align new source to dest'n
        srl       16,S                ;align old source to dest'n
        or        Btemp,S             ;merge 2 chunks of source
        move      *DADDR,D,0          ;get last word of dest'n row

        move      ROP,BACK            ;copy address of ROP routine
        exgpc     BACK                ;jump to ROP; save return address

        xor       xormask,R           ;if ROP > 127, take 1s complement
; Clip result to ending edge of destination pixmap.
        rl        16,clipmask         ;align clip mask for left edge
        and       clipmask,R          ;apply end clip mask to result
        andn      clipmask,D          ;preserve original pixels at edge
        rl        16,clipmask         ;align clip mask for right edge
        or        D,R                 ;merge clipped result with original
        move      R,*DADDR,0          ;write end of dest'n row
        jr        newrow              ;do next row

;--------------------[ IXLATE (INVERSE TRANSLATION) ]--------------------
;
; If necessary, inverse-translate the result pixmap through the
; ixlate[256] lookup table.  This can occur only if (1) the originally
; specified destination pixmap is on the screen and (2) the dest'n pixel
; size is 8 bits.
;
;    if winxlate is set && original destination is onscreen
;        translate result pixmap to original onscreen destination
;
;------------------------------------------------------------------------
blitdone:
        mmfm      SP,Dptr,nrows       ;restore dest'n pointer, blt height
        move      SP,B14              ;
        mmfm      B14,DPTCH,OFFSET    ;restore screen pitch, base address

        btst      XLATE_RES,flags     ;need to translate result?
        jrz       finishup1           ;if no, jump
;
; The source needs to be inverse-translated from its offscreen result
; buffer to the original onscreen destination pixmap.
;
        move      *pkt(bb.Xext),width,0 ;get XEXT (pixels/row)
        sll       3,width             ;convert to row width in bits
        move      Dpitch,Drowinc      ;copy dest'n pitch
        sub       width,Drowinc       ;address increment between rows
        move      *pkt(bb.DstX),Rptr,1 ;get (DSTX, DSTY)
        cvxyl     Rptr,Rptr           ;address of onscreen dest'n
        move      DPTCH,Rrowinc       ;get pitch of screen
        sub       width,Rrowinc       ;address increment between rows

        movi      _xlate,pxlate       ;get base address of xlate table
        setf      8,0,0               ;set up for byte moves
        srl       3,width             ;get number of pixels per row
        move      nrows,count2        ;number of rows in source pixmap
ixlate2:
        move      width,count         ;count = no. of pixels per row
ixlate1:
        move      *Dptr+,temp,0       ;get next color pixel in result
        sll       3,temp              ;convert to byte offset
        add       pxlate,temp         ;add base address of ixlate table
        move      *temp+,*Rptr+,0     ;copy xlate byte to buffer
        dsj       count,ixlate1       ;loop thru each pixel in source

        add       Drowinc,Dptr        ;point to next source row
        add       Rrowinc,Rptr        ;point to next buffer row
        dsj       count2,ixlate2      ;loop thru each row of source

;------------------------[ SAVE CONTINUE STATE ]-------------------------
;
; Update and save the blit state if either (1) the current bitblt will be
; continued with a subsequent call to the _BBcont entry point or (2) the
; pixmaps specified in the current call must be banded to fit in the
; available offscreen buffers.
;
;------------------------------------------------------------------------
finishup:
        setf      16,0,0
        btst      COMPBLT,flags
        jrnz      CompositeBlt
        move      @_winpsize,@PSIZE,0 ;restore OEM pixel size
        move      DYDX,nrows          ;get nrows (= Scans)
        srl       16,nrows            ;
finishup1:
        movk      3,temp
        setf      9,0,0
        move      temp,@CONTROL+6,0   ;PPop,PBx=0;W=3
        setf      16,0,0              ;
        btst      CONTFLAG,flags      ;is blit to be continued?
        jrz       done                ;if not, jump (all done!)
; Update parameters in bitblt packet so blit can be continued.
        move      *pkt(bb.Yext),temp,0 ;
        sub       nrows,temp          ;Yext' = Yext - nrows
        move      temp,*pkt(bb.Yext),0 ;
        move      *pkt(bb.Scans),temp,0 ;
        sub       nrows,temp          ;Scans' = Scans - nrows
        move      temp,*pkt(bb.Scans),0 ;
        btst      OVLPFLAG,flags      ;are we banding from bottom?
        jrnz      okaycont            ;if so, jump (keep pointers same)

        move      *pkt(bb.DstY),temp,0 ;
        add       nrows,temp          ;DstY' = DstY - nrows
        move      temp,*pkt(bb.DstY),0 ;
        move      *pkt(bb.SrcY),temp,0 ;
        add       nrows,temp          ;SrcY' = SrcY - nrows
        move      temp,*pkt(bb.SrcY),0 ;
okaycont:
        btst      BANDFLAG,flags      ;is bitblt divided into bands?
        jrz       done                ;if not, done 'til next BBcont call
; Neither source nor dest'n is offscreen, and banding is required.
        setf      6,0,0               ;
        move      *pkt(bb.Flags),temp,0 ;get clean copy of status flags
        move      temp,flags          ;update flags register
        setf      16,0,0              ;
        clr       Pptr                ;indicate pointer in _Pptr is valid
        jr        common_ep           ;jump to common entry pt

;------------------------------[ ALL DONE ]------------------------------
;
; All done.  Restore registers and return.
;
;------------------------------------------------------------------------
done:
        mmfm      SP,DPTCH,OFFSET,WSTART,WEND
        mmfm      SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
        move      *SP(32),A14,1       ;restore C program stack pointer
        rets      2



;----------------------------[ ROP ROUTINES ]----------------------------
;
; Routines for raster ops 0-127.  (Raster ops 128-255 are handled by
; taking the 1s complement of the result.  This works because the result
; of ROP n is always the 1s complement of the result of ROP 255-n.)
;
;------------------------------------------------------------------------

ROPLUT:    .long   ROP00,ROP01,ROP02,ROP03,ROP04,ROP05,ROP06,ROP07
           .long   ROP08,ROP09,ROP0A,ROP0B,ROP0C,ROP0D,ROP0E,ROP0F
           .long   ROP10,ROP11,ROP12,ROP13,ROP14,ROP15,ROP16,ROP17
           .long   ROP18,ROP19,ROP1A,ROP1B,ROP1C,ROP1D,ROP1E,ROP1F
           .long   ROP20,ROP21,ROP22,ROP23,ROP24,ROP25,ROP26,ROP27
           .long   ROP28,ROP29,ROP2A,ROP2B,ROP2C,ROP2D,ROP2E,ROP2F
           .long   ROP30,ROP31,ROP32,ROP33,ROP34,ROP35,ROP36,ROP37
           .long   ROP38,ROP39,ROP3A,ROP3B,ROP3C,ROP3D,ROP3E,ROP3F
           .long   ROP40,ROP41,ROP42,ROP43,ROP44,ROP45,ROP46,ROP47
           .long   ROP48,ROP49,ROP4A,ROP4B,ROP4C,ROP4D,ROP4E,ROP4F
           .long   ROP50,ROP51,ROP52,ROP53,ROP54,ROP55,ROP56,ROP57
           .long   ROP58,ROP59,ROP5A,ROP5B,ROP5C,ROP5D,ROP5E,ROP5F
           .long   ROP60,ROP61,ROP62,ROP63,ROP64,ROP65,ROP66,ROP67
           .long   ROP68,ROP69,ROP6A,ROP6B,ROP6C,ROP6D,ROP6E,ROP6F
           .long   ROP70,ROP71,ROP72,ROP73,ROP74,ROP75,ROP76,ROP77
           .long   ROP78,ROP79,ROP7A,ROP7B,ROP7C,ROP7D,ROP7E,ROP7F

;
; This brief routine is executed in the case of a ROP that uses an 8x8
; color pattern.  Update pointer to next word in current row of pattern.
;
patnword:
        cmp       PADDR,PRWEND        ;pointer at end of row?
        jrne      patnword1           ;if not, jump

        sub       PPTCH,PADDR         ;reset pattern word pointer
patnword1:
        move      *PADDR+,P,0         ;get next word in pattern row
        jump      BACK                ;jump back to blit loop

;
; Each ROP (raster operation code) in the range 0-127 is implemented
; below as a series of Boolean register-to-register operations.  ROPs
; 128-256 are synthesized by taking the 1s complement of the result of
; ROP' = 255 - ROP.
;

;------ 0 -----------------  "BLACKNESS"
ROP00:
        clr       R
        jump      BACK

;------ DPSoon ------------
ROP01:
        move      S,R
        or        P,R
        or        D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSona ------------
ROP02:
        move      S,R
        or        P,R
        not       R
        and       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSon --------------
ROP03:
        move      S,R
        or        P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPona ------------
ROP04:
        move      P,R
        or        D,R
        not       R
        and       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPon --------------
ROP05:
        move      P,R
        or        D,R
        not       R
        jump      BACK
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword

;------ PDSxnon -----------
ROP06:
        move      S,R
        xor       D,R
        not       R
        or        P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSaon ------------
ROP07:
        move      S,R
        and       D,R
        or        P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPnaa ------------
ROP08:
        move      P,R
        not       R
        and       D,R
        and       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSxon ------------
ROP09:
        move      S,R
        xor       D,R
        or        P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPna --------------
ROP0A:
        move      P,R
        not       R
        and       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDnaon -----------
ROP0B:
        move      D,R
        not       R
        and       S,R
        or        P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPna --------------
ROP0C:
        move      P,R
        not       R
        and       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSnaon -----------
ROP0D:
        move      S,R
        not       R
        and       D,R
        or        P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSonon -----------
ROP0E:
        move      S,R
        or        D,R
        not       R
        or        P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ Pn ----------------
ROP0F:
        move      P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSona ------------
ROP10:
        move      S,R
        or        D,R
        not       R
        and       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSon --------------  "NOTSRCCOPY"
ROP11:
        move      S,R
        or        D,R
        not       R
        jump      BACK

;------ SDPxnon -----------
ROP12:
        move      P,R
        xor       D,R
        not       R
        or        S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPaon ------------
ROP13:
        move      P,R
        and       D,R
        or        S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSxnon -----------
ROP14:
        move      S,R
        xor       P,R
        not       R
        or        D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSaon ------------
ROP15:
        move      S,R
        and       P,R
        or        D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDPSanaxx --------
ROP16:
        move      P,R
        and       S,R
        not       R
        and       D,R
        xor       S,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SSPxDSxaxn --------
ROP17:
        move      P,R
        xor       S,R
        move      D,Btemp
        xor       S,Btemp
        and       Btemp,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPxPDxa ----------
ROP18:
        move      P,Btemp
        xor       S,Btemp
        move      P,R
        xor       D,R
        and       Btemp,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSanaxn ----------
ROP19:
        move      S,R
        and       P,R
        not       R
        and       D,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSPaox ----------
ROP1A:
        move      P,R
        and       S,R
        or        D,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSxaxn ----------
ROP1B:
        move      S,R
        xor       P,R
        and       D,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDPaox ----------
ROP1C:
        move      P,R
        and       D,R
        or        S,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPDxaxn ----------
ROP1D:
        move      D,R
        xor       P,R
        and       S,R
        xor       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSox ----------
ROP1E:
        move      S,R
        or        D,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSoan ----------
ROP1F:
        move      S,R
        or        D,R
        and       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSnaa ----------
ROP20:
        move      S,R
        not       R
        and       P,R
        and       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPxon ----------
ROP21:
        move      P,R
        xor       D,R
        or        S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSna ----------
ROP22:
        move      S,R
        not       R
        and       D,R
        jump      BACK

;------ SPDnaon ----------
ROP23:
        move      D,R
        not       R
        and       P,R
        or        S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPxDSxa ----------
ROP24:
        move      P,Btemp
        xor       S,Btemp
        move      S,R
        xor       D,R
        and       Btemp,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSPanaxn ----------
ROP25:
        move      P,R
        and       S,R
        not       R
        and       D,R
        xor       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSaox ----------
ROP26:
        move      S,R
        and       P,R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSxnox ----------
ROP27:
        move      S,R
        xor       P,R
        not       R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSxa ----------
ROP28:
        move      S,R
        xor       P,R
        and       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDPSaoxxn ----------
ROP29:
        move      S,R
        and       P,R
        or        D,R
        xor       S,R
        xor       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSana ----------
ROP2A:
        move      S,R
        and       P,R
        not       R
        and       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SSPxPDxaxn ----------
ROP2B:
        move      P,Btemp
        xor       S,Btemp
        move      D,R
        xor       P,R
        and       Btemp,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSoax ----------
ROP2C:
        move      S,R
        or        D,R
        and       P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDnox ----------
ROP2D:
        move      D,R
        not       R
        or        S,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDPxox ----------
ROP2E:
        move      P,R
        xor       D,R
        or        S,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDnoan ----------
ROP2F:
        move      D,R
        not       R
        or        S,R
        and       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSna ----------
ROP30:
        move      S,R
        not       R
        and       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPnaon ----------
ROP31:
        move      P,R
        not       R
        and       D,R
        or        S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSoox ----------
ROP32:
        move      S,R
        or        P,R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ Sn ----------
ROP33:
        move      S,R
        not       R
        jump      BACK

;------ SPDSaox ----------
ROP34:
        move      S,R
        and       D,R
        or        P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSxnox ----------
ROP35:
        move      S,R
        xor       D,R
        not       R
        or        P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPox ----------
ROP36:
        move      P,R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPoan ----------
ROP37:
        move      P,R
        or        D,R
        and       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDPoax ----------
ROP38:
        move      P,R
        or        D,R
        and       S,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDnox ----------
ROP39:
        move      D,R
        not       R
        or        P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSxox ----------
ROP3A:
        move      S,R
        xor       D,R
        or        P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDnoan ----------
ROP3B:
        move      D,R
        not       R
        or        P,R
        and       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSx ----------
ROP3C:
        move      S,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSonox ----------
ROP3D:
        move      S,R
        or        D,R
        not       R
        or        P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSnaox ----------
ROP3E:
        move      S,R
        not       R
        and       D,R
        or        P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSan ----------
ROP3F:
        move      S,R
        and       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDnaa ----------
ROP40:
        move      D,R
        not       R
        and       S,R
        and       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSxon ----------
ROP41:
        move      S,R
        xor       P,R
        or        D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDxPDxa ----------
ROP42:
        move      D,Btemp
        xor       S,Btemp
        move      D,R
        xor       P,R
        and       Btemp,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSanaxn ----------
ROP43:
        move      S,R
        and       D,R
        not       R
        and       P,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDna ----------
ROP44:
        move      D,R
        not       R
        and       S,R
        jump      BACK

;------ DPSnaon ----------
ROP45:
        move      S,R
        not       R
        and       P,R
        or        D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPDaox ----------
ROP46:
        move      D,R
        and       P,R
        or        S,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDPxaxn ----------
ROP47:
        move      P,R
        xor       D,R
        and       S,R
        xor       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPxa ----------
ROP48:
        move      P,R
        xor       D,R
        and       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSPDaoxxn ----------
ROP49:
        move      D,R
        and       P,R
        or        S,R
        xor       D,R
        xor       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSDoax ----------
ROP4A:
        move      D,R
        or        S,R
        and       P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSnox ----------
ROP4B:
        move      S,R
        not       R
        or        D,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPana ----------
ROP4C:
        move      P,R
        and       D,R
        not       R
        and       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SSPxDSxoxn ----------
ROP4D:
        move      P,Btemp
        xor       S,Btemp
        move      S,R
        xor       D,R
        or        Btemp,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSPxox ----------
ROP4E:
        move      P,R
        xor       S,R
        or        D,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSnoan ----------
ROP4F:
        move      S,R
        not       R
        or        D,R
        and       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDna ----------
ROP50:
        move      D,R
        not       R
        and       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPnaon ----------
ROP51:
        move      P,R
        not       R
        and       S,R
        or        D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSDaox ----------
ROP52:
        move      D,R
        and       S,R
        or        P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSxaxn ----------
ROP53:
        move      S,R
        xor       D,R
        and       P,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSonon ----------
ROP54:
        move      S,R
        or        P,R
        not       R
        or        D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ Dn ----------
ROP55:
        move      D,R
        not       R
        jump      BACK

;------ DPSox ----------
ROP56:
        move      S,R
        or        P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSoan ----------
ROP57:
        move      S,R
        or        P,R
        and       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSPoax ----------
ROP58:
        move      P,R
        or        S,R
        and       D,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSnox ----------
ROP59:
        move      S,R
        not       R
        or        P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPx ----------
ROP5A:
        move      P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSDonox ----------
ROP5B:
        move      D,R
        or        S,R
        not       R
        or        P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSDxox ----------
ROP5C:
        move      D,R
        xor       S,R
        or        P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSnoan ----------
ROP5D:
        move      S,R
        not       R
        or        P,R
        and       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSDnaox ----------
ROP5E:
        move      D,R
        not       R
        and       S,R
        or        P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPan ----------
ROP5F:
        move      P,R
        and       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSxa ----------
ROP60:
        move      S,R
        xor       D,R
        and       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPDSaoxxn ----------
ROP61:
        move      S,R
        and       D,R
        or        P,R
        xor       S,R
        xor       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPDoax ----------
ROP62:
        move      D,R
        or        P,R
        and       S,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPnox ----------
ROP63:
        move      P,R
        not       R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSoax ----------
ROP64:
        move      S,R
        or        P,R
        and       D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPnox ----------
ROP65:
        move      P,R
        not       R
        or        S,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSx ----------
ROP66:
        move      S,R
        xor       D,R
        jump      BACK

;------ SDPSonox ----------
ROP67:
        move      S,R
        or        P,R
        not       R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPDSonoxxn ----------
ROP68:
        move      S,R
        or        D,R
        not       R
        or        P,R
        xor       S,R
        xor       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSxxn ----------
ROP69:
        move      S,R
        xor       D,R
        xor       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSax ----------
ROP6A:
        move      S,R
        and       P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PSDPSoaxxn ----------
ROP6B:
        move      S,R
        or        P,R
        and       D,R
        xor       S,R
        xor       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPax ----------
ROP6C:
        move      P,R
        and       D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSPDoaxxn ----------
ROP6D:
        move      D,R
        or        P,R
        and       S,R
        xor       D,R
        xor       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSnoax ----------
ROP6E:
        move      S,R
        not       R
        or        P,R
        and       D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSxnan ----------
ROP6F:
        move      S,R
        xor       D,R
        not       R
        and       P,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ PDSana ----------
ROP70:
        move      S,R
        and       D,R
        not       R
        and       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SSDxPDxaxn ----------
ROP71:
        move      S,Btemp
        xor       S,Btemp
        move      D,R
        xor       P,R
        and       Btemp,R
        xor       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSxox ----------
ROP72:
        move      S,R
        xor       P,R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPnoan ----------
ROP73:
        move      P,R
        not       R
        or        D,R
        and       S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPDxox ----------
ROP74:
        move      D,R
        xor       P,R
        or        S,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPnoan ----------
ROP75:
        move      P,R
        not       R
        or        S,R
        and       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPSnaox ----------
ROP76:
        move      S,R
        not       R
        and       P,R
        or        D,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSan ----------
ROP77:
        move      S,R
        and       D,R
        not       R
        jump      BACK

;------ PDSax ----------
ROP78:
        move      S,R
        and       D,R
        xor       P,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DSPDSoaxxn ----------
ROP79:
        move      S,R
        or        D,R
        and       P,R
        xor       S,R
        xor       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSDnoax ----------
ROP7A:
        move      D,R
        not       R
        or        S,R
        and       P,R
        xor       D,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SDPxnan ----------
ROP7B:
        move      P,R
        xor       D,R
        not       R
        move      S,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPDSnoax ----------
ROP7C:
        move      S,R
        not       R
        or        D,R
        and       P,R
        xor       S,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSxnan ----------
ROP7D:
        move      S,R
        xor       P,R
        not       R
        and       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ SPxDSxo ----------
ROP7E:
        move      P,Btemp
        xor       S,Btemp
        move      S,R
        xor       D,R
        or        Btemp,R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

;------ DPSaan ----------
ROP7F:
        move      S,R
        and       P,R
        and       D,R
        not       R
; Update pattern if brush = 8x8 color pattern
        btst      BR2FLAG,flags
        jrnz      patnword
        jump      BACK

        .end

