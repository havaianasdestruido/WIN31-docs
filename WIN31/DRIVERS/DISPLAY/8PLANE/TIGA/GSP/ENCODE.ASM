;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  DIB RLE encode service routines                                       ;
;                                                                        ;
;  This module contains subroutines for processing RLE bands.            ;
;  They are designed to be called from assembly language with            ;
;  the registers setup similar to a pixblt instruction.                  ;
;                                                                        ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  encodeRLE4() -  encode DDB (1,2,4,8) to RLE4                          ;
;  encodeRLE8() -  encode DDB (1,2,4,8) to RLE8                          ;
;                                                                        ;
;------------------------------------------------------------------------;
;  05/02/90   Original Version Written                    J.G.Littleton  ;
;  05/01/91   Fixed Bug in Encode8                        MAD            ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _DIBOutCnt

;  Global Definitions
        .globl  _encodeRLE4, _encodeRLE8

Rstatus  .set   A0      ;used to save status 
Rsaddr   .set   A1
Rscans   .set   A2
Rsptch   .set   A3
Rxlate   .set   A4
Rtmp     .set   A5
Rsiz     .set   A6
Rsrv     .set   A7
Rabsaddr .set   A9
Rabscnt  .set   A10
Rrepcnt  .set   A11

EC_EOL  .set    0
EC_EOB  .set    1


;------------------------------------------------------------------------;
; encodeRLE4/8() - DDB (1,2,4,8) to RLE4/8 service routine               ;
;                                                                        ;
;  SADDR = DDB src address                                               ;
;  SPTCH = DDB Pitch                                                     ;
;  DADDR = DIB dst address (memory)                                      ;
;  DPTCH = DIB Pitch                                                     ;
;   DYDX = [DY,DX]                                                       ;
;    B10 = Xlate table address (or zero)                                 ;
;   FS 1 = DDB src Psize                                                 ;
;   FS 0 = DIB dst Psize                                                 ;
;  PSIZE = DIB psize                                                     ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;        The number of encoded bytes must be stored into _DIBOutCnt      ;
;------------------------------------------------------------------------;
_encodeRLE4:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        mmtm    SP,B3,B7
        movi    encode1RLE4,Rsrv
        jruc    encode

_encodeRLE8:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        mmtm    SP,B3,B7
        movi    encode1RLE8,Rsrv
encode:
        move    B10,Rxlate              ;save xlate table address
        clr     Rsiz                    ;clear 'bytes encoded' count
        getst   Rstatus
        exgf    A8,1                    ;get DDB psize
        move    A8,B14
        exgf    A8,0
        exgf    A8,1
        exgf    B14,0
        move    DYDX,Rscans
        srl     16,Rscans
        sll     16,DYDX
        srl     16,DYDX                 ;kill Y half of DYDX
        move    SADDR,Rsaddr
        move    SPTCH,Rsptch        
        srl     3,DPTCH
encode_loop:
        move    Rsaddr,SADDR
        call    Rsrv
        add     A8,Rsiz
        add     Rsptch,Rsaddr
        dsjs    Rscans,encode_loop
        clr     B11                     ;write escape
        move    B11,*DADDR+,1
        movk    EC_EOB,B11
        move    B11,*DADDR+,1           ;write EOB code
        addk    2,Rsiz                  ;update outsize
        setf    16,0,0
        setf    32,0,1
        move    Rsiz,@_DIBOutCnt,1      ;save encoded byte count
        putst   Rstatus
        mmfm    SP,B3,B7
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        rets    0

;------------------------------------------------------------------------;
;  Encode1RLE8() - Encode 1 scan into RLE8 format                        ;
;                                                                        ;
;  SADDR = DDB src address                                               ;
;  SPTCH = DDB Pitch                                                     ;
;  DADDR = DIB dst address (memory)                                      ;
;   DYDX = DX                                                            ;
;    B10 = Xlate table address (or zero)                                 ;
;   FS 0 = DDB src Psize                                                 ;
;   FS 1 = DIB dst Psize                                                 ;
;  PSIZE = DIB psize                                                     ;
;                                                                        ;
;  FS0=DDB psize, FS1=8                                                  ;
;------------------------------------------------------------------------;
encode1RLE8:
        mmtm    SP,B7        
    	clr     A8			;clear encoded byte count
        clr     Rabscnt
        move    SADDR,Rabsaddr
        move    SADDR,MADDR
e18_encode_loop:
        move    DYDX,MPTCH
        move    *MADDR,COLOR0,0 	;read a pixel
r_fpix:
        move    *MADDR+,B12,0
        cmp     COLOR0,B12
        dsjeq   MPTCH,r_fpix
        exgf    B12,0
        sub     B12,MADDR
        exgf    B12,0
;
        move    COLOR0,COLOR1
        move	DYDX,B12
        sub     MPTCH,B12		;number of pixels in run
        sub     B12,DYDX		;reduce line length
        move    B12,Rrepcnt
        cmpi	3,Rrepcnt
        jrge	e18_save_run
;------------------------------------------------------------------------;
;  Too few for repeat run, add them to current absolute run              ;
;------------------------------------------------------------------------;
        move    A8,B14
        cmp     DPTCH,B14
        jrlt    e18_compressed
;------------------------------------------------------------------------;
;  Line wouldn't compress, save the entire line as an ABS run            ;
;------------------------------------------------------------------------;
        sll     3,B14
        sub     B14,DADDR               ;adjust daddr back to SOL
        move    Rsaddr,Rabsaddr
        move    DPTCH,Rabscnt
        clr     Rrepcnt
        clr     A8
        clr     DYDX
        jruc    e18_save_run
e18_compressed:
        add     Rrepcnt,Rabscnt         ;update abs count with new pixels
        clr     Rrepcnt
        move    DYDX,DYDX
        jrgt	e18_encode_loop
;------------------------------------------------------------------------;
;  Save absolute and/or repeating run.                                   ;
;------------------------------------------------------------------------;        
e18_save_run:
        move    Rabscnt,Rtmp            ;q: is there an abs run?
        jrz     absrun_done             ;n: skip it
;------------------------------------------------------------------------;
;  Save absolute run                                                     ;
;------------------------------------------------------------------------;
e18_save_abs_run:
        move    Rabscnt,Rtmp
        cmpi    0FEh,Rtmp               ;q: remaining run <=254?
        jrle    e18_asizok              ;y: yes, save it 
        movi    0FEh,Rtmp               ;n: save out a 254 chunk
e18_asizok:
        cmpi    3,Rtmp                  ;q: is run < 3?
        jrle    e18_atooshort           ;y: must save as series of repeats
;------------------------------------------------------------------------;
;  If necessary, adjust abs count to be even by saving the first         ;
;  as a repeat.                                                          ;
;------------------------------------------------------------------------;
        btst    0,Rtmp
        jrz     e18_abscnteven
        movk    1,B14
        move    B14,*DADDR+,1           ;save rep count of 1
        subk    1,Rtmp
        subk    1,Rabscnt
        move    Rabsaddr,B11
        move    *B11+,B12,0
        move    B11,Rabsaddr
        move    Rxlate,B13
        jrz     e18_noxsaveone
        sll     3,B12
        add     B13,B12
        move    *B12,B12,1
e18_noxsaveone:
        move    B12,*DADDR+,1
        addk    2,A8
e18_abscnteven:
        clr     B14
        move    B14,*DADDR+,1           ;save Escape code
        move    Rtmp,B14
        move    B14,*DADDR+,1           ;save abs run length
        move    Rabsaddr,B11
        add     Rtmp,A8                 ;adjust outcount (+= runlen)
        addk    2,A8                    ;adjust outcount (+= esc/cnt)        
        move    Rxlate,B13
        jrnz    e18_axoutloop
e18_aoutloop:
        move    *B11+,B12,0             ;get pixel
        move    B12,*DADDR+,1           ;save 8 bit pixel
        dsjs    B14,e18_aoutloop
        move    B11,Rabsaddr
        btst    0,Rtmp
        jrz     e18_absnopad
        movi    0AAh,B11
        move    B11,*DADDR+,1           ;save pad byte
        addk    1,A8                    ;pad outcount
e18_absnopad:
        sub     Rtmp,Rabscnt
        jrgt    e18_save_abs_run
        jruc    absrun_done
e18_axoutloop:
        move    *B11+,B12,0             ;get pixel
        sll     3,B12
        add     B13,B12
        move    B12,*DADDR+,1           ;save 8 bit pixel
        dsjs    B14,e18_axoutloop
        move    B11,Rabsaddr
        btst    0,Rtmp
        jrz     e18_xabsnopad
        movi    0AAh,B11
        move    B11,*DADDR+,1           ;save pad byte
        addk    1,A8                    ;pad outcount
e18_xabsnopad:
        sub     Rtmp,Rabscnt		
        jrgt    e18_save_abs_run
        jruc    absrun_done
e18_atooshort:        
        move	Rtmp,B14	        ;get count
	move	Rabsaddr,B11	        ;get run address
e18_tooshort_loop:
	movk	1,B12
	move	B12,*DADDR+,1           ;save rep count of 1
	move	*B11+,B12,0	        ;get abs pixel
	move	Rxlate,B13
	jrz	e18_atooshort_noxlate
	sll	3,B12
	add	B13,B12
	move	*B12,B12,1
e18_atooshort_noxlate:	    
	move	B12,*DADDR+,1           ;save 1 pixel
	dsjs	B14,e18_tooshort_loop
        add     Rtmp,A8                 ;adjust outcount
        add     Rtmp,A8             
absrun_done:                               
        move    Rrepcnt,Rtmp            ;q: is there a repeat run?
        jrz     reprun_done             ;n: skip it
;------------------------------------------------------------------------;
;  Save repeating run of pixels                                          ;
;------------------------------------------------------------------------;
e18_rsave:
        move    Rxlate,B14
        jrz     e18_rnoxlate 
        sll     3,COLOR1
        add     B14,COLOR1
        move    *COLOR1,COLOR1,1        ;get xlated pixel       
e18_rnoxlate:
        move    Rrepcnt,Rtmp
        cmpi    0FFh,Rtmp
        jrle    e18_rsizok
        movi    0FFh,Rtmp
e18_rsizok:
        move    Rtmp,B14
        move    B14,*DADDR+,1           ;save repeat count
        move    COLOR1,*DADDR+,1        ;save pixel value
        addk    2,A8                    ;adjust outcount
        sub     Rtmp,Rrepcnt
        jrgt    e18_rnoxlate
reprun_done: 
        clr     Rabscnt
        move    MADDR,Rabsaddr
        move    DYDX,DYDX
        jrgt    e18_encode_loop
e18_eolandexit:
;  Write end of line code
        clr     B14
        move    B14,*DADDR+,1           ;write escape
        clr     B14                     ;movi EC_EOL,B14
        move    B14,*DADDR+,1           ;write EOL
        addk    2,A8                    ;adjust outcount
exit_e18:
        mmfm    SP,B7        
        rets    0

;------------------------------------------------------------------------;
;  Encode1RLE4() - Encode 1 scan into RLE4 format                        ;
;                                                                        ;
;  SADDR = DDB src address                                               ;
;  SPTCH = DDB Pitch                                                     ;
;  DADDR = DIB dst address (memory)                                      ;
;   DYDX = DX                                                            ;
;    B10 = Xlate table address (or zero)                                 ;
;   FS 1 = DDB src Psize        ?????                                    ;
;   FS 0 = DIB dst Psize        ?????                                    ;
;  PSIZE = DIB psize                                                     ;
;                                                                        ;
;  FS0=DDB psize, FS1=4                                                  ;
;------------------------------------------------------------------------;
DIFCNT  .set    B5
DIFPTR  .set    B6
PIXCNT  .set    B7
DUPCNT  .set    B8
MAX     .set    254

encode1RLE4:
        mmtm    SP,SADDR,B5,B6,B7,B8
        clr     A8
e14_init:
        move    SADDR,DIFPTR            ; Mark the start of a run
        clr     DIFCNT                  ; No 'different' pixels yet
        move    *SADDR+,B11,0
e14_mainloop:
; Count the run of duplicate pixels
        movk    1,DUPCNT                ; Set the duplicate count
e14_duploop:
        dsjs    PIXCNT,e14_readpix      ; If no pixels left
        jruc    e14_break               ;     then finish the line
e14_readpix:
        move    *SADDR+,B12,0
        cmp     B11,B12
        jrnz    e14_break
        cmpi    MAX,DUPCNT
        jrz     e14_break
        addk    1,DUPCNT
        jruc    e14_duploop

e14_break:
; Either we have reached the end of the line, MAX duplicate bytes,
; or encountered a different value pixel.
; DUPCNT Contains the number of repeating pixels of the value of B11
; B12 Holds the value of the following pixel, not included in the count

; We must have at least 5 repeating pixels to make a repeat run worth while
        cmpi    5,DUPCNT
        jrge    e14_writediff
; Not enough 'same' pixels, we'll add them to the Diff bucket.
        add     DUPCNT,DIFCNT           ; Don't worry about > MAX yet
        clr     DUPCNT                  ; Clear the duplicate count
        move    B12,B11                 ; B11 = Next pixel not in count
        move    PIXCNT,PIXCNT           ; If not the end of the line
        jrnz    e14_mainloop            ;     then stay in main loop

e14_writediff:
; Either we have a long repeating run, of have reached the end of the line.
; In any case, me must now write out any stored-up different pixels
        move    DIFCNT,DIFCNT           ; If no 'different' pixels to wirte
        jrz     e14_writesame           ;     then skip this code

        move    DIFCNT,B12
        cmpi    MAX,B12                 ; If not over the max pixel run,
        jrle    e14_onediffrun          ;     then jump
        movi    MAX,B12                 ; Else set to max pixel run
e14_onediffrun:
        sub     B12,DIFCNT              ; Sub this run from the full run size

        cmpi    2,B12                   ; If tmpDIFCNT <= 2
        jrle    e14_diffassame          ;     then write them out as 'same'
        clr     B14
        movb    B14,*DADDR              ; Write escape code for 'diff' run
        addk    8,DADDR
        addk    1,A8
e14_diffassame:
        movb    B12,*DADDR              ; Write out count
        addk    8,DADDR
        addk    1,A8

e14_diffloop:
        move    *DIFPTR+,B13,0          ; Get pixel data
        move    B10,B10
        jrz     e14_noxlate1
        sll     3,B13
        add     B10,B13
        move    *B13,B13,1              ; Get 4bpp representation
e14_noxlate1:
        sll     4,B13                   ; Shift into position
        move    B13,B14
        subk    1,B12                   ; Dec tmp DIFCNT
        jrz     e14_difflast            ; Jump if last pixel

        move    *DIFPTR+,B13,0
        move    B10,B10
        jrz     e14_noxlate2
        sll     3,B13
        add     B10,B13
        move    *B13,B13,1              ; Get 4bpp representation
e14_noxlate2:
        or      B13,B14                 ; OR into position
        subk    1,B12                   ; Dec tmp DIFCNT

e14_difflast:
        movb    B14,*DADDR              ; Write out 2 pixels
        addk    8,DADDR
        addk    1,A8
        move    B12,B12                 ; If more pixels in tmpDIFCNT
        jrnz    e14_diffloop            ;     then write them
; Verify World Alignment
        movk    15,B12
        add     B12,DADDR
        andn    B12,DADDR
        addk    1,A8
        srl     1,A8
        sll     1,A8
        jruc    e14_writediff           ; Else finish out DIFCNT

e14_writesame:
; Here we have no 'diff' pixels in storage.  We simply need to wite out
; any saved 'same' count, and then reset the 'diff' queue.
        move    DUPCNT,DUPCNT           ; If no 'same' pixels to wirte
        jrz     e14_check4end           ;     then skip this code
        movb    DUPCNT,*DADDR           ; Write out count (we know <=MAX)
        addk    8,DADDR
        addk    1,A8
        move    B10,B10                 ; Check for translation
        jrz     e14_noxlate3
        sll     3,B11
        add     B10,B11
        move    *B11,B11,1              ; Get 4bpp representation
e14_noxlate3:
        move    B11,B14
        sll     4,B11                   ; Shift into position
        or      B11,B14                 ; Move in duplicate nibble
        movb    B14,*DADDR              ; Write out pixel pair
        addk    8,DADDR
        addk    1,A8

e14_check4end:
        move    *-SADDR,B11,0           ; Setup for new initialization
        move    PIXCNT,PIXCNT           ; If not the end of the line
        jrnz    e14_init                ;     then start all over
        clr     B14
        movb    B14,*DADDR              ; Write Esc Code
        movb    B14,*DADDR(8)           ; Write out EOL
        addk    16,DADDR
        addk    2,A8
        mmfm    SP,SADDR,B5,B6,B7,B8
        rets    0
