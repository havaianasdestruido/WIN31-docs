;******************************************************************************
;
; NAME: HWSETUP.ASM
;
; FUNCTION: To setup the XGA display hardware in Enhanced Graphics mode
;           for the WINDOWS display environment.
;
; CHANGE HISTORY:
;
;   <01<   RJN      20/3/90      Save screen buffer initialisation
;   <02<   RJN      20/3/90      Set up bitmap width in device structure
;   <03<   GT       28/3/90      Read info from the WIN.INI file
;   <20<   GT       30/3/90      RJN Fixed Palette
;   <04<   RJN      03/4/90      Added conditional Windows3 statements
;   <05<   RJN      04/4/90      Corrected Int 10h, and added keyboard setup
;   <06<   GT       05/4/90      Set CursorTurnedOn to false initially
;   <07<   GT       05/4/90      Set ColourMonitor according to monitor type
;   <08<   GT       09/4/90      Keyboard code moved to handle full screen DOS
;   <09<   RJN      10/4/90      Enhanced flexibility in monitor set up
;   <10<   RJN      11/4/90      Allow INIT segment to be discardable
;   <P005< GT       19/4/90      Fix to work with latest ADF
;   <P003< RJN      19/4/90      Fix to close down on 512K cards
;   <D31<  MWC      17/5/90      Vdd Code Needs Driver Co-operation
;   <P085< MWC      25/5/90      Fix wibbly on secondary monitor on startup
;   <P060< GT       30/5/90      We can't support fixed palette: causes problems
;   <D33<  PRH       4/6/90      Save/restore 32-bit regs at entry and exit
;   <P106< PRH       7/6/90      Change logical pixels to 96 for 640x480 res,
;                                 (Windows Setup uses this to select fonts)
;                                 (for WIN.INI.)
;   <P146< RJN      12/7/90      Change colourpreferred to colorpreferred
;   <P086< RJN      18/7/90      Add code to disable to clean up fs/gs on exit
;          MOH       8/30/91     Changed ewayid check to allow new cards
;   <KJE01> KJE     09/16/91     Change syntax of setting XGA resolution.
;   <P0039< OPG     25Sep91      GDIINFO that we passed to Windows is kept in
;                                GdiInfoData for subsequent request.
;                                GdiInfoSetup is TRUE after GdiInfoData has been
;                                updated.
;
;   <KJE03> KJE     11Nov91      DMQS (Display Mode Query/Set) services added
;                                 for XGA hardware initialization.
;
;   <KJE04> 12Dec91 Added resolution preferred checking for 4 Bits Per Pel
;                   mode on a 1024x768 resolution display with 0.5 meg VRAM.
;                   This is needed for the inplementation of loading a
;                   different color table for the 4BPP mode to avoid massive
;                   flickering with dithered colors.
;
;******************************************************************************
Name    HWSETUP
page    60,132
.286

include Cmacros.inc
include Xmac.inc
include Xequ.inc
include Xdata.inc
include DMQSData.inc

incDevice = 1
include XGdiDefs.inc

NoSupport    equ  0       ; Indicates Unsupportable Option
EndOfSubList equ  0       ; Indicates Final Entry In A List
EwayId       equ  0D88FH  ; Not So Sure This Belongs To Me ; MOH

MonEntry   struc         ; This Struct Is Owned By The Code Segment
MonPref    db  ?         ; It Describes A Row Of The 'Primary Info'
MonColour  db  ?         ; Table. It Lives In The Code Space.
MonInfoPtr dw  ?         ; <10< So It Is Set Up At Compile Time, And
MonEntry   ends          ; Should Not Be Altered At Run Time!

HwInfo     struc         ; This Struct Is Owned By GetHardwareConfig
HwSlot     dw  ?         ; It Lives On The Runtime Stack
HwSize     dw  ?         ; And Is Visable To GetMemCapacity
HwMonTab   dd  ?
HwInfo     ends
HwInfoLen  equ size HwInfo

; NB. The following structure is duplicated in HWCOPY.ASM
PhyDevInfo struc                                ; <09<
PdiVramSize    dw ?                             ; <09<
PdiPelsPerInch dw ?                             ; <09<
PdiHorzSize    dw ?                             ; <09<
PdiVertSize    dw ?                             ; <09<
PdiLogicalPels dw ?                             ; <09<
PdiHorzRes     dw ?                             ; <09<
PdiVertRes     dw ?                             ; <09<
PdiBitsPixel   dw ?                             ; <09<
PhyDevInfo ends                                 ; <09<

sBegin DATA                                     ;<P0039<
GdiInfoSetup db FALSE                           ;<P0039<
externW GdiInfoData                             ;<P0039< Define in HWCOPY.ASM
sEnd                                            ;<P0039<

createSeg  _INIT,InitSeg,word public,CODE
sBegin  InitSeg
.386
assumes cs,InitSeg
assumes ds,Data
assumes es,nothing

externNP CopyGDIinformation                     ; <09< in hwcopy
externNP FixupGDIinformation                    ; <09< in hwcopy

externFP CrtcInit                               ; <09< in hwcrtc
                                                ; <D31< changed to FAR

externNP LUTinit                                ; <09< in tbinit
externFP SetPalette                             ; <09< in tbinit
;externFP ReadPalette                             ;   < in tbinit

;******************************************************************************
; Extern definitions for DMQS services
;******************************************************************************
include dmqsinit.inc

IF WIN3                                         ; <04<
externA  ScreenSelector
externNP hook_int_2Fh                           ; <D31< in sswitch
externNP restore_int_2Fh                        ; <D31< in sswitch
ENDIF                                           ; <04<

;;*****************************************************************************
;;*****************************************************************************
;;**    Lay Out The Data For All Valid Configurations                        **
;;*****************************************************************************
;;*****************************************************************************
                                                               ; <09<
Mon_8503   PhyDevInfo <2, 73, 210, 157,  96,  640, 480, 8>     ;<P106< 512K up
           PhyDevInfo <1, 73, 210, 157,  96,  640, 480, 4>     ;<P106< 256K
           PhyDevInfo <EndOfSubList>

Mon_8507   PhyDevInfo <4, 73, 360, 270, 120, 1024, 768, 8>     ; 1Meg and above
           PhyDevInfo <2, 73, 360, 270, 120, 1024, 768, 4>     ; 512K
           PhyDevInfo <1, 73, 360, 270,  96,  640, 480, 4>     ;<P106< 256K
           PhyDevInfo <EndOfSubList>

Mon_8512   PhyDevInfo <2, 73, 210, 157,  96,  640, 480, 8>     ;<P106< 512K up
           PhyDevInfo <1, 73, 210, 157,  96,  640, 480, 4>     ;<P106< 256K
           PhyDevInfo <EndOfSubList>

Mon_8514   PhyDevInfo <4, 92, 280, 210, 120, 1024, 768, 8>     ; 1Meg and above
           PhyDevInfo <2, 92, 280, 210, 120, 1024, 768, 4>     ; 512K
           PhyDevInfo <1, 92, 280, 210,  96,  640, 480, 4>     ;<P106< 256K
           PhyDevInfo <EndOfSubList>

Mon_8515   PhyDevInfo <4, 104, 252, 190, 120, 1024, 768, 8>    ; 1Meg and above
           PhyDevInfo <2, 104, 252, 190, 120, 1024, 768, 4>    ; 512K
           PhyDevInfo <1, 104, 252, 190,  96,  640, 480, 4>    ;<P106< 256K
           PhyDevInfo <EndOfSubList>


; <10< To allow this segment to be discardable, we cannot afford to
; <10< contain segment data in this table. Instead, since the
; <10< table is in the code segement cs is used to access it.
; <10< NoSupport is defined as zero, hence this table MUST not be at the
; <10< top of this segment

monitor_id_table:
;                <Pref,Colour,PdiPtr   >
Type_0  MonEntry < 0,  false, NoSupport>        ; 0000 - ?
Type_1  MonEntry < 0,  false, NoSupport>        ; 0001 - ?
Type_2  MonEntry < 0,  false, NoSupport>        ; 0010 - ?
Type_3  MonEntry < 0,  false, NoSupport>        ; 0011 - ?
Type_4  MonEntry < 0,  false, NoSupport>        ; 0100 - ?
Type_5  MonEntry < 0,  false, NoSupport>        ; 0101 - ?
Type_6  MonEntry < 0,  false, NoSupport>        ; 0110 - ?
Type_7  MonEntry < 0,  false, NoSupport>        ; 0111 - ?
Type_8  MonEntry < 0,  false, NoSupport>        ; 1000 - ?
Type_9  MonEntry < 1,  false, Offset Mon_8507 > ; 1001 - 8507/8604 (mono)
Type_10 MonEntry < 4,  true , Offset Mon_8514 > ; 1010 - 8514      (colour)
Type_11 MonEntry < 3,  true,  Offset Mon_8515 > ; 1011 - 8515      (colour)
Type_12 MonEntry < 0,  false, NoSupport>        ; 1100 - ?
Type_13 MonEntry < 0,  false, Offset Mon_8503 > ; 1101 - 8503      (mono)
Type_14 MonEntry < 2,  true,  Offset Mon_8512 > ; 1110 - 8512/13   (colour)
Type_15 MonEntry < 0,  false, NoSupport> ; 1111 - No Monitor

NoMonitor equ 1111B

;*****************************************************************************
;*****************************************************************************
;**    Now We Lay Out The Procedures Required To Configure The              **
;**    ExpressWay Board Ready For Windows                                   **
;*****************************************************************************
;*****************************************************************************

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   EnablePlanar,,<dx,ax>
cBegin
        mov     dx,94h                  ; Planar setup register
        mov     al,0dfh                 ;
        out     dx,al                   ; Tell The Hardware
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   DisablePlanar,,<dx,ax>
cBegin
        mov     dx,94h                  ; Planar setup register
        mov     al,0ffh                 ;
        out     dx,al                   ; Tell The Hardware
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   LoadPosReg,,<dx>
        ParmW   ByteRequired
cBegin
        mov     dx,100h                 ; Set The PC_Addr Base
        add     dx,ByteRequired         ; Add In The Byte Required
        in      al,dx                   ; Do The Requisit Read
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   EnableSlot,,<es,ax,bx>
        ParmW   SlotId
cBegin
        mov     bx,SlotId               ; Set te Id
        mov     ax,0c401h               ; POS Request Enable
        int     15h                     ; from Systems Services BIOS
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   DisableSlot,,<es,ax,bx>
        ParmW    SlotId
cBegin
        mov     bx,SlotId               ; Set the Id
        mov     ax,0c402h               ; POS  Request Disable
        int     15h                     ; from Systems Services BIOS
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   EnableEway
cBegin
        mov        al,0                 ; Switch Off Eway Interupts
        IoRegWrite int_enable,al        ;
        mov        al,native_mode       ; We Intend To Go Native
        IoRegWrite op_mode,al           ; Set the new mode
        mov        al,1                 ; Want To Map Window To 0xA000:0
        IoRegwrite pc_vram_window_ctl,al ; Open The Window

        mov        ah,0h                    ; <P003< Set palette mask
        mov        al,palette_mask          ; <P003< to blank screen
        ioregwrite index,ax                 ; <P003< until CRTC setup

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   ClearScreen,<FAR,PUBLIC>        ; <D31< Went Public
cBegin
        memregbase                      ; get access to hardware
        waitshort                       ; wait for not busy

        memregwrite     fg_colour,0     ; this is black
        memregwrite     mix.foreground,overpaint_mix

        mov     ax,[ScreenWidth]        ; set width to full screen
        dec     ax                      ;
        memregwrite     dim1,ax         ;
        mov     ax,[ScreenHeight]       ; set height to full screen
        dec     ax                      ;
        memregwrite     dim2,ax         ;
        memregwrite     dest_map,0      ; start at 0 x and y
                                        ; pixop is blit using fg colour
        memregwrite     pixel_op,08118000h

        waitshort                       ; <P003< wait for not busy

        mov          al, palette_mask   ; <P003< set palette mask up
        mov          ah, [WriteEnable]  ; <P003<
        ioregwrite   index, ax          ; <P003<

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   PosCalcs,,<ds,ax,bx,cx>
cBegin

        cCall   LoadPosReg <2>          ; Load Pos Byte 1 from Pos Register 2
        mov     cl,al                   ; Save It Away
        and     al,0eh                  ; Mask unwanted bits
        shl     al,3                    ; Move to top nibble
        mov     ah,21h                  ; ax now has I/O base address
        mov     IoRegBase,ax
;
;/* - Calculate the base of the Memory mapped registers
;
        mov     ebx,0c1c00000h          ; Set Linear Address Base
        xor     eax,eax                 ; Clean eax
        mov     al,cl                   ; Recover Pos Reg 2
        and     al,0F0h                 ; Obtain ROS Addr from saved cl
        shl     eax,3                   ; Shift relative to page base
        and     cl,0Eh                  ; Obtain the IODA from cl using Mask
        or      al,cl                   ; Augment eax with result
        shl     eax,18                  ; Shift into position
        or      ebx,eax                 ; Combine To Form final address
        mov     MemRegBaseAddr,ebx      ; Save For Later


IF WIN3                                 ; <04<
;
;/* - Does Windows Support int 31h Handler (i.e. Are We In Protect Mode)?
;
        mov     ax,1686h                ; Load Request
        int     2Fh                     ; Ask Windows To Help
        mov     Win31HServOk,ax         ; Record Result
;
;/* - Do We Need To Convert MemRegBaseAddr ?
;
        test    ax,ax                   ; Test The Previous Result
        jnz     NoConversionReqd        ; Jump Over If In Real Mode
        shr     ebx,16                  ; Move Segment Down To Bx
        mov     ax,2                    ; Function : Segment To Selector
        int     31H                     ; Call Windows Handler
        mov     Word Ptr MemRegBaseAddr+2,ax ; Insert Required Selector
NoConversionReqd:
ENDIF                                   ; <04<
;
;/* -Calculate the address of VRAM in Eway space
;
        xor     ebx,ebx                 ; Clear Out Rubbish
        cCall   LoadPosReg <4>          ; Read Pos Register 4
        mov     bl,al                   ; Place In Situ
        and     bl,0feh                 ; Kill VE bit
        shl     bx,3                    ; <P005< Make room for IODA
        cCall   LoadPosReg <2>          ; Load Pos Reg 2
        and     al,0eh                  ; Mask IN IODA
        or      bl,al                   ; Put together
        shl     ebx,21                  ; Scale To 4 MegaByte Boundry
        mov     VRamBase,ebx            ; Save For Later
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
;/* - Routine To Find The Memory Capacity, In Terms Of 256K pages
cProc   BlitMemory,,<ds,gs,cx>
cBegin

        mov             EwayMode,ax           ; Set Eway Mode For Disable
        cmp             ax,vga_mode           ; Is Target In Vga Mode ?
        jne             SizeMemory            ; No, Then Size Memory Up Directly

        mov             ax,0F00H              ; <05< Else Get Current VGA state
        int             10H                   ; From The BIOS Service
        mov             VgaState,ax           ; Save The State For Later Disable

SizeMemory:
        mov     ax,3                        ;<P085< Set Mode 3 on the VGA
        int     10h                         ;<P085<  secondary monitor

IF WIN3                                           ; <04<
        mov             VramWindow,ScreenSelector ; Save Vram Window Co-ords
ELSE                                              ; <04<
        mov             VramWindow,0A000h         ; Save Vram Window Co-ords
ENDIF                                             ; <04
        cCall           EnableEway                ; Get Eway 'Going'

        push            VramWindow            ; <04< Ready gs to address window
        pop             gs                    ;
        mov             al,1                  ; Want To Map Window To 0xA000:0
        ioregwrite      pc_vram_window_ctl,al ; Open The Window
        mov             al,3                  ; First Page Of Note
        mov             cx,8                  ; Set Search Limit (~2 Meg)
        push            cx                    ; Save For Later
BlitLoop:
        ioregwrite      pc_vram_indx,al       ; select 64K Page
        add             al,4                  ; Next Page Of Interest
        mov             bh,Byte Ptr gs:[0FFFEH];
        mov             Byte Ptr gs:[0FFFEH],0A5h
        mov             Byte Ptr gs:[0],0
        cmp             Byte Ptr gs:[0FFFEH],0A5h
        jne             BlitEndLoop
        mov             Byte Ptr gs:[0FFFEH],05Ah
        mov             Byte Ptr gs:[0],0
        cmp             Byte Ptr gs:[0FFFEH],05Ah
        jne             BlitEndLoop
        mov             Byte Ptr gs:[0FFFEH],bh
        loop            BlitLoop              ; Play it again
BlitEndLoop:
        pop             ax                    ; Restore Upper Limit
        sub             ax,cx                 ; Calculate Number Pages Found
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   GetMonitorType
cBegin
; /*
; /*  - Twiddle With The Ports To Get Eway Mode (Vga/Native)
; /*
        ioregread  al,op_mode           ; Read Result In
        test       al,04                ; Test For Native Bit
        mov        ah,native_mode       ; Assume Native Mode
        jnz        FoundMode            ; If Ok Then Jump Over Correction
        test       al,01                ; Test For Vga Address Decoding
        jz         FoundMode            ; If None Jump Over Correction
        mov        ah,vga_mode          ; So, Eway Is In Active Vga Mode
FoundMode:
;       jmp        LoadMonitorType      ; <09< Put this back in if you
;                                       ; <09< want to run on Eway2
;
; /*  - Make Sure We Will Use Eway 3 And Above
;
        mov        al,system_id         ; First Determin The System Id
        ioregwrite index,al             ; By Requesting It From Eway
        ioregread  al,dataio            ; And Reading Back The Result
        shr        al,4                 ; We Only Want Top Nibble
        cmp        al,3                 ; Compare With Express Way 3
        jge        LoadMonitorType      ; If Less Than That, Dont Bother
        mov        al,NoMonitor         ; Set An 'Error' Up
        jmp        GMT_Exit             ; Times Up
; /*
; /*  - Twiddle Around To Get The Monitor Id Byte
; /*
LoadMonitorType:
        mov        al,monitor_id        ; Set The Request
        ioregwrite index,al             ; Make The Request
        ioregread  al,dataio            ; Read Result In
        and        al,0FH               ; Throw Away Unwanted Information
        or         al,08H               ;

GMT_Exit:
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   EwayInPlanarSetUp
cBegin
        cli                             ; Disable Interupts
        cCall EnablePlanar              ; Tweak The Hardware To Talk Planar
        cCall LoadPosReg  <0>           ; Load System ID LS into al
        mov   ah,al                     ; Move It Up        into ah
        cCall LoadPosReg  <1>           ; Load System ID MS into al

        and   ax, 0FCFFh                ; MOH allow future cards
        cmp   ax,EwayId                 ; Look For Eway Presence
        jne   EwayNotPresent            ; Jump Out If Not There
        cCall PosCalcs                  ; SetUp I/O Base Addresses
        cCall DisablePlanar             ; Relax Planar Setup
        sti                             ; Enable Interupts
        call  GetMonitorType            ; Find Monitor Type
        jmp   WorkNowDone               ; And Exit

EwayNotPresent:
        cCall DisablePlanar             ; In Either Event Relax Planar Setup
        sti                             ; Re-Enable Interupts
        mov   al,NoMonitor              ; Tell Caller It Is Not There

WorkNowDone:
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   SearchSlots
cBegin
NextSlot:
        cCall   EnableSlot  <cx>        ; Enable The Slot
        cCall   LoadPosReg  <0>         ; Load System ID LS into al
        mov     ah,al                   ; Save It
        cCall   LoadPosReg  <1>         ; Load System ID MS into al
        and     ax, 0FCFFh              ; MOH allow future cards
        cmp     ax,EwayId               ; look for expressway ID
        je      EwayFoundInSlot         ; if found, break out of loop
        cCall   DisableSlot <cx>        ; Shut Slot Down
        loop    NextSlot                ; Loop Again
        mov     ah,NoMonitor            ; Set Error Code
        jmp     SlotStuffDone           ; And Exit Code
EwayFoundInSlot:
        cCall   PosCalcs                ; Calculate Base Positions
        cCall   DisableSlot <cx>        ; Done With the Slot
        cCall   GetMonitorType          ; Get Monitot Information
SlotStuffDone:
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   GetMemCapacity,,<fs>
        LocalD  VBase
        LocalW  IBase
        LocalD  RBase
        LocalW  MonTabInfo
        LocalW  EWeighMode                      ; Sorry About Spelling!
        LocalW  BestSlot
        LocalB  BestMonitor
cBegin
        mov     ax,-1                           ; Set Ax To Zilch
        mov     BestSlot,ax                     ; To Init Best Slot Choice
        mov     EWeighMode,native_mode          ; No Vga Detected Yet

        cCall   EwayInPlanarSetUp               ; First Look At Planar Setup
        cmp     al,NoMonitor                    ; Did We Locate Anything?
        je      IsNotPlanar                     ; Then Deal With It As Such
        mov     cx,0                            ; Set Slot Id
        Call    ChooseBest                      ; Make A Note For Choice
IsNotPlanar:
        mov     cx,10                           ; <P003< Set Max Slots To Search
LookForMoreEways:
        cCall   SearchSlots                     ; Maybe it is in a slot
        jcxz    NoMoreEways                     ; Are Slots Exhausted?
        call    ChooseBest                      ; No, Then Make A Note In Choice
        loop    LookForMoreEways                ; Look At Remaining Slots

NoMoreEways:                                    ; Slots Now Exhausted
        cmp     BestSlot,-1                     ; Did We Find Anything At All?
        jne     SuckCess                        ; Yep, All's Well
;
;/* - If We Get Here Then The Rotten Thing Wasn't Located
;      ===========================================
;      !DO SOMETHING TO CATER FOR A SERIOUS ERROR!
;      ===========================================
        mov     ax,-1                           ; Indicate Failure
        jmp     WorkComplete                    ; Goto Exit (Don't Collect œ200)
                                                ;
SuckCess:

        mov     eax,RBase                       ; Restore MemRegBaseAddr
        mov     MemRegBaseAddr,eax              ; Bung It Back
        mov     eax,VBase                       ; Restore VramBase
        mov     VramBase,eax                    ; Hammer It In
        mov     ax,IBase                        ; Restore IoRegBase
        mov     IoRegBase,ax                    ; Squeeze It In

        mov     ax,EWeighMode                   ; Recover Target Eway Mode
        cCall   BlitMemory                      ; Ok To Find Memory Size
        mov     si,MonTabInfo                   ; Note Table Entry
WorkComplete:
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
ChooseBest Proc Near

        cmp  al,NoMonitor                       ; <P003< Ignore cards with no
        je   DoneChoosingBest                   ; <P003< monitor
        push ax                                 ; Save Ax
        xor  ah,ah                              ; Dispose Of Mode Info For A Mo
        imul ax,size MonEntry                   ; Scale Monitor Id Up
        mov  si,offset monitor_id_table         ; Load Monitor Info Table
        add  si,ax                              ; Add In Scaled Amount
        pop  ax                                 ; Restore Mode
        mov  al,cs:[si].MonPref                 ; Translate To Weighted Value

        cmp  BestSlot,-1                        ; Is Best Slot 'Rubbish'
        jne  ChallengeBest                      ; No, Then Look For 'Better'
        call FoundBetterChoice                  ; Save Details
        cmp  ah,vga_mode                        ; Is Eway In Vga Mode
        jne  DoneChoosingBest                   ; No Then We're Done
        mov  EWeighMode,vga_mode                ; Otherwise Set A pretty flag
        jmp  DoneChoosingBest                   ; Completed Task

ChallengeBest:
        cmp  ah,vga_mode                        ; Is 'New' Eway In Vga Mode?
        je   DoneChoosingBest                   ; Yes, Then Forget It
        cmp  EweighMode,vga_mode                ; No, Then Is The Vga Flag Set?
        je   SwapForNativeMode                  ; We Prefer To Use Native Eways

CompareMonitors:
        cmp  al,BestMonitor                     ; Is New Mointor 'Better'
        jle  DoneChoosingBest                   ; No, Then Exit
        call FoundBetterChoice                  ; Save Details
        jmp  DoneChoosingBest                   ; Then Exit The Procedure

SwapForNativeMode:
        mov  EWeighMode,native_mode             ; Reset Vga Flag
        call FoundBetterChoice                  ; Save Details
DoneChoosingBest:
        ret
ChooseBest EndP

;******************************************************************************
; FUNCTION
;******************************************************************************
FoundBetterChoice Proc Near

        mov  BestSlot,cx                        ; Save Better Slot
        mov  BestMonitor,al                     ; Save Better Monitor
        mov  MonTabInfo,si                      ; Save Better Table Index


        push    ax                      ; <07< VIP!!
        push    fs                      ; <07<
        mov     ax, Seg ColourMonitor   ; <07<
        mov     fs, ax                  ; <07<
        mov     al, cs:[si].MonColour   ; <07< Set variable according to monitor
        mov     fs:ColourMonitor, al    ; <07< type: assumes ds access
        pop     fs                      ; <07<
        pop     ax                      ; <07<

        push eax
        mov  eax,MemRegBaseAddr                 ;
        mov  RBase,eax                          ; Save PosCalcs MemRegBase
        mov  eax,VramBase                       ;
        mov  VBase,eax                          ; Save PosCalcs VramBase
        mov  ax,IoRegBase                       ;
        mov  IBase,ax                           ; Save PosCalcs IoRegBase
        pop  eax
        ret
FoundBetterChoice EndP

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc   GetHardwareConfig <NEAR,PUBLIC>,<ds,es,si,di>
        ParmD   pInfoPtr                    ; Returns A Pointer To Data Struct
cBegin
        les     di,pInfoPtr                 ; Load Address Of OutPut Value
        mov     DWord Ptr es:[di],0         ; Set It To Zilch, Justin Case
;                                           ;                  (Who's He?)
;/* - First Decide How Much Memory Is Available
;
        cCall   GetMemCapacity              ; Get The Number Of 256K Pages
        cmp     ax,0                        ; Do We Have Any?
        je      SupportFailure              ; No, Then We Have Failed

        mov     di,cs:[si].MonInfoPtr       ; <10< load ptr to mon table
        or      di,di                       ; <10< check if zero entry
        jz      SupportFailure              ; <10< must be unsupported monitor


          ; <10< Search table for current monitor, looking for adapter
          ; <10< VRAM size
MatchVram:
        cmp     cs:[di].PdiVramSize,EndOfSubList  ; <10< Check for end of table
        je      SupportFailure              ; <10< If so then fail
        cmp     ax,cs:[di].PdiVramSize      ; <10< Else
        jae     FoundMatch                  ; <10< Found correct VRAM entry
        add     di,size PhyDevInfo          ; <10< Next VRAM entry for mon
        jmp     MatchVram                   ; <10<


FoundMatch:
        push    ds                          ; BEWARE : ASSUME DS:DATA INVALID
        lds     si,pInfoPtr                 ; Load The Output Parm Pointer
        mov     ds:[si],di                  ; Set The PdiInfo Offset
        mov     ds:[si+2],cs                ; <10< Set PdiInfo Segment
        pop     ds                          ; Restore ds
        mov     ax,0                        ; Indicate Success
        jmp     Complete                    ; And Exit


SupportFailure:
        mov     ax,-1                       ; Indicate We Failed
Complete:
cEnd

;******************************************************************************
; <03< Extern pointer to Windows function to read from the WIN.INI file
;******************************************************************************
externFP GetProfileString              ; <03<
externFP GetPrivateProfileString       ;<KJE01> Added for XGA Resolution setting.

;******************************************************************************
; <03< Data stored in the code segment (not used once WIN.INI read in)
; <03< Used as 'tags' to search for in the WIN.INI file
; <03< NB Case INsensitive
;******************************************************************************

labelB PApplication                     ; <03< Heading nme looked for in WIN.INI
        db      'XGA_DISPLAY',0         ; <03< <KJE01>
                                        ; <03<
labelB PColourPreference                ; <03<
        db      'ColorPreferred',0      ; <03< <P0146<

labelB PResolutionKey                   ; <03< <KJE01>
        db      'XGA_Resolution',0      ; <03< <P0146< <KJE01>

labelB PResourcesKey                    ; <03< <KJE01>
        db      'XGA_Resources',0       ; <03< <P0146< <KJE01>

labelB PFixedPalette                    ; <03<
        db      'PaletteManager',0      ; <03<
                                        ; <03<
labelB DefColorString                   ; <03< Default:  'Don't want option'
        db     'N', 0                   ; <03<

labelB DefResolutionString              ; <KJE01> Default Resolution: 1024x768
        db     '2', 0                   ; <KJE01>

labelB DefResourcesString               ; <KJE04> Default Resources
        db     '0', 0                   ; The value of zero represents that the
                                        ; resource selection option is not
                                        ; defined in the INI file read.

labelB PrivateProfileName               ; <KJE01> File to contain XGA resolution
        db     'SYSTEM.INI', 0          ; <KJE01> preference settings.

;******************************************************************************
; NAME: ReadIniFile
;
; DESCRIPTION:
;
;    To read info the user places into the System Initialization files
;    SYSTEM.INI and WIN.INI and extract info from this, eg. desired
;    resolution etc...
;
; VARIABLES:
;
;    Variables are kept with code, since this segment is discardable
;
; ASSUMPTIONS:
;
;    There isn't much error checking on what the user types in!!
;
;******************************************************************************
cProc   ReadIniFile <NEAR, PUBLIC>, <ds, es, si, di>
   LocalW  sColourPref     ; <03< 'Y0' if user wants colour, else 'N0'
   LocalW  sFixedPalette   ; <03< 'Y0' if usr wants palette mgr, else 'N0'
   LocalW  sResPref        ; <KJE01>
cBegin

;******************************************************************************
; <03< Read if the user wants more colours, less resolution.
;******************************************************************************
      lea     di, sColourPref                 ; <03< Offset of colour string
      mov     cx, 2                           ; <03< Length of field + '0'
      mov     ax, OFFSET PApplication         ; <03<
      mov     dx, OFFSET PColourPreference    ; <03<
      mov     bx, OFFSET DefColorString       ; <03<

      cCall   GetProfileString ,<cs,ax,cs,dx, cs,bx,ss,di, cx >   ; <03<

      mov     al, byte ptr ss:[sColourPref]   ; <03<
      and     al, 11011111b                   ; <03< Convert result to UPPER
      mov     ColourPreferred, FALSE          ; <03< Usually prefer resolution
      cmp     al, 'Y'                         ; <03< IF user wants colours
      jne     CheckResolutionPreference       ; <03< THEN
      mov     ColourPreferred, TRUE           ; <03<

;******************************************************************************
; <KJE01> Check for a resolution preference setting.
;******************************************************************************
CheckResolutionPreference:

      farPtr  lpszSection,   cs, ax
      mov     ax, OFFSET PApplication

      farPtr  lpszKey,       cs, bx
      mov     bx, OFFSET PResolutionKey

      farPtr  lpszDefault    cs, cx
      mov     cx, OFFSET DefResolutionString

      farPtr  lpszProfile,   cs, dx
      mov     dx, OFFSET PrivateProfileName

      farPtr  lpszReturnRes, ss, di
      lea     di, sResPref

      cCall   GetPrivateProfileString, <lpszSection,lpszKey,lpszDefault,lpszReturnRes,2,lpszProfile>

      mov     al, byte ptr ss:[sResPref]
      mov     ResPreferred, RES_1024x768x16   ; Set default to HIGH Resolution.
      mov     ResourcesPreferred, HI_RESOLUTION_RESOURCES
                                              ; <KJE05> Set default resources.

      cmp     al, '1'                         ; IF user wants 640 X 480
      jne     CheckResourcesPreference        ; THEN

      mov     ResPreferred, RES_640x480x256   ; Set the global to indicate so.
      mov     ResourcesPreferred, LOW_RESOLUTION_RESOURCES
                                              ; <KJE05> Set Low Res resources.

;******************************************************************************
; <KJE05> BEGIN: Check for a device driver resource preference setting.
;******************************************************************************
CheckResourcesPreference:

      farPtr  lpszSection,   cs, ax
      mov     ax, OFFSET PApplication

      farPtr  lpszKey,       cs, bx
      mov     bx, OFFSET PResourcesKey

      farPtr  lpszDefault    cs, cx
      mov     cx, OFFSET DefResourcesString

      farPtr  lpszProfile,   cs, dx
      mov     dx, OFFSET PrivateProfileName

      farPtr  lpszReturnRes, ss, di
      lea     di, sResPref

      cCall   GetPrivateProfileString, <lpszSection,lpszKey,lpszDefault,lpszReturnRes,2,lpszProfile>

      mov     al, byte ptr ss:[sResPref]

      cmp     al, '1'
      jne     CheckForHiResResources

      mov     ResourcesPreferred, LOW_RESOLUTION_RESOURCES
                                              ; The User has chosen to use the
                                              ;  Low Resolution resources.
      jmp     FinishedCheckingPreferences

CheckForHiResResources:

      cmp     al, '2'
      jne     FinishedCheckingPreferences

      mov     ResourcesPreferred, HI_RESOLUTION_RESOURCES
                                              ; The User has chosen to use the
                                              ;  Hi Resolution resources.

;******************************************************************************
; <KJE05> END: Check for a device driver resource preference setting.
;******************************************************************************

FinishedCheckingPreferences:

      ;========================================================================
      ; <P060< OK we've taken the fixed palette option out altogether...
      ; <P060< because
      ; <P060< Needs a big lump of DIB conversion table code writing
      ; <P060< Standard windows doesn't work properly with it (moving icons)
      ; <P060< VGA and 8514 don't support this feature at all
      ;========================================================================

      mov     FixedPalette, FALSE       ; <P060< Default to palette manager
cEnd

;;*****************************************************************************
;;*****************************************************************************
;;**    Here Is The Entry Point From Windows                                 **
;;**    When It Has Called Enable To Sort Out The Hardware                   **
;;*****************************************************************************
;;*****************************************************************************
cProc   Enable,<FAR,PUBLIC>,<es,bx>    ;<D33< save of SI,DI by macro
        parmD   lpDevice
        parmW   Style
        parmD   lpDeviceType
        parmD   lpOutputFile
        parmD   lpData

        LocalD  pPdiStr
        LocalW  GdiSize
cBegin

        winentry                       ;<D33< save 32-bit regs
        assumes ds,Data
        mov     cx,Style               ; Get The Style

        cmp     cx, 0                  ; Test and jump
        jne     NoGDIInfoSetup
        jmp     InitBoard

NoGDIInfoSetup:

        cld                            ;<P0039<
        cmp     GdiInfoSetup, TRUE     ;<P0039< GDIINFO has been setup.
        jne     SetupGdiInfo           ;<P0039<
        mov     cx, size GDIINFO       ;<P0039<
        lea     si, GdiInfoData        ;<P0039<
        les     di, lpDevice           ;<P0039<
rep     movsb                          ;<P0039<
        mov     ax, size GDIINFO       ;<P0039<
        jmp     EnableExit             ;<P0039<

SetupGdiInfo:                          ;<P0039<

        ;======================================================================
        ; <03< Read data from the WIN.INI file & set FixedPalette
        ;======================================================================
        cCall   ReadIniFile            ; <03< <KJE 004>

        ;======================================================================
        ; START DMQS Service Code. <KJE03>
        ;======================================================================

;==============================================================================
;  !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! NOTE !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
;
; Patch to override the DMQS service call. Below code has been left in,
; however next line will jump over all of the DMQS services call.
;
;==============================================================================
jmp  DMQSNotSupported

        ;======================================================================
        ; Check for availablility of DMQS services and either obtain the
        ; hardware layout either by using the DMQS service, if available,
        ; or use the previous way, if not available.
        ;======================================================================
        mov     ax, 1D00h              ; Test for EBIOS service int 10h
                                       ;  availability.

        int     10h                    ; Issue the int 10h/1Dh DMQS service
                                       ;  call.

        cmp     al, 1Dh                ; Check if the INT 10 AH=1Dh
                                       ;  service is supportted. If it
                                       ;  is then AL will be 1Dh on return
                                       ;  from the service call.

        lea     ax, pPdiStr            ; Load Pointer To Output Structure.

        jne     DMQSNotSupported       ; EBIOS INT 10/1Dh service is not.

        ;======================================================================
        ; Initialize the XGA display hardware via the DMQS services
        ;======================================================================
        mov     DMQSIsSupported, TRUE  ; Set global flag for use in driver
                                       ;  later on.

        cCall   DMQSGetXGAConfig <ss,ax>
                                       ; Call DMQS setup to determine the BEST
                                       ;  XGA available on the system.

        cmp     ax, -1                 ; Check to see if we failed.

        je      GdiCopyFailed          ; No, then indicate that we have failed
                                       ;  in our attempt to find an XGA to
                                       ;  display on.

        cmp     ResPreferred, RES_640x480x256
                                       ; <KJE04>
        je      DMQSGetLowRes

        cmp     ResPreferred, RES_640x480x65536
                                       ; <KJE04>
        je      DMQSGetLowRes

        jmp     DMQSUseBestSelection

DMQSGetLowRes:

        cCall   DMQSGetLowResForBestXGA

DMQSUseBestSelection:

        lea     ax, VRamBase           ; Move to the segment portion of the
        add     ax, 2                  ;  address.

        lea     bx, IORegBase

        lea     cx, MemRegBaseAddr     ; Move to the segment portion of the
        add     cx, 2                  ;  address.

        cCall   DMQSSetXGAAddrBases <ds, ax, ds, bx, ds, cx, BestDMQSIndex>

        cCall   DMQSIsColorMonitor
        cmp     ax, TRUE
        jne     DMQSMonoFound

        mov     ColourMonitor, TRUE
        jmp     DMQSColourFound

DMQSMonoFound:

        mov     ColourMonitor, FALSE

DMQSColourFound:

        mov     VramWindow, ScreenSelector
                                       ; Initialize VRAM window coordinates
                                       ;  to use the selector provided by
                                       ;  WINDOWS.

        cCall   DMQSIsXGAInVGAMode <BestDMQSIndex>
        cmp     ax, TRUE
        je      DMQSXGAInVGAMode

        mov     EwayMode, NATIVE_MODE  ; Indicate that we are using an XGA
                                       ;  that originally was in Enhanced
                                       ;  Graphics Mode.
        jmp     DMQSGetMemRegBase

DMQSXGAInVGAMode:

        mov     EwayMode, VGA_MODE     ; Indicate that we are using an XGA
                                       ;  adapter that originally started off
                                       ;  in VGA emulation mode.
DMQSGetMemRegBase:

        ;======================================================================
        ; Determine if we need to convert the memory base segment value to
        ; a DPM (DOS Protect Mode) selector value.
        ;======================================================================
        mov     bx, WORD PTR MemRegBaseAddr + 2
        cCall   DMQSConvertSegToSel <bx>
        cmp     ax, 0
        je      SkipMemBaseConversion

        mov     WORD PTR MemRegBaseAddr + 2, ax
                                        ; Place computed selector into global
                                        ;  at the segment position (INTEL
                                        ;  format).
SkipMemBaseConversion:

        jmp     ConfigReturn

DMQSNotSupported:

        ;======================================================================
        ; Initialize the XGA display hardware without the DMQS services.
        ;======================================================================
        mov     DMQSIsSupported, FALSE ; Set global flag for use in driver
                                       ;  later on.

        ;======================================================================
        ; Load Pointer to Output Structure. DX must contain the pointer to
        ; the PDI structure before continuing any further, since routines
        ; later in this code will use the reference to this structure.
        ;======================================================================
        lea     ax, pPdiStr

        ;======================================================================
        ; END DMQS Service Code. <KJE03>
        ;======================================================================

        cCall   GetHardwareConfig <ss, ax>
                                       ; Find Configuration Details using
                                       ;  previous methods to DMQS.

        cmp     ax, -1                 ; Success ?
        je      GdiCopyFailed          ; No, Then Deal With It


ConfigReturn:

        mov     AssumeIndex, FALSE     ; <20<

        ;======================================================================
        ; Copy Out The Standard GDI information Structure
        ;======================================================================
        les     di, lpDevice           ; Load Pointer To "Output Table".

        cCall   CopyGDIinformation,<es,di>
                                       ; Copy The Table
        test    ax,ax                  ; Did We Copy Anything
        jz      GdiCopyFailed          ; No, then We Failed
        mov     GdiSize,ax             ; Note How Much Was Copied

        ;======================================================================
        ; Now Amend it as appropriate for our configuration using a Patch Proc.
        ;======================================================================
        push    ds                     ;<P0039< Save DS
        lds     si,pPdiStr             ; <09< Ptr into Monitor id table
        les     di,lpDevice            ; <09< Return parameter
        cCall   FixupGDIinformation    ; <09<

        ;======================================================================
        ;<P0039< Save the Fixuped GDIINFO back to GdiInfoData and
        ;<P0039< set GdiInfoSetup to TRUE.
        ;======================================================================
        mov     cx, size GDIINFO       ;<P0039<
        lds     si, lpDevice           ;<P0039<
        pop     es                     ;<P0039< ES -> DS
        lea     di, GdiInfoData        ;<P0039<
rep     movsb                          ;<P0039<
        push    es                     ;<P0039<
        pop     ds                     ;<P0039<
        mov     GdiInfoSetup, TRUE     ;<P0039<

        mov     ax,GdiSize             ; Exit with GDI size
        jmp     EnableExit

GdiCopyFailed:

        xor     ax,ax                  ; Exit with error return code
        jmp     EnableExit

        ;======================================================================
        ; This Is The Start Point For The Second Pass Of Enable
        ;======================================================================

Public InitBoard

InitBoard:

IF WIN3                                ; <08<
        call   hook_int_2Fh            ; <D31< Claim An Int 2F API
ELSE                                   ; <08<

Public SetKeyboard                     ; <08<

SetKeyboard:                           ; <08<

        push   es                      ; <08<
        mov    ax,0040h                ; <08< Access Bios segment
        mov    es,ax                   ; <08<
        mov    al,es:49h               ; <08< Get current setting
        mov    KbdByte,al              ; <08< to use in disable
        mov    byte ptr es:49h,6       ; <08< Set to 6
        pop    es                      ; <08<
ENDIF                                  ; <08<

        cCall  EnableEway              ; Get Eway 'Going'
        cCall  CrtcInit <0>            ; <D31< Hammer The CRT Controller
        cCall  ClearScreen             ; Clear The Screen to black
        cCall  LUTinit                 ; Set The Palette Translation Tab

                                       ; <D31< Moved Block Int HwCrtc
                                       ; Which Flags Sys Font Changed
                                       ; Etc Etc.

        ;======================================================================
        ; Set Up The PDevice Structure
        ;======================================================================
        les    si,lpDevice                  ; First Set The Signature
        mov    es:Word Ptr [si],02000H      ; To Good ol' 2000H

        mov    ax,ScreenWidth               ; Set The Max Width
        mov    es:Word Ptr [si].bmWidth,ax  ;
        mov    cl,3                         ; <02< Set the bitmap
        sub    cl,CardBitsPixel             ; <02< width in bytes
        shr    ax,cl                        ; <02<
        mov    es:[si].bmWidthBytes,ax      ; <02<
        mov    ax,ScreenHeight              ; And The Max Height
        mov    es:Word Ptr [si].bmHeight,ax

        mov    al,BitsPixel                 ; Also The Logical Bits/Pixel
        mov    es:Byte Ptr [si].bmBitsPixel,al

        mov    eax,VramBase
        mov    es:DWord Ptr[si].bmBits,eax  ; BEWARE This Is A Linear Address

        ;======================================================================
        ; Set The Completion Code
        ;======================================================================
        mov    ax,1

EnableExit:

        winexit                             ;<D33< restore 32-bit regs
cEnd

;;*****************************************************************************
;;*****************************************************************************
;;**    Here Is The Entry Point From Windows                                 **
;;**    When It Has Called Disable To Sort Out The Hardware                  **
;;*****************************************************************************
;;*****************************************************************************
assumes ds,nothing
cProc   Disable,<FAR,PUBLIC>                ;<D33< save of SI,DI by macro
        ParmD   lpDevice
cBegin
        winentry                        ;<D33< save 32-bit regs
        assumes    ds,Data                  ; ON Entry Ds -> Data

IFDEF   WIN3
        call       restore_int_2Fh          ; <D31< unhook 2F API
ENDIF

        mov        al,0                     ; Want To Close VRAM Window
        ioregwrite pc_vram_window_ctl,al    ;

        ioregwrite pc_vram_indx,al          ; <P003< Clear Vram window index
;
;       mov     si, DataOFFSET PalSaveBuf      ; MOH
;       cCall   SetPalette, < 0, 256, ds, si > ;

        cmp        EwayMode,vga_mode        ; Was Eway In Vga Mode Originally
        jne        NoDisableRequired        ; No, Then Don't Set It

        ioregwrite int_enable,al            ; <P003< Clear interrupt enables

        ioregwrite int_status,al            ; <P003< Clear interrupt status

        mov        ah,0ffh                  ; <P003< Set palette mask
        mov        al,palette_mask          ; <P003< to VGA default
        ioregwrite index,ax                 ; <P003<

        mov        ah,15h                   ; <P003< Prepare CRTC for reset
        mov        al,disp_mode1            ; <P003<
        ioregwrite index,ax                 ; <P003<

        mov        ah,14h                   ; <P003< Reset CRTC
        ioregwrite index,ax                 ; <P003<

        mov        ah,00h                   ; <P003< Clear display mode 2
        mov        al,disp_mode2            ; <P003< ready for VGA mode
        ioregwrite index,ax                 ; <P003<

        mov        ah,04h                   ; <P003< Set clock frequency
        mov        al,clock_sel             ; <P003< ready for VGA mode
        ioregwrite index,ax                 ; <P003<

        mov        ah,20h                   ; <P003< Load value BIOS expects
        mov        al,vert_sync_end         ; <P003< to find in this register
        ioregwrite index,ax                 ; <P003< when used by the VGA

        mov        al,vga_mode              ; <P003< Set into VGA mode
        ioregwrite op_mode,al               ; <P003<

        mov        al,1                     ; <P003< Enable as a VGA
        mov        dx,03C3h                 ; <P003<
        out        dx,al                    ; <P003<

        mov        ax,VgaState              ; set mode through bios call
        xor        ah,ah                    ; Clear ah To Set BIOS Function
        int        10h                      ; Set Eway Back To Original State

NoDisableRequired:
IF WIN3                                       ; <04<
ELSE                                          ; <04<
        push       es                         ; <05<
        mov        ax,0040h                   ; <05< Access Bios segment
        mov        es,ax                      ; <05<
        mov        al,KbdByte                 ; <05< to use in disable
        mov        es:49h,al                  ; <05< Set to 6
        pop        es                         ; <05<
ENDIF                                         ; <04<
        winexit                               ;<D33< restore 32-bit regs
        mov     ax,Win31HServOk               ;<P086< flags from Windows
        test    ax,ax                         ;<P086< zero if in prot mode
        jnz     InReal                        ;<P086< if real mode leave alone
        mov     ax,VramWindow                 ;<P086< else fix fg and gs
        mov     gs,ax                         ;<P086< to a segement which
        mov     fs,ax                         ;<P086< a has hidden part
InReal:                                       ;<P086< useable in real mode
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
assumes ds,nothing
cProc   Dummy_Start,<FAR,PUBLIC>
cBegin
;/*
;/*     Windows NEEDS a start point
;/*
        mov     ah,30h                  ;Check DOS version number
        int     21h
        xchg    al,ah                   ;Correct order for comparing

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc Inquire,<FAR,PUBLIC>    ;<D33< save of SI,DI by macro
  parmD   lpCursorInfo
cBegin
        winentry                        ;<D33< save 32-bit regs
        cld
        les     di,lpCursorInfo         ;get address of CURSORINFO into ES:DI
        mov     ax,2; dpXRate           ;get horizontal MICKY to PIXEL ratio
        stosw                           ;into return string
        mov     ax,1; dpYRate           ;get vertical MICKY to PIXEL ratio
        stosw                           ;into return string
        mov     ax,4                    ;return nbr of bytes passed in AX
        winexit                         ;<D33< restore 32-bit regs
cEnd    Inquire

sEnd    Code
end     Dummy_Start
