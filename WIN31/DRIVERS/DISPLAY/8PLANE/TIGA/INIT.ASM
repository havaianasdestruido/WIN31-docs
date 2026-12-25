;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: INIT.ASM                                                        ;
;                                                                        ;
;  This module contains functions for enabling and disabling the driver. ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  Enable()             - Enable driver                                  ;
;  Disable()            - Disable driver                                 ;
;  Inquire()            - Inquire capibilities of driver                 ;
;  TIGAHardwareEnable() - TIGA hardware/engine enable                    ;
;                                                                        ;
;  The data structure returned to GDI to indicate the device             ;
;  capibilities is also defined in this module. That structure is        ;
;  called GDIInfoDataStructure.                                          ;
;------------------------------------------------------------------------;
; 02/15/91 - SetPalette now called during enable process - J.Ort         ; 
; 02/18/91 - Equates for trace characters - JGL                          ; 
; 02/28/91 - Cleanup, fixed palette when returning from oldap - JGL      ; 
; 03/06/91 - Copies proper gdiinfo struct for multiple resources - J.Ort ;
; 03/07/91 - removed savescreen refs - JGL                               ;
; 03/13/91 - Structure returned by engine enable changed - JGL           ;
; 04/05/91 - Win 3.1 change to map fonts by profile string - J.ORT       ;
; 04/06/91 - added hook for int 2fh, enabling screen redraw - DLP        ;
; 04/10/91 - Check for tigawin.rlm in -l TIGA dir if Win system   - WSE  ;
;            dir search fails.                                           ;
; 04/15/91 - Enable fails if not tiga 2.03 or greater             - JGL  ;
; 04/18/91 - Added D.P's shared vram mods                         - JGL  ;
; 04/19/91 - 4 bpp palette init code could be executed twice  - mda      ;
; 04/19/91 - init_mem_hook called based on SharedVram flag    - JGL      ;
; 05/01/91 - Added flag to insure hook_int_2f is called only once - WSE  ;
; 05/10/91 - Cleanup                                              - MAD  ;
; 05/13/91 - GDIInfo passed back on re-enable calls               - JO   ;
; 05/24/91 - Logical pixels GDIINFO val set based on eFontSize    - JO   ;
; 05/29/91 - Removed errmsg_rev string (n/r) - JGL                       ;
; 06/05/91 - vga graphics mode 6 no longer set in enable - JGL           ;
; 06/14/91 - >64K fonts conditionally enabled (386/486 protmode) - JO    ;
; 07/08/91 - error printing sets page/text mode, etc - MAD               ;
; 07/15/91 - LoadPaletteEntries not called to xlate colors - JGL         ;
; 07/31/91 - Added flag to SharedVramFlag indicating shareddram - JGL    ;
; 08/14/91 - Fixed LogPixels for 3.0 lo/hi drivers - JO                  ;   
; 08/15/91 - New error msgs requested by MS - MAD                        ;   
; 08/16/91 - eLastOp global added - JGL                                  ;   
; 08/20/91 - Force LPI based on 3.0 resource sizes - JO                  ;   
; 08/22/91 - Removed unreferenced strings - JGL                          ;   
; 09/10/91 - Enable video call 1st time with style=INIT_GLOBALS          ;   
; 09/17/91 - No Hardware Enable if style = 1          JO                 ;
; 09/19/91 - Modified error msgs as requested by MS - WSE                ;   
; 11/12/91 - Write out sys.ini switch if herc board -J.Ort               ;
; 12/31/91 - Check PSIZE for supported display mode - mad                ;
; 01/15/92 - Added retry if set_videomode(NO_ENABLE) fails        - WSE  ;
; 01/17/92 - Logpal addr returned by rlmenable - JGL                     ;
; 02/14/92 - es not set in Disable             - JGL                     ;
;------------------------------------------------------------------------;
bigfontsupport  equ     1
hook_2f         equ     1
break_wdeb386   equ     0
break_symdeb    equ     0
setvgamode6     equ     0
;
.286c
;
.xlist
include         cmacros.inc
incDevice = 1
incDrawMode = 1
include         gdidefs.inc
include         tiga.inc
include         debug.inc
include         display.inc
.list
;
STOP_IO_TRAP    equ 4000h  ;stop io trapping
START_IO_TRAP   equ 4007h  ;re-start io trapping
 
;The following externals are in AI.LIB:
;
;------------------------------------------------------------------------;
;  External References                                                   ;
;------------------------------------------------------------------------;;
externFP _aux_command
externFP _set_videomode
externFP _install_rlm
externFP _install_alm
externFP _host2gsp
externFP _synchronize
externFP _dm_cmd
externFP _dm_ret
externFP _dm_pget
externFP _cp_cmd_a
externW  eTigaRev            	;in ai.asm
externFP LoadPlane4             ;in output.asm
externFP LoadPlane8            	;in output.asm
;
externA  ScreenSelector         ;an import from the kernel
;
externA  __WinFlags     	;an import from kernel
;
externFP AllocCSToDSAlias
externFP DOS3Call
externFP AllocDSToCSAlias
externFP FreeSelector
externFP GetSystemDirectory
externFP GetPrivateProfileInt
externFP GetPrivateProfileString
externFP WritePrivateProfileString
externFP hook_int_2fh        	;in sswitch.asm
externFP restore_int_2fh 	;in sswitch.asm
externFP init_mem_hook          ;in sswitch.asm
;
externFP SetPaletteTranslate
externFP SetPalette
;
sBegin   Data
include  PALETTE.DAT
externB          NextFontIndex                  ;GETFONT.ASM
externA  error_cd
externA  error_rev      
externA  error_rlm
externA  error_psize
externA  wait_dos       
externA  wait_continue  

globalW             eFlags,0
DOSMODE6            equ     1
FIRSTTIMEFLAG       equ     2
BOARDERROR          equ     4
TIGAENABLED         equ     8
INT2FHOOKED         equ    10h
PRINTERROR          equ    20h
TIGA_VIDEO_ENABLED  equ    40h

public          WriteEnable
WriteEnable 	db      0
Palette16Flag   db      0	  		
DisplayModeSave db      0
ReturnString    db      3 dup(?)
DirectoryPath   db      144 dup(?)
EngineName      db      '\TIGAWIN',0
AppName         db      'TIGA.DRV',0
KeyName         db      'tigafont',0
FileName        db      'system.ini',0
SectionName     db      'boot',0
DriverKey       db      'display.drv',0
DefaultName     db      'tiga48lo.drv',0
LoDriverName    db      'TIGA48LO.DRV',0
HercKey         db      'Herc',0
HercNS          db      '2',0
HercS           db      '1',0
DriverName      db      128


sizename        equ    	9
;
public  InfoArray, OffScreenSize, OffScreenAddr, GLogpal
public  InfoArrayLength, ePSize
public  eHRes, eVRes, GspPatternBuff
InfoArray               label   byte
OffScreenAddr           dw      2 dup (?)
OffScreenSize           dw      2 dup (?)
ePSize                  dw      4
eHRes                   dw      ?
eVRes                   dw      ?
GspPatternBuff          dd      ?
ePitch                  dw      ?
eOffset                 dd      ?
GLogpal                 dw      2 dup (?)
eEFlags                 dw      ?
InfoArrayLength         equ     $-DataOFFSET InfoArray

PaletteResolution       dw      18

globalW is_protected,__WinFlags         ;LSB=1 if protected mode
;
globalW eFontSize,0
globalB eBigFont,0
globalW eLastOp,0
globalW NumberOfColors,256
globalB SystemPaletteColors,16
globalB device_local_brush ,0,<13>	;for translate palette
globalB PaletteTranslationTable,0,256   ;the tranlate table
globalB PaletteIndexTable,0,256         ;the reverse index table
globalB PaletteModified,0              	;table tampered ?
globalB TextColorXlated,0               ;text colors translated
globalB device_local_drawmode,0,<SIZE DRAWMODE> ; local drawmode structure
globalB device_local_pen,0,<3>          ;local pen definitions
globalW SharedVramFlag,0                ; VGA shares TIGA vram

        public  TIGAPalette
TIGAPalette     equ     this dword      ; Color Palette
        dd      256 dup(0)
sEnd            Data
;
sBegin          Code
assumes         cs,Code
;
public  BitSwapTable
BitSwapTable    label   byte
        db      000h ,080h ,040h ,0c0h ,020h ,0a0h ,060h ,0e0h
        db      010h ,090h ,050h ,0d0h ,030h ,0b0h ,070h ,0f0h
        db      008h ,088h ,048h ,0c8h ,028h ,0a8h ,068h ,0e8h
        db      018h ,098h ,058h ,0d8h ,038h ,0b8h ,078h ,0f8h
        db      004h ,084h ,044h ,0c4h ,024h ,0a4h ,064h ,0e4h
        db      014h ,094h ,054h ,0d4h ,034h ,0b4h ,074h ,0f4h
        db      00ch ,08ch ,04ch ,0cch ,02ch ,0ach ,06ch ,0ech
        db      01ch ,09ch ,05ch ,0dch ,03ch ,0bch ,07ch ,0fch
        db      002h ,082h ,042h ,0c2h ,022h ,0a2h ,062h ,0e2h
        db      012h ,092h ,052h ,0d2h ,032h ,0b2h ,072h ,0f2h
        db      00ah ,08ah ,04ah ,0cah ,02ah ,0aah ,06ah ,0eah
        db      01ah ,09ah ,05ah ,0dah ,03ah ,0bah ,07ah ,0fah
        db      006h ,086h ,046h ,0c6h ,026h ,0a6h ,066h ,0e6h
        db      016h ,096h ,056h ,0d6h ,036h ,0b6h ,076h ,0f6h
        db      00eh ,08eh ,04eh ,0ceh ,02eh ,0aeh ,06eh ,0eeh
        db      01eh ,09eh ,05eh ,0deh ,03eh ,0beh ,07eh ,0feh
        db      001h ,081h ,041h ,0c1h ,021h ,0a1h ,061h ,0e1h
        db      011h ,091h ,051h ,0d1h ,031h ,0b1h ,071h ,0f1h
        db      009h ,089h ,049h ,0c9h ,029h ,0a9h ,069h ,0e9h
        db      019h ,099h ,059h ,0d9h ,039h ,0b9h ,079h ,0f9h
        db      005h ,085h ,045h ,0c5h ,025h ,0a5h ,065h ,0e5h
        db      015h ,095h ,055h ,0d5h ,035h ,0b5h ,075h ,0f5h
        db      00dh ,08dh ,04dh ,0cdh ,02dh ,0adh ,06dh ,0edh
        db      01dh ,09dh ,05dh ,0ddh ,03dh ,0bdh ,07dh ,0fdh
        db      003h ,083h ,043h ,0c3h ,023h ,0a3h ,063h ,0e3h
        db      013h ,093h ,053h ,0d3h ,033h ,0b3h ,073h ,0f3h
        db      00bh ,08bh ,04bh ,0cbh ,02bh ,0abh ,06bh ,0ebh
        db      01bh ,09bh ,05bh ,0dbh ,03bh ,0bbh ,07bh ,0fbh
        db      007h ,087h ,047h ,0c7h ,027h ,0a7h ,067h ,0e7h
        db      017h ,097h ,057h ,0d7h ,037h ,0b7h ,077h ,0f7h
        db      00fh ,08fh ,04fh ,0cfh ,02fh ,0afh ,06fh ,0efh
        db      01fh ,09fh ,05fh ,0dfh ,03fh ,0bfh ,07fh ,0ffh
;------------------------------------------------------------------------;
; Table converts pens from numeric style to 8 bit patterns.              ;
;------------------------------------------------------------------------;
public  PenTranslateTable
PenTranslateTable	label   byte
        db      0ffh            ;solid
        db      0eeh            ;dash dash
        db      0aah            ;dot dot dot dot
        db      09ch            ;dot dash
        db      0eah            ;dash dot dot
        db      0               ;null pen
sEnd            Code
;
createSeg _INIT,InitSeg,word public,CODE
sBegin    InitSeg
assumes   cs,InitSeg
assumes   ds,Data
include   gdiinfo.inc

SCRSEL          equ     ScreenSelector

;------------------------------------------------------------------------;
;  Enable() -                                                            ;
;------------------------------------------------------------------------;
cProc Enable,<FAR,PUBLIC>,<si,di>
        parmD   lpDevice
        parmW   Style
        parmD   lpDeviceType
        parmD   lpOutputFile
        parmD   lpData
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_enable
        int     10h
        pop     ax
endif
if      break_wdeb386
        int     1
endif
if      break_symdeb
        int     3
endif
        cld                             
        test    eFlags,BOARDERROR       ;q: are we spinning our wheels?
        jz      no_fatal_error          ;n: continue...
        jmp     abort                   ;y: return default parms
no_fatal_error:
        test    eFlags,FIRSTTIMEFLAG    ;q: coming back from OldApp?
        jnz     ENInfoCheck             ;y: reinit hardware
        and     Style,01h               ;q: is this pass is Inquire
        jnz     ENFirstPass             ;y: return GDIInfo data structure
        jmp     ENFinalInit             ;n: it's second pass, finish init
;------------------------------------------------------------------------;
;  Since we need to return the GDIInfo data structure during this pass   ;
;  of Enable (there are 2 passes), we must init TIGA now. We must also   ;
;  do this if returning from an OldApp.                                  ;
;------------------------------------------------------------------------;
;------------------------------------------------------------------------;
;  Go enable TIGA and fill in the InfoArray data structure               ;
;------------------------------------------------------------------------;
ENInfoCheck:
        and     Style,01h               ;q: is this pass is Inquire
        jz      short ENFirstPass       ;y: return GDIInfo data structure
        jmp     ENReturnInfo
public  ENFirstPass
ENFirstPass:
        cCall   TIGAHardwareEnable      ;returns # of colors in SI
        test    eFlags,BOARDERROR       ;q: did board init fail?
        jz      board_init_good         ;n: continue...
        jmp     abort                   ;y: return default parms
board_init_good:
        or      eFlags,TIGAENABLED      ;indicate we're initialized

if      hook_2f
        test    eFlags,INT2FHOOKED      ;q: have we already hooked int 2F?
        jnz     IsHooked                ;y: don't hook it again
        or      eFlags,INT2FHOOKED      ;n: set flag indicating hooked
        call    hook_int_2fh            ;hook this for OS/2
;        
; get the shared vram flag from aux_command(1), and save it away
;
        push    1
        call    _aux_command
        add     sp,2
        push    es
        mov     es,dx
        mov     bx,ax
        xor     ax,ax           ; assume not enabled
;                       5432109876543210
        test    es:[bx],0010000000000000b
        pop     es
        jz      NoSharedVRAM
        call    init_mem_hook           ; do only on 'SharedVram' boards
        mov     ax,eEFlags
        and     ax,02h                  ;isolate shareddram  bit
        or      ax,1                    ;indicate sharedvram bit
NoSharedVRAM:
        mov     SharedVramFlag,ax
        or      ax,ax
        jz      NotHerc
        cmp     ax,1
        jz      HercSimms
HercNoSimms:        
        push    ds
        push    DataOFFSET AppName
        push    ds
        push    DataOFFSET HercKey
        push    ds
        push    DataOFFSET HercNS
        push    ds
        push    DataOFFSET FileName
        cCall   WritePrivateProfileString
        jmp     NotHerc
HercSimms:
        push    ds
        push    DataOFFSET AppName
        push    ds
        push    DataOFFSET HercKey
        push    ds
        push    DataOFFSET HercS
        push    ds
        push    DataOFFSET FileName
        cCall   WritePrivateProfileString
NotHerc:
IsHooked:
endif        

;------------------------------------------------------------------------;
;  For Windows to init, we have to be in APA mode 6. This might be       ;
;  fixed in 3.X windows, need to check.                                  ;
;------------------------------------------------------------------------;
        mov     ax,0f00h                ;Get current BIOS mode
        int     10h                     
        mov     DisplayModeSave,al      ;Save it...          
if      setvgamode6
        or      eFlags,DOSMODE6
        mov     ax,0006h               
        int     10h                    
endif
;------------------------------------------------------------------------;
;  If we were returning from an OldApp, then init is done                ;
;------------------------------------------------------------------------;
        and     Style,1
        jnz     @F
        jmp     ENFirstPassDone         ;y: we're done
@@:
;-------------------------------------------------------------------------;
;  Copy the GDIinfo structure for the correct resolution                  ;
;-------------------------------------------------------------------------;
        mov     ax,eHRes
        cmp     ax,800
        jg      donecopy
        mov     ax,eVRes
        cmp     ax,600
        jg      donecopy
        push    ds                      ; save register values
        push    es
        push    si
        push    di
        cCall   AllocCSToDSAlias,<cs>   ; Generate an alias for the CS.
        mov     es, ax                  ; load this address
        mov     ds, ax                  ; in these registers
        mov     si,InitSegOFFSET lGDIInfoDataStructure
        mov     di,InitSegOFFSET GDIInfoDataStructure
        mov     cx,SIZE GDIINFO         ; set up loop variable to move words
        rep     movsb
        pop     di
        pop     si
        pop     es
        pop     ds
        cCall   AllocDSToCSAlias,<cs>   ;Generate an alias for the CS.
;	assumes ds, Data
donecopy:
        mov     NumberOfColors,si       ;Save the number of colors.
        cmp     si,256                  ;q: 8 BPP?                       
        jl      @F                      ;n: less                  
;------------------------------------------------------------------------;
; Initialize palette xlate tbl by calling with a NULL pointer.           ;
;------------------------------------------------------------------------;
        xor     ax,ax                   ;Set up a null pointer.
        farPtr  <lpNULL>,ax,ax          
        arg     lpNULL                  
        cCall   SetPaletteTranslate     ;Init palette xtable table
@@:
;------------------------------------------------------------------------;
;  Calculate the number of pens (6*NbrofColours) + 8 EGA pens            ;
;------------------------------------------------------------------------;
        mov     bx,si                   ;get nbr of colours into BX
        shl     bx,2                    ;multiply by 6 pen styles (*4)
        add     bx,si                   ;(*5)
        add     bx,si                   ;(*6)
;------------------------------------------------------------------------;
;  Get some parameters to stuff into GDIInfo                             ;
;------------------------------------------------------------------------;
if bigfontsupport
	mov	ax, __WinFlags		;enable bigfonts only in protect mode
	test	al, 01h 		;are we in protect mode?
	jz	RealAddressMode
	test	al, 04h 		;are we on a 386?
	jnz	shipit
	test	al, 08h 		;are we on a 486?
	jz	RealAddressMode
shipit: 
        push    RC_BIGFONT
        mov     eBigFont,1
        jmp     protectedaddmode
RealAddressMode:
        push    0
        mov     eBigFont,0
protectedaddmode:
endif
        mov     ax,eFontSize
        or      ax,ax
        jz      BigFonts
        push    96
        jmp     short PixDone
BigFonts:
        push    120
PixDone:
        push    bx                      ;Save number of pens
        mov     ax,eHRes                ;Save X-Resolution
        push    ax
        mov     ax,eVRes                ;Save Y-Resolution
        push    ax
        mov     ax,ePSize               ;Save PSIZE            
        push    ax
        mov     ax,PaletteResolution    ;Save DAC resolution
        push    ax
        push    si                      ;Save number of colors
;------------------------------------------------------------------------;
;  Lastly, stuff data and return completed GDIInfo                       ;
;------------------------------------------------------------------------;
        push    ax                      ;already on the stack!
        cCall   AllocCSToDSAlias,<cs>   ;Generate an alias for the CS.
        mov     ds,ax                   
        pop     ax                      
        assumes ds,InitSeg
        pop     ax                      ;Pop the number of colors, and fill
        cmp     ax,256                  ;q: less than 256 colors?
        jl      @F                      ;y: skip this 'set more caps' part.
;------------------------------------------------------------------------;
;  256 color board, set palette capibilities                             ;
;------------------------------------------------------------------------;
        mov     GIDSPalColors,ax        ;set number of palette colors
        mov     ax,RC_PALETTE           ;Turn on palette manager support   
        or      GIDRasterCaps,ax        
        mov     ax,20
        mov     GIDSPalReserve,ax       ;Now, set 20 reserved colors.
        mov     GIDSNbrofColours,ax     
@@:
        mov     GIDSNbrofColours,ax
        cmp     ax,2                    ;q: are we mono?
        jne     pal_stuff_ok            ;n: skip this
        mov     GIDSPalReserve,0        ;y: set reserved colors to 0
pal_stuff_ok:                            
        pop     ax                      ;Retreive and store params
        mov     GIDSPalResolut,ax       
        pop     ax                      
        mov     GIDSColourFormat,ax     ;Bits per pixel
        pop     ax                      
        mov     GIDSyResolution,ax      ;VRes
        pop     ax                      ;
        mov     GIDSxResolution,ax      ;Hres
        pop     bx                      
        mov     GIDSNbrofPens,bx        ;Number of pens
        pop     ax
        mov     LogPixX,ax
        mov     LogPixY,ax
        pop     bx                      ;pop bigfont flags
        mov     ax,GIDRasterCaps
        add     ax,bx
        mov     GIDRasterCaps,ax
;
        mov     ax,ds                   ;Release segment alias
        mov     bx,cs
        mov     ds,bx
        cCall   FreeSelector,<ax>       ;And free up the alias.
        jmp     short xfer_gdi_info
ENReturnInfo:
        mov     bx,cs
        mov     ds,bx
xfer_gdi_info:
        les     di,lpDevice             ;get the return area into ES:DI
        mov     si,InitSegOFFSET GDIInfoDataStructure
        mov     cx,SIZE GDIINFO         ;get nbr of bytes to move in CX
        rep     movsb                   ;do the move
        mov     ax,SIZE GDIINFO         ;Return the size.
ENFirstPassDone:
        jmp     ENExit                  ;and we're done


public  ENFinalInit
ENFinalInit:
        assumes ds,Data
        test    eFlags,BOARDERROR       ;did TigaHardwareEnable ?
        jz      board_did_init
        jmp     abort
board_did_init:
        or      eFlags,FIRSTTIMEFLAG    ;Set flag for future enable calls
;----------------------------------------------------------------------------;
; Fill in pDevice structure                                                  ;
;----------------------------------------------------------------------------;
        cCall   AllocCSToDSAlias,<cs>   ;get a data segment alias for cs
        mov     es,ax                   ;es has this code segment
        assumes es,InitSeg
        mov     ax,eHRes                ;get Hres and save in pDevice
        mov     es:[physical_device.bmWidth],ax
        mov     ax,eVRes                ;get Vres and save in pDevice
        mov     es:[physical_device.bmHeight],ax
        mov     ax,ePSize               ;get PSIZE                     
        mov     es:[physical_device.bmBitsPixel],al
        mov     ax,ScreenSelector       ;get the address of memory
        mov     word ptr es:[physical_device.bmType],ax
        mov     ax,word ptr eOffset
        mov     word ptr es:[physical_device.bmBits+0],ax
        mov     ax,word ptr eOffset+2
        mov     word ptr es:[physical_device.bmBits+2],ax
        mov     ax,ePitch
        mov     word ptr es:[physical_device.bmWidthBytes],ax
        mov     ax,es                   ;save a copy of the alias.
        les     di,lpDevice             ;we need to put our PDEVICE
        push    ds                      ;Save original DS, and use the alias
        mov     ds,ax                   ;we generated earlier.
        lea     si,physical_device      ;DS:SI --> physical device to copy
        mov     cx,SIZE BITMAP          ;Set move count, and do the move.
        rep     movsb                   ;init passed device block
        mov     ax,ds                   ;Release the alias now, after using 
        pop     ds                      ;  it, and retreive the correct DS.
        assumes ds,Data                 ;
        cCall   FreeSelector,<ax>       ;Now free up the selector.
        assumes es,nothing              
ENFIGoodExit:
if      reset_io_traps
        test    is_protected,WINP       ;will be set if in protected mode
        jz      phys_enable_ok          ;not in protectde mode
        mov     ax,STOP_IO_TRAP         
        int     2fh           
phys_enable_ok:
endif   ;reset_io_traps
        mov     ax,1                    ;return good
        jmp     short ENExit
abort:
        test    eFlags,DOSMODE6         ;q:In graphics mode
        jz      noVreset                ;n:Leave video alone
        xor     ax,ax                   ;y:Restore Text mode
        mov     al,DisplayModeSave      
        int     10h                     
noVreset:
        xor     ax,ax
public  ENExit
ENExit:
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif   ;trace_entries
cEnd

;------------------------------------------------------------------------;
;  Disable() -                                                           ;
;------------------------------------------------------------------------;
cProc   Disable,<FAR,PUBLIC>,<si,di>
        parmD   lpDevice
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_disable
        int     10h
        pop     ax
endif
        test    eFlags,BOARDERROR       ;q: are we spinning our wheels?
        jnz     TigaNotThere            ;y: skip all this

        assumes ds,Data
        push    0                               
        push    DisableBoard                    
        cCall   _dm_ret                 ;call engine disable
        add     sp,4                    ;fix the stack
        mov     ax,0                    ;Assume CPU mode is Real.
        test    is_protected,WINP       ;Jump if not protected mode.
        jz      @F                      
        mov     ax,1                    ;Reset the flag to show protected.
@@:
        push    ax                      ;Pass the Real/Protected parameter.
;
        push    0                       ;Pass 'previous mode' parameters.
        push    0                       
        cCall   _set_videomode          ;Set the previous TIGA mode.
        add     sp,6                    ;Fix the stack.
        and     eFlags,not TIGA_VIDEO_ENABLED
if      reset_io_traps
        test    is_protected,WINP       ;will be set if we are in prot mode
        jz      phys_disable_ret        ;we are in real mode
        mov     ax,START_IO_TRAP
        int     2fh                     ;start i/o trapping
phys_disable_ret:
endif   ;reset_io_traps
        and     eFlags,not TIGAENABLED  ;Show disabled.
if hook_2f
	mov	ax,ds
	mov	es,ax
	call    restore_int_2fh         ;unhook ourselves from INT 2FH
        and     eFlags,not INT2FHOOKED  ;clear hooked flag
endif   			        ;(ES & DS are destroyed by this)

TigaNotThere:
cEnd
;
dpXRate equ     1       ;horizontal MICKY to PIXEL ratio
dpYRate equ     2       ;vertical MICKY to PIXEL ratio
;
;------------------------------------------------------------------------;
;  Inquire() -                                                           ;
;------------------------------------------------------------------------;
cProc Inquire,<FAR,PUBLIC>,<di>
    parmD   lpCursorInfo
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_inquire
        int     10h
        pop     ax
endif
        assumes ds,Data
        les     di,lpCursorInfo         ;get address of CURSORINFO into ES:DI
        mov     ax,dpXRate              ;get horizontal MICKY to PIXEL ratio
        stosw                           ;into return string
        mov     ax,dpYRate              ;get vertical MICKY to PIXEL ratio
        stosw                           ;into return string
        mov     ax,4                    ;return nbr of bytes passed in AX
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd
;

;------------------------------------------------------------------------;
;  TIGAHardwareEnable() -                                                ;
;                                                                        ;
;  Returns: Numbers colors in SI                                         ;
;------------------------------------------------------------------------;
cProc TIGAHardwareEnable,<NEAR,PUBLIC>
cBegin
assumes ds,Data
        mov     ax,0                    ;Assume Real Mode.
        test    is_protected,WINP       ;Jump if not protected mode.
        jz      @F                      
        mov     ax,1                    ;Reset flag to show protected mode.
@@:
        push    ax                      ;Pass the CPU mode parameter.
        xor     ax,ax                   ;assume NO_INIT style (OldApp)
        test    eFlags,FIRSTTIMEFLAG    ;q: coming back from an OldApp?
        jnz     PushStyle               ;y: if so, don't INIT
        mov     ax,(CLR_SCREEN OR INIT OR NO_ENABLE)
PushStyle:
        push    ax                      ;Push style
        push    -1                      ;TIGA mode
        cCall   _set_videomode
        or      ax,ax                   ;q: set_videomode OK?
        jz      sv_fail                 ;n: may need to retry with new style
        add     sp,6                    ;Fix the stack.
        and     eFlags,not TIGA_VIDEO_ENABLED   ;TIGA video is not enabled
        jmp     short check_rev
sv_fail:
        test    eFlags,FIRSTTIMEFLAG    ;q: did we fail first time?
        jz      retry_enable            ;y: retry without NO_ENABLE specified
        add     sp,6                    ;Fix the stack from previous call
        jmp     TigaFailed              
retry_enable:
        add     sp,4                    ;keep CPU mode parm on stack
        mov     ax,(CLR_SCREEN OR INIT)
        push    ax                      ;Push style
        push    -1                      ;TIGA mode
        cCall   _set_videomode
        add     sp,6                    ;Fix the stack.
        or      ax,ax                   ;q: set_videomode OK this time?
        jz      TigaFailed              ;n: indicate set_videomode failure
        or      eFlags,TIGA_VIDEO_ENABLED
;
check_rev:
        test    eFlags,FIRSTTIMEFLAG    
        jnz     TigaOk
        cmp     eTigaRev,MINREV         ;Check the CD rev level
        jge     RevCheckDone
        mov     bx,DataOFFSET error_rev
        mov     dx,DataOFFSET wait_continue
        call    print_error
RevCheckDone:
;  Enable video
        test    eFlags,TIGA_VIDEO_ENABLED   ;Don't enable video if already
        jnz     TigaOk                  ;in TIGA video mode.
        mov     ax,0                    ;assume real mode
        test    is_protected,WINP
        jz      @F
        mov     ax,1
@@:
        push    ax                      
        push    INIT_GLOBALS            ;Push style
        push    TIGA                    ;TIGA mode
        cCall   _set_videomode
        add     sp,6
        or      ax,ax
        jz      TigaFailed
        or      eFlags,TIGA_VIDEO_ENABLED
        jmp     short TigaOk
TigaFailed:
        mov     bx,DataOFFSET error_cd
        mov     dx,DataOFFSET wait_dos
        call    print_error
        or      eFlags,BOARDERROR       ;indicate error
        jmp     bad_the
TigaOk:
;------------------------------------------------------------------------;
;  Load windows engine (first time only)                                 ;
;------------------------------------------------------------------------;
        test    eFlags,FIRSTTIMEFLAG    ;q: coming back from an OldApp?
        jz      reload_engine           ;n: reload engine
        jmp     CallEnable              ;y: no need to reload engine
reload_engine:
        push    ds                      ;data segment
        push    OFFSET DirectoryPath    ;pointer to buffer
        push    144                     ;size of buffer
        cCall   GetSystemDirectory      ;get windows system dir path
        mov     dx, DataOFFSET DirectoryPath
        mov     cx,150                  ;find the end of the string
        mov     di,dx                   ;set up loop variables
loop1:
        cmp     BYTE PTR ds:[di], 0;    ;compare if end of string
        je      copystr                 ;if end jump out
        inc     di                      ;increment string pointer
        loop    loop1                   ;loop back
copystr:
        mov     ax, ds                  ;exchange segment values
        mov     es, ax                  ;for string function
        mov     si,DataOFFSET EngineName ;get rlm name
        mov     cx, sizename            ;load rlm name size
        rep     movsb                   ;append to string
        push    ds                      
        push    DataOFFSET DirectoryPath 
        cCall   _install_rlm            ;install windows engine
        add     sp,4                    
        or      ax,ax                   ;q: rlm installed ok?
        jz      rlm_ok                  ;y: continue...
        push    ds                      ;n: Check for engine in -l TIGA dir
        push    DataOFFSET EngineName + 1  ; skip the leading \
        cCall   _install_rlm            ;install windows engine
        add     sp,4                    
        or      ax,ax                   ;q: rlm installed ok?
        jz      rlm_ok                  ;y: continue...
        mov     bx,DataOFFSET error_rlm
fatal_tiga_error:
        mov     dx,DataOFFSET wait_dos
        call    print_error
        or      eFlags,BOARDERROR       ;n: indicate error
        jmp     bad_the
rlm_ok:
;---------------------------------------------------------------------
;  New code for 3.1. Read the system.ini file to see what fontsize 
;  has been installed
;---------------------------------------------------------------------
        mov     ax,1
if      BigRes
%out BigRes
        xor     ax,ax
        push    ds
        push    DataOFFSET AppName
        push    ds
        push    DataOFFSET KeyName
        push    ax
        push    ds
        push    DataOFFSET FileName
        cCall   GetPrivateProfileInt
endif
        mov     eFontSize,ax
;------------------------------------------------------------------------;
;  Call engine EnableBoard function. This function lets the 340 init     ;
;  itself and returns a structure of operation info (hres, etc) to us.   ;
;------------------------------------------------------------------------;
CallEnable:
        push    ds                             
        push    DataOFFSET InfoArray           
        push    InfoArrayLength                
        push    EnableBoard             
        cCall   _dm_pget                ;call 340:Enable
        add     sp,8                    ;fix the stack

;---------------------------------------------------------------------
; Verify TIGA is in a supported display mode
;---------------------------------------------------------------------
        cmp     ePSize,1
        jz      mode_supported
        cmp     ePSize,4
        jz      mode_supported
        cmp     ePSize,8
        jz      mode_supported
        mov     bx,DataOFFSET error_psize
        jmp     short fatal_tiga_error
mode_supported:

;------------------------------------------------------------------------;
;  Set our desired palette. Since color boards we can have a varying     ;
;  number of entries and a different palette for each color format       ;
;  altogether, we pre-fetch all parameters here. Mono board drivers      ;
;  may need to mod this if they have a palette, as we assume none and    ;
;  that color 0 is black and 1 is white.                                 ;
;------------------------------------------------------------------------;
        mov     si,2                    ;assume board is monochrome (2 clrs)
        cmp     byte ptr ePSize,1       ;q: were we right?
        jne     IContinue               ;n: must be color
        jmp     THEExit                 ;y: skip setting palette
IContinue:
        push    ds                      ;Use DS as ES.  
        pop     es              
        mov     WriteEnable,0ffh        ;Assume 256 colors
        mov     [SystemPaletteColors],NbrofSysColours  ;8 plane configuration
        cmp     byte ptr ePSize,8
        je      WriteEnableSet
;------------------------------------------------------------------------;
;  4 BPP - we must copy the 2nd set of eight colors over the extra       ;
;  colors used for palette manager devices. Note we also do this for     ;
;  the accel table.                                                      ;
;------------------------------------------------------------------------;
        cmp     Palette16Flag,0         ;mda - q: if this first pass?
        jnz     noadjust_4bpp           ;n: don't adjust palette again
        mov     Palette16Flag,1         ;make sure of only one execution
        mov     ax,DataOFFSET Palette
        add     ax,24                   ;8 system colors times 3 bytes each.
        mov     di,ax                   ;destination

        add     ax,12                   ;4 extra colors times 3 bytes each.
        mov     si,ax                   ;source

        mov     cx,12                   ;8 system colors times 3 bytes each.
        rep     movsw                   ;transfer data

        mov     cx,6                    ;4 extra colors times 3 bytes each.
        xor     ax,ax                   ;black color
        rep     stosw                   ;transfer data

        mov     ax,DataOFFSET ColorFlagTable
        add     ax,8                    ;8 entries times 1 byte each.
        mov     di,ax                   ;destination 

        add     ax,4                    ;4 extra colors times 1 byte each.
        mov     si,ax                   ;source

        mov     cx,4                    ;8 system colors times 1 byte each.(=4 words)
        rep     movsw                   ;transfer data

        mov     cx,2                    ;4 extra colors times 1 byte each (=2 words)
        xor     ax,ax                   ;black
        rep     stosw                   ;transfer data
noadjust_4bpp:
        mov     WriteEnable,0fh
        mov     [SystemPaletteColors],DefaultPalCol   ;make it the # of system colors
WriteEnableSet:
        mov     di,DataOFFSET PhysicalIndexTable
        xor     ax,ax                   ;let AX be our colour index
        mov     cx,ax                   ;CX=0
;  TMP CODE (what is this?)
        mov     dx,08080h
        mov     cl,[SystemPaletteColors] ;define all system colours
        shr     cx,1                    ;load only half the palette at a time
        mov     si,DataOFFSET Palette   ;now DS:SI points at our palette
        mov     bx,DataOFFSET TIGAPalette
        push    cx                      ;load the low intensity colors first
        call    LoadPaletteEntries
;
        sub     ax, ax
        pop     cx
        mov     al, WriteEnable
        inc     ax
        sub     ax, cx
;
        mov     bx,ax
        shl     bx,1
        shl     bx,1
        add     bx,DataOFFSET TIGAPalette
;
        call    LoadPaletteEntries      ;now load high intensity colors
THEPaletteCommon:
        push    0                       ;start index = 0
        cmp     ePSize,8                ;are we four or eight bpp
        je      its_eight               ;eight
        push    16                      ;number of entries = 16
        jmp     set_pal
its_eight:
        push    256                     ;number of entries = 256
set_pal:
        push    ds
        push    DataOFFSET TIGAPalette  ;push palette address
        cCall   SetPalette              ;set the palette
        cmp     ePSize,8
        je      it_eight
        mov     si,16                   ;store number of colors
        jmp     THEExit
it_eight:
        mov     si,256                  ;store number of colors
THEExit:
        and     eFlags,not BOARDERROR   ;indicate success
bad_the:
cEnd
;
;------------------------------------------------------------------------;
;  print_error() - print error message.                                  ;
;------------------------------------------------------------------------;
public print_error
print_error     proc    near
        test    eFlags,PRINTERROR
        jnz     abort_print
        or      eFlags,PRINTERROR
        push    dx                      ;Save key msg ptr
        push    bx                      ;Save error msg ptr
        test    eFlags,TIGA_VIDEO_ENABLED   ;q: is tiga video enabled?
        jz      video_ok                    ;n: no need to switch video
        ;----------------------------------------------------------------;
        ;   Switch from TIGA video mode to previous video mode so we     ;
        ;   can see error message                                        ;
        ;----------------------------------------------------------------;
        mov     ax,0                    ;Assume CPU mode is Real.
        test    is_protected,WINP       ;Jump if not protected mode.
        jz      @F                      
        mov     ax,1                    ;Reset the flag to show protected.
@@:
        push    ax                      ;Pass the Real/Protected parameter.
        push    0                       ;Pass 'previous mode' parameters.
        push    0                       
        cCall   _set_videomode          ;Set the previous TIGA mode.
        add     sp,6                    ;Fix the stack.
        and     eFlags,not TIGA_VIDEO_ENABLED
video_ok:
        mov     ax,3
        int     10h
        pop     dx
        mov     ah,9
        cCall   DOS3Call
        pop     dx
        cCall   DOS3Call
        mov     ah,8
        cCall   DOS3Call
        mov     ax,3
        int     10h
abort_print:
        ret
print_error     endp

;------------------------------------------------------------------------;
;  LoadPaletteEntries() -                                                ;
;------------------------------------------------------------------------;
LoadPaletteEntries  proc near
        cli                             ;totally disable interrupts while
ENPaletteLoadLoop:                      ;loading color palette
        push    ax                      ;save our colour index
        lodsw                           ;get red & green
        cmp     al,dl
        jne     RedOkay
        cmp     ah,dl
        je      SpecialGrey
NotSpecialGrey:
        mov     al,dh
RedOkay:
        cmp     ah,dl
        jne     GreenOkay
        mov     ah,dh
GreenOkay:
        mov     [bx],al
        inc     bx
        mov     [bx],ah
        inc     bx
        lodsb                           ;get blue
        cmp     al,dl
        jne     BlueOkay
        mov     al,dh
BlueOkay:
        mov     [bx],al
        inc     bx
        mov     byte ptr [bx],0
        inc     bx
;
        pop     ax                      ;restore saved counter
        stosb                           ;store the associated physical index
        inc     ax                      ;bump to next colour
        loop    ENPaletteLoadLoop
        sti                             ;restore interrupts
        ret
SpecialGrey:
        cmp     [si],dl
        jne     NotSpecialGrey
        mov     dh,dl
        dec     dx
        jmp     short RedOkay
LoadPaletteEntries  endp
sEnd            InitSeg
end
