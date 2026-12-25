;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  SrScreen                                                              ;
;             								                             ;
;  Save/Restore Screen backgrounds                                       ;
;                                                                        ;
;------------------------------------------------------------------------;
;  01/31/89   Original Version Written                     J.G.Littleton ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _gsp_malloc, _gsp_free, _gsp_maxheap

;  Global Definitions
        .globl  _InitSrBkgnd, _SrBkgnd      

;  Register Usage
Rsave   .set    A0              ;used to save CONTROL 
Rarg    .set    A1              ;pointer to arguments
Rtmp	.set	A2

;  Parameter Definition
a       .struct
xOrg    .field 16
yOrg    .field 16
xExt    .field 16
yExt    .field 16
; 0=save screen bitmap, 1=restore screen bitmap 2=Destroy Bitmap
Flags   .field 16	     	
        .endstruct

;------------------------------------------------------------------------;
;  Static variables                                                      ;
;------------------------------------------------------------------------;
        .bss    osPitch,16,16
        .bss    osBmExt,32,16                                          
        .bss    osBmDst,32,16
        .bss    osAddr,32,16

_InitSrBkgnd:
        setf    16,0,0
        clr     A8
        move    A8,@osPitch,0
        move    A8,@osBmExt,1
        move    A8,@osAddr,1
        move    A8,@osBmDst,1
        rets    0

;------------------------------------------------------------------------;
;   Save/Restore Background                                              ;
;------------------------------------------------------------------------;
_SrBkgnd:
        mmtm    SP,A0,A1,A2        
        mmtm    SP,B0,B1,B2,B3
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg                    ;pop pointer to args
;------------------------------------------------------------------------;
;  Kill transparency and set PPOP to replace                             ;
;------------------------------------------------------------------------;
        clr     Rtmp                      
        setf    16-5,0,0
        move    Rtmp,@CONTROL+5,0
        setf    16,0,0
;------------------------------------------------------------------------;
;  Decode operation (save or restore) and jump to appropriate service    ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Flags),A8,0
        jrz     save_screen
        cmpi    1,A8
        jrz     rstr_screen
        cmpi    2,A8
        jrz     kill_saved
        jruc    exit_SrBkgnd
;------------------------------------------------------------------------;
;  Flag = 0: Save screen region in an offscreen or memory bitmap         ;
;------------------------------------------------------------------------;
save_screen:
        move	Rarg,B10	
	move	*B10(a.xOrg),SADDR,1	;yOrg:xOrg
	move	*B10(a.xExt),DYDX,1     ;yExt:xExt
	move	DPTCH,SPTCH
;  Determine how much memory is required to save the screen bitmap
;  and attempt to allocate it. 
;  Bytes required = (xExt * PSIZE) * yExt
        move    @PSIZE,B10,0
        move	DYDX,B11
        zext    B11,0               ;isolate X extent
        lmo     B10,B10
        subk    31,B10
        neg     B10
        sll     B10,B11
        addk    15,B11
        srl     4,B11               ;pad to word multiple
        move    B11,DPTCH           
        sll     4,DPTCH             ;bit pitch of a line
        move    DYDX,B10
        srl     16,B10              ;isolate Y extent
        mpyu    B10,B11             
        sll     1,B11               ;bytes required to save bitmap
        move    B11,A8
        Push    STK
        Pushc   A8
        calla   CondMalloc
        move    A8,A8
        jrnz    oktosave
;  Can't allocate memory for bitmap. Invalidate our saved bitmap and
;  return a failure code to the host.
        clr     A8
        move    A8,@osBmExt,1           ;no extent indicates no bitmap
        movk    1,A8                    ;fail code
        jruc    exit_SrBkgnd   
;  Save bitmap and bitmap parameters to restore it with
oktosave:               
        move    A8,@osAddr,1            ;save allocated address
        move    A8,DADDR
        move    DPTCH,@osPitch,0
        move    DYDX,@osBmExt,1
        move    SADDR,@osBmDst,1
        Swap    SPTCH,DPTCH
        cvxyl   SADDR,SADDR
        Swap    SPTCH,DPTCH
        pixblt  L,L
        clr     A8                      ;indicate success
	jruc	exit_SrBkgnd   
;------------------------------------------------------------------------;
;  Flag = 1: Restore previously saved screen bitmap                      ;
;------------------------------------------------------------------------;
rstr_screen:
        move    @osBmExt,DYDX,1         ;is there a saved bitmap?
        jrnz    oktorstr                ;yes...
        movk    1,A8                    ;no. fail, (this shouldn't happen)
        jruc    exit_SrBkgnd
oktorstr:
        move    @osAddr,SADDR,1         ;get saved bitmap address
        move    @osBmDst,DADDR,1        ;get destination XY coordinates
        move    @osPitch,SPTCH,0        ;get saved bitmap pitch
        cvxyl   DADDR,DADDR
        pixblt  L,L
        clr     A8
        move    A8,@osBmExt,1           ;invalidate saved bitmap
        move    @osAddr,A8,1            ;return saved malloc'd memory
        Push    STK                     ;... to free memory pool
        Pushc   A8
        calla   _gsp_free
        clr     A8
        jruc    exit_SrBkgnd
;------------------------------------------------------------------------;
;  Flag = 2: Destroy any saved bitmap                                    ;
;------------------------------------------------------------------------;
kill_saved:
        move    @osBmExt,A8,1           ;get extent of saved bitmap
        jrnz    killit                  ;it really exists....
        movk    1,A8
        jruc    exit_SrBkgnd
killit:
        clr     A8
        move    A8,@osBmExt,1           ;invalidate saved bitmap
        move    @osAddr,A8,1            ;get saved bitmap address
        Push    STK                     
        Pushc   A8
        calla   _gsp_free               ;return malloc'd memory to heap
        clr     A8        
        jruc    exit_SrBkgnd
exit_SrBkgnd:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,B0,B1,B2,B3
        mmfm    SP,A0,A1,A2        
        rets    2

;------------------------------------------------------------------------;
;  CondMalloc() - gsp conditional malloc. If the block of memory can     ;
;  be allocated while leaving a 64K block of contiguous heap for use,    ;
;  then do it.                                                           ;
;------------------------------------------------------------------------;
CondMalloc:
        mmtm    SP,A0
        setf    16,0,0
        clr     A0                      ;assume failure
        Popc    A8                      ;pop size to malloc
        Push    STK
        Pushc   A8
        calla   _gsp_malloc
        move    A8,A0                   ;save malloc'd address
        jrz     exitCondMalloc          ;insufficient heap, exit
;
        calla   _gsp_maxheap
        cmpi    10000h,A8
        jrnn    exitCondMalloc
;
        Push    STK
        Pushc   A0
        calla   _gsp_free
        clr     A0
exitCondMalloc:
        move    A0,A8        
        mmfm    SP,A0
        rets    2
