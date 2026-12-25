; Change History
;
; MOH  8/30/91        ; Changed  Ewayid check to allow future adapters
;


MonEntry   struc         ; This Struct Is Owned By The Code Segment
MonPref    db  ?         ; It Describes A Row Of The 'Primary Info'
MonInfoPtr dd  ?         ; Table. It Lives In The Code Space.
MonEntry   ends          ; So It Is Set Up At Compile Time, And
                         ; Should Not Be Altered At Run Time!
;;
monitor_id_table:
;;               <Preference,PdiPtr   > ; Comments
Type_0  MonEntry <0,         NoSupport> ; 0000 - ?
Type_1  MonEntry <0,         NoSupport> ; 0001 - ?
Type_2  MonEntry <0,         NoSupport> ; 0010 - ?
Type_3  MonEntry <0,         NoSupport> ; 0011 - ?
Type_4  MonEntry <0,         NoSupport> ; 0100 - ?
Type_5  MonEntry <0,         NoSupport> ; 0101 - ?
Type_6  MonEntry <0,         NoSupport> ; 0110 - ?
Type_7  MonEntry <0,         NoSupport> ; 0111 - ?
Type_8  MonEntry <0,         NoSupport> ; 1000 - ?
Type_9  MonEntry <1,         Mon_8507 > ; 1001 - 8507/8604 Albany/Chicago (mono)
Type_10 MonEntry <4,         Mon_8514 > ; 1010 - 8514 Henley (colour)
Type_11 MonEntry <3,         Mon_8515 > ; 1011 - 8515 Dallas (colour)
Type_12 MonEntry <0,         NoSupport> ; 1100 - ?
Type_13 MonEntry <0,         Mon_8503 > ; 1101 - 8503 Surrey (mono)
Type_14 MonEntry <2,         Mon_8512 > ; 1110 - 8512/13 Crown/Conestoga(colour)
Type_15 MonEntry <0,         NoSupport> ; 1111 - No Monitor
;
;     MOH         ; Changed  Ewayid check to allow future adapters
EwayId       equ  0D88FH
NoMonitor    equ  1111B
;
page
;;*****************************************************************************
;;*****************************************************************************
;;*****************************************************************************
;;**    Now We Lay Out The Procedures Required To Configure The              **
;;**    ExpressWay Board Ready For Windows                                   **
;;*****************************************************************************
;;*****************************************************************************
;;*****************************************************************************
EnableSlot Macro SlotId
        push    eax
        push    edx
;;
        mov     ax,SlotId
        dec     ax
        or      al,8
        mov     dx,96h
        out     dx,al
;;
        pop     edx
        pop     eax
        EndM
;;
DisableSlot Macro
        push    eax
        push    edx
        xor     ax,ax
        mov     dx,96h
        out     dx,al
        pop     edx
        pop     eax
        EndM
;;
LoadPosReg Macro ByteRequired
        push    edx
        mov     dx,100h                 ; Set The PC_Addr Base
        add     dx,ByteRequired         ; Add In The Byte Required
        in      al,dx                   ; Do The Requisit Read
        pop     edx
        EndM
;;
page
;;
EnablePlanar Macro
        mov     dx,94h                  ; Planar setup register
        mov     al,0dfh                 ;
        out     dx,al                   ; Tell The Hardware
        EndM
;
DisablePlanar Macro
        mov     dx,94h                  ; Planar setup register
        mov     al,0ffh                 ;
        out     dx,al                   ; Tell The Hardware
        EndM
page
;;*****************************************************************************
;;*****************************************************************************
;;*****************************************************************************
PosCalcs Proc Near
;
        push    ds
        push    eax
        push    ebx
        push    ecx
;
        LoadPosReg <2>                  ; Load Pos Byte 1 from Pos Register 2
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
;
ifNdef   In_Vdd_Code
; =
;/* - Does Windows Support int 31h Handler (i.e. Are We In Protect Mode)?
;
ERROR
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
;;
Endif
;;
;
;/* -Calculate the address of VRAM in Eway space
;
        xor     ebx,ebx                 ; Clear Out Rubbish
        LoadPosReg <4>                  ; Read Pos Register 4
        mov     bl,al                   ; Place In Situ
        and     bl,0feh                 ; Kill VE bit
        shl     bx,3                    ; <P005< Make room for IODA
        LoadPosReg <2>                  ; Load Pos Reg 2
        and     al,0eh                  ; Mask IN IODA
        or      bl,al                   ; Put together
        shl     ebx,21                  ; Scale To 4 MegaByte Boundry
        mov     VRamBase,ebx            ; Save For Later
;;
        pop     ecx
        pop     ebx
        pop     eax
        pop     ds
        ret
PosCalcs EndP
page
;;*****************************************************************************
;;*****************************************************************************
;;*****************************************************************************
GetMonitorType Proc Near
; /*
; /*  - Twiddle With The Ports To Get Eway Mode (Vga/Native)
; /*
        IoRegRead  al,op_mode           ; Read Result In
        test       al,04                ; Test For Native Bit
        mov        ah,native_mode       ; Assume Native Mode
        jnz SHORT  FoundMode            ; If Ok Then Jump Over Correction
        test       al,01                ; Test For Vga Address Decoding
        jz  SHORT  FoundMode            ; If None Jump Over Correction
        mov        ah,vga_mode          ; So, Eway Is In Active Vga Mode
FoundMode:
        jmp SHORT  LoadMonitorType ; TEMP LINE OF CODE (All Got Eway 2!)
;                                  ; ===================================
; /*  - Make Sure We Will Use Eway 3 And Above
;
        mov        al,system_id         ; First Determin The System Id
        IoRegWrite index,al             ; By Requesting It From Eway
        IoRegRead  al,dataio            ; And Reading Back The Result
        shr        al,4                 ; We Only Want Top Nibble
        cmp        al,3                 ; Compare With Express Way 3
        jge SHORT  LoadMonitorType      ; If Less Than That, Dont Bother
        mov        al,NoMonitor         ; Set An 'Error' Up
        jmp SHORT  GMT_Exit             ; Times Up
; /*
; /*  - Twiddle Around To Get The Monitor Id Byte
; /*
LoadMonitorType:
        mov        al,monitor_id        ; Set The Request
        IoRegWrite index,al             ; Make The Request
        IoRegRead  al,dataio            ; Read Result In
        and        al,0FH               ; Throw Away Unwanted Information
        or         al,08H               ; NASTY FIX FOR BADLY CONSTRUCTED H/W
GMT_Exit:
        Ret
GetMonitorType     EndP
;;*****************************************************************************
;;*****************************************************************************
;;*****************************************************************************
EwayInPlanarSetUp Proc Near
        cli                             ; Disable Interupts
        EnablePlanar                    ; Tweak The Hardware To Talk Planar
        LoadPosReg  <0>                 ; Load System ID LS into al
        mov   ah,al                     ; Move It Up        into ah
        LoadPosReg  <1>                 ; Load System ID MS into al
;
        and   ax, 0FCFFh                ; MOH allow future adapters
        cmp   ax,EwayId                 ; Look For Eway Presence
        jne   SHORT EwayNotPresent      ; Jump Out If Not There
        Call  PosCalcs                  ; SetUp I/O Base Addresses
        DisablePlanar                   ; Relax Planar Setup
        sti                             ; Enable Interupts
        call  GetMonitorType            ; Find Monitor Type
        jmp   SHORT WorkNowDone         ; And Exit
;
EwayNotPresent:
        DisablePlanar                   ; In Either Event Relax Planar Setup
        sti                             ; Re-Enable Interupts
        mov   al,NoMonitor              ; Tell Caller It Is Not There
;
WorkNowDone:
        Ret
EwayInPlanarSetUp EndP
;;
;;
SearchSlots Proc Near
NextSlot:
        EnableSlot  <cx>                ; Enable The Slot
        LoadPosReg  <0>                 ; Load System ID LS into al
        mov     ah,al                   ; Save It
        LoadPosReg  <1>                 ; Load System ID MS into al
        and     ax, 0FCFFh              ; MOH allow future adapters
        cmp     ax,EwayId               ; look for expressway ID
        je      SHORT EwayFoundInSlot   ; if found, break out of loop
        DisableSlot <cx>                ; Shut Slot Down
        loop    NextSlot                ; Loop Again
        mov     ah,NoMonitor            ; Set Error Code
        jmp     SHORT SlotStuffDone     ; And Exit Code
EwayFoundInSlot:
        Call    PosCalcs                ; Calculate Base Positions
        DisableSlot <cx>                ; Done With the Slot
        Call    GetMonitorType          ; Get Monitot Information
SlotStuffDone:
        Ret
SearchSlots EndP
page
;;*****************************************************************************
;;*****************************************************************************
;;*****************************************************************************
ActivationRec   Struc
    VBase       dd      ?
    RBase       dd      ?
    MonTabInfo  dw      ?
    IBase       dw      ?
    EWeighMode  dw      ?
    BestSlot    dw      ?
    BestMonitor db      ?
                db      ?
ActivationRec   Ends
;;
;
;
;
;
;
;
GetMemCapacity  Proc Near
        push    ebp                             ; Save Old Base Pointer
        sub     esp,Size ActivationRec          ; Reserve Activation Space
        mov     ebp,esp                         ; Load New Base Pointer
;;
        mov     ax,-1                           ; Set Ax To Zilch
        mov     ss:[ebp].BestSlot,ax             ; To Init Best Slot Choice
        mov     ss:[ebp].EWeighMode,native_mode  ; No Vga Detected Yet
;
        Call    EwayInPlanarSetUp               ; First Look At Planar Setup
        cmp     al,NoMonitor                    ; Did We Locate Anything?
        je      SHORT  IsNotPlanar              ; Then Deal With It As Such
        mov     cx,0                            ; Set Slot Id
        Call    ChooseBest                      ; Make A Note For Choice
IsNotPlanar:
        mov     cx,10                           ; Set Max Slots To Search
LookForMoreEways:
        Call    SearchSlots                     ; Maybe it is in a slot
        jcxz    SHORT NoMoreEways               ; Are Slots Exhausted?
        Call    ChooseBest                      ; No, Then Make A Note In Choice
        loop    LookForMoreEways                ; Look At Remaining Slots
;
NoMoreEways:                                    ; Slots Now Exhausted
        cmp     ss:[ebp].BestSlot,-1             ; Did We Find Anything At All?
        jne     SHORT SuckCess                  ; Yep, All's Well
;
;/* - If We Get Here Then The Rotten Thing Wasn't Located
;      ===========================================
;      !DO SOMETHING TO CATER FOR A SERIOUS ERROR!
;      ===========================================
        mov     ax,-1                           ; Indicate Failure
        jmp     SHORT WorkComplete              ; Goto Exit (Don't Collect œ200)
;                                               ;
SuckCess:
        mov     eax,ss:[ebp].RBase               ; Restore MemRegBaseAddr
        mov     MemRegBaseAddr,eax              ; Bung It Back
        mov     eax,ss:[ebp].VBase               ; Restore VramBase
        mov     VramBase,eax                    ; Hammer It Home
        mov     ax,ss:[ebp].IBase                ; Restore IoRegBase
        mov     IoRegBase,ax                    ; Squeeze It In
;
        mov     ax,ss:[ebp].EWeighMode           ; Recover Target Eway Mode
;;;
;ifNdef  In_Vdd_Code
;        cCall   BlitMemory                      ; Ok To Find Memory Size
;        mov     si,ss:[ebp].MonTabInfo           ; Note Table Entry
;Endif
;;;
WorkComplete:
        add     esp,Size ActivationRec           ; Delete Activation Record
        pop     ebp                             ; Restore Old Base Pointer
        ret                                     ; Procedure Completed
GetMemCapacity  EndP

page
;;*****************************************************************************
;;*****************************************************************************
;;*****************************************************************************
ChooseBest Proc Near
        cmp  al,NoMonitor                       ; <P003< Ignore cards with no
        je   DoneChoosingBest                   ; <P003< monitor
        push eax                                ; Save Ax
        xor  ah,ah                              ; Dispose Of Mode Info For A Mo
        imul ax,size MonEntry                   ; Scale Monitor Id Up
        mov  esi,offset monitor_id_table        ; Load Monitor Info Table
        add  si,ax                              ; Add In Scaled Amount
        pop  eax                                ; Restore Mode
        mov  al,cs:[si].MonPref                 ; Translate To Weighted Value
;
        cmp  ss:[ebp].BestSlot,-1                ; Is Best Slot 'Rubbish'
        jne  SHORT ChallengeBest                ; No, Then Look For 'Better'
        call FoundBetterChoice                  ; Save Details
        cmp  ah,vga_mode                        ; Is Eway In Vga Mode
        jne  SHORT DoneChoosingBest             ; No Then We're Done
        mov  ss:[ebp].EWeighMode,vga_mode        ; Otherwise Set A pretty flag
        jmp  SHORT DoneChoosingBest             ; Completed Task
;
ChallengeBest:
        cmp  ah,vga_mode                        ; Is 'New' Eway In Vga Mode?
        je   SHORT DoneChoosingBest             ; Yes, Then Forget It
        cmp  ss:[ebp].EWeighMode,vga_mode        ; No, Then Is The Vga Flag Set?
        je   SHORT SwapForNativeMode            ; We Prefer To Use Native Eways
;
CompareMonitors:
        cmp  al,ss:[ebp].BestMonitor             ; Is New Mointor 'Better'
        jle  SHORT DoneChoosingBest             ; No, Then Exit
        call FoundBetterChoice                  ; Save Details
        jmp  SHORT DoneChoosingBest             ; Then Exit The Procedure
;
SwapForNativeMode:
        mov  ss:[ebp].EWeighMode,native_mode     ; Reset Vga Flag
        call FoundBetterChoice                  ; Save Details
DoneChoosingBest:
        ret
ChooseBest EndP
;;*****************************************************************************
FoundBetterChoice Proc Near
        mov  ss:[ebp].BestSlot,cx                ; Save Better Slot
        mov  ss:[ebp].BestMonitor,al             ; Save Better Monitor
        mov  ss:[ebp].MonTabInfo,si              ; Save Better Table Index
;
        push eax
        mov  eax,MemRegBaseAddr                 ;
        mov  ss:[ebp].RBase,eax                  ; Save PosCalcs MemRegBase
        mov  eax,VramBase                       ;
        mov  ss:[ebp].VBase,eax                  ; Save PosCalcs VramBase
        mov  ax,IoRegBase                       ;
        mov  ss:[ebp].IBase,ax                   ; Save PosCalcs IoRegBase
;
        pop  eax
        ret
FoundBetterChoice EndP