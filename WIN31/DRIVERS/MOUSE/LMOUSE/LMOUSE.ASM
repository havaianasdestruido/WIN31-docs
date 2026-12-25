        page    ,132
;============================================================================
; LMOUSE.ASM 
;
; This version is to be included in Microsofts retail Windows 3.1

; Copyright (c) 1990,1991       Logitech Inc.  
;
; Version 2.10MS
;============================================================================
 
        .xlist
        include windows.inc
        include cmacros.inc
        include windefs.inc
        include lmouse.inc
        include structs.inc
        .list
        externFP _lopen
        externFP _lclose
        externFP lstrcat
        externFP GetVersion
        externFP LoadLibrary
        externFP FreeLibrary
        externFP GetProcAddress
        externFP GetWindowsDirectory
        externFP GetSystemDirectory
        externFP GetPrivateProfileInt
        externFP WritePrivateProfileString
        externFP GetPrivateProfileString
        externFP GetProfileInt
        externFP AllocDStoCSAlias

        externNP LookForInport
        externNP LookForMseries
        externNP LookForCseries
        externNP LookForBus
        externNP LookForPS2
        externNP AttachI33
        externNP E7E7E7E9

        externA  __WINFLAGS
page
;============================================================================
;                        D A T A  S E G M E N T
;============================================================================
sBegin  Data
;============================================================================
;                        G L O B A L   D A T A
;============================================================================
                even
globalW         WinFlags,__WINFLAGS     ;Windows environment flags
globalW         MouseButtons, 3         ;Physical buttons
globalW         IniType,0               ;Type of mouse to search for 1st
globalW         IniPort,0               ;Port to check 1st for serial mouse
globalW         pMouse,0                ;Programmable device (not yet used)
globalW         io_base,0               ;Mouse port base address
globalW         enable_proc,0           ;Address of routine to  enable mouse
globalW         disable_proc,0          ;Address of routine to disable mouse
globalW         interrupt_rate,30       ;Maximum interrupt rate of mouse

globalD         event_proc,0            ;Mouse event procedure when enabled
globalD         bios_proc,0             ;Contents of old interrupt vector

globalB         vector,-1               ;Vector # of mouse interrupt
globalB         mask_8259,0FFh          ;8259 interrupt enable mask, FF if none
globalB         old_8259_mask,0FFh      ;Value of mouse irq bit before enable
globalB         mouse_flags,0           ;Various flags
globalB         mouse_type,0            ;Type of mouse (inport/bus/serial/etc.)
globalB         DragFlag,0
globalB         DragButtonUp, 0
globalB         DragButtonDown, 0
globalB         DragButtonUpDn, 0

page
;============================================================================
;                        L O C A L  D A T A
;============================================================================
                even
LogiPanel       dw      ?
IniBogus        dw      FALSE
wVirtInfo       dw      0
wVersion        dw      WMD_V20
wVerHiByte      db      21              ;Major Version = 2.01 (SB 2.10!)
wVerLoByte      db      00h             ;11 = Alpha1 
                                        ;24 = Beta 4 
hLib            dw      0
SearchCnt       db      0
;
;       Strings (should be moved to CS)
;
dllName         db      'LMOUSE.DLL', 0
dllProc         db      'ControlCenter', 0
dllAddr         dd      0
TmpBuf          db      18 DUP ('WYNN')
SystemIniStr    db      'SYSTEM.INI',0
AppNameStr      db      "LogiMouse",0
EnhNameStr      db      "386Enh",0
AppVerStr       db      "LMOUSE.DRV",0
AppVerNum       db      0
ComBoostStr     db      "COMBoostTime",0
ComBoostVal     db      "13",0
Com1BufStr      db       "COM1Buffer",0
Com2BufStr      db       "COM2Buffer",0
ComBufVal       db      "999",0

LeftyKeyStr     db      "Mode", 0 
Lefty1Str       db      "Right",0
Lefty2Str       db      "Lefty",0
LeftyXlate      db      4, 'R', WMD_SWN, 'L', WMD_SWY, 0

TypeKeyStr      db      "Type",0
TypeBusStr      db      "Bus",0
TypeSerStr      db      "Serial",0
TypeInpStr      db      "Inport",0
TypePs2Str      db      "PS/2",0
TypeXlate       db      8, 'B', 1, 'S', 2, 'I', 3, 'P', 4, 0
ModelKeyStr     db      "Model",0
ModelMStr       db      "MouseMan",0
ModelCStr       db      "C_Series",0
ModelXlate      db      4, 'M', 1, 'C', 2, 0
PortKeyStr      db      "Port",0        ;Port is an Interger (no xlate req.)
Port1Str        db      "1",0
Port2Str        db      "2",0
OrientKeyStr    db      "Orientation",0
OnorthStr       db      "North",0
OsouthStr       db      "South",0
OeastStr        db      "East",0
OwestStr        db      "West",0
OrientXlate     db      8, 'N',WMD_ORN,'S',WMD_ORS,'E',WMD_ORE,'W',WMD_ORW, 0
BaudKeyStr      db      "BaudRate",0
DragKeyStr      db      "DragLock",0
Drag1Str        db      "None",0
Drag2Str        db      "Right",0
Drag3Str        db      "Left",0
DragXlate       db      6, 'N', WMD_DLN, 'R', WMD_DLR, 'L', WMD_DLL,0
SwapKeyStr      db      "SwapMiddleBottom",0
Swap1Str        db      "No",0
Swap2Str        db      "Yes",0
SwapXlate       db      4, 'N', WMD_SWN, 'Y', WMD_SWY, 0
ButtonsStr      db      "Buttons", 0 
NullStr         db      0
page
;============================================================================
;                   I N T R R U P T  H A N D L E R
;============================================================================
; IntHandler
; This is where the attached devices' Interrupt Handler is copied into the
; Data Segment. The value of MAX_INT_SIZE should be adjusted to the absoulute
; minimum size that is required to hold the largest handler. (Need to come
; up with a method to dynamically size this.)
;
; ENTRY Interrupt handler specific
; EXIT  Nothing
;============================================================================
        assumes cs,Data
        assumes ds,Data
        assumes es,nothing
        assumes ss,nothing
        even
globalW         IntCS,0                 ;DS Alias
        PUBLIC  IntHandler
IntHandler      PROC    near
        db      MAX_INT_SIZE dup ('Z')  ;Max handler size
IntHandler      ENDP

sEnd    Data
page
;============================================================================
;                     C O D E   S E G E M E N T
;============================================================================
sBegin  Code
assumes cs,Code

;============================================================================
;            W I N D O W S  E X P O R T E D   R O U T I N E S
;============================================================================
; int Inquire(lp_mouse_info);
;
; Information regarding the mouse is returned to the caller (Windows).
;
; Returns:
;       AX = # bytes returned in lp_mouse_info
;============================================================================

        assumes cs,Code
        assumes ds,Data
cProc   Inquire,<FAR,PUBLIC,WIN,PASCAL>,<di>
        parmD   lp_mouse_info
cBegin
        les     di, lp_mouse_info       ;Get far pointer of destination area
        assumes es, nothing
        mov     al, mouse_flags         ;Get and save msExists, msRelative
        cbw
        xchg    al, ah                  ;(al) = 0FFh if mouse, 0 if not
        mov     ah, 0FFh                ;(ah) = 0FFh if relative coordinates
        stosw                           ;  (but is currently ignored!)
        mov     ax, MouseButtons        ;Return number of buttons to windows
        stosw
        mov     ax, interrupt_rate      ;Return maximum interrupt rate
        stosw
        mov     ax, X_SPEED             ;Return threshold before acceleration
        stosw
if      Y_SPEED ne X_SPEED              ;Generally they're the same
        mov     ax, Y_SPEED             ;Return threshold before acceleration
endif
        stosw
        xor     ax, ax                  ;Return useless x,y resolution info
        stosw
        stosw
;
;       With Windows 3.1 we use the expanded MOUSEINFO structure. We
;       assume the msSerailPort member is zero, so only if we have a port
;       hooked do we plug this member. (see WINDEFS.INC)
;       
;
        cmp     mouse_type, MT_SERIAL  ;Serial port hooked?
        jnz     g206                    ;->no, ignore 
        cCall   GetVersion
        xor     al, al
        or      ah, ah                  ;Windows 3.0?
        jz      g206                    ;->yes, no expanded MOUSEINFO
        mov     ax, DriverInfo.Port     ;Get serial port we hooked
        inc     ax                      ;Adjust to ordinal
        stosw
g206:                                   ;The following is bogus but harmless:
        mov     ax, size MOUSEINFO      ;Return size of info
cEnd

;============================================================================
; void Enable(lp_event_proc);
;
; Called by Windows to "install" the mouse.
; Enable hardware mouse interrupts, with the passed procedure address
; being the target of all mouse events.
;
; The new event procedure is always saved regardless of the mouse already
; being enabled.  This allows the event proc to be changed as needed.

; This routine may be called while already enabled.  In this case the
; passed event procedure should be saved, and all other initialization
; skipped.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   Enable,<FAR,PUBLIC,WIN,PASCAL>,<si,di>
        parmD   new_event_proc
cBegin
        cmp     seg_new_event_proc, 0   ;Is this a wake-up call?
        jz      g217                    ;->yes
        cli                             ;Protect against interrupt while
        mov     ax, off_new_event_proc  ;  changing the vector
        mov     wptr event_proc[0], ax
        mov     ax, seg_new_event_proc
        mov     wptr event_proc[2], ax
        sti
g217:
        mov     al, mouse_flags         ;If enabled or mouse doesn't exist,
        xor     al, MF_MOUSE_EXISTS     ;  then skip the enabling
        test    al, MF_IS_ENABLED+MF_MOUSE_EXISTS
        jnz     s218
        call    enable_proc             ;Mouse specific initialization
        or      mouse_flags, MF_IS_ENABLED
s218:
cEnd

;============================================================================
; void Disable();
;
; Called by Windows to "un-install" the mouse.
; Disable hardware mouse interrupts, restoring the previous mouse
; interrupt handler and 8259 interrupt enable mask.
;
; This routine may be called while already disabled.  In this case the
; disabling should be ignored.
;
; The address of the disable_proc is set during initialization according
; to the type if device we attached.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   Disable,<FAR,PUBLIC,WIN,PASCAL>,<si,di>
cBegin

        test    mouse_flags, MF_IS_ENABLED      ;Mouse disabled?
        jz      s254                            ;->yes
        call    disable_proc                    ;Disable
        and     mouse_flags, not MF_IS_ENABLED
s254:
cEnd

;============================================================================
; WORD WEP();
;
; Window Exit Proc. Check if we disabled the a DMD dual device. If so
; re-enable it. (Rumors are that this is not always called)
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   WEP,<FAR,PUBLIC,WIN,PASCAL>
cBegin nogen

        push    ds
	mov	ax, _DATA
	mov	ds,  ax
	assumes ds, Data

        cmp     DriverInfo.Dual, WMD_NOPARM ;Did we disable DMD dual?
        jz      s260                    ;->no
        mov     cx, DriverInfo.Dual     ;(cl) = device # we disabled
        dec     ch                      ;(ch) = -1 to enable the device
        mov     bl, SET_DUAL            
        mov     ax, INT33H_LOGIDUAL
        int     MOUSE_SYS_VEC
s260: 
        pop     ds
        mov     ax, 1
        ret     2
cEnd nogen

;============================================================================
; int MouseGetIntVect();
;
; The interrupt vector used by the mouse is returned to the caller.
; If no mouse is found, then -1 is returned.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   MouseGetIntVect,<FAR,PUBLIC,WIN,PASCAL>
cBegin
        mov     al,vector
        cbw                             ;(ax) = -1 if no mouse was found
cEnd
;============================================================================
; int SetWmdParm();
;
; Sets the Drag, Swap and Orientation modifiers. Called by a windows 
; application. See LMOUSE.INC for the WMD_xxx values. The calling 
; application should use LMOUSE.H to insure the values are valid.      
; ENTRY
; AppToken => value of parameter 
; NOTE:
; We could put a entry code here to keep anyone from using EXEHDR and
; seeing what happens when they call this function but what the heck....
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   SetWmdParm,<FAR,PUBLIC,WIN,PASCAL>
        parmW   AppToken
cBegin
;
        mov     cx, AppToken
        cmp     cx, 50h                 ;double click?
        jnz     not_dblclick            ;->no
        xor     bx, bx
        xor     cx, cx
        mov     dx,MouseButtons
        mov     ax, SF_B1_DOWN
        EnterCrit
        call    event_proc
        LeaveCrit
        xor     bx, bx
        xor     cx, cx
        mov     dx,MouseButtons
        mov     ax, SF_B1_UP
        EnterCrit
        call    event_proc
        LeaveCrit
        xor     bx, bx
        xor     cx, cx
        mov     dx,MouseButtons
        mov     ax, SF_B1_DOWN
        EnterCrit
        call    event_proc
        LeaveCrit
        xor     bx, bx
        xor     cx, cx
        mov     dx,MouseButtons
        mov     ax, SF_B1_UP
        EnterCrit
        call    event_proc
        LeaveCrit
        jmp SHORT g319
not_dblclick:
        xor     bx, bx
        mov     si, OFFSET Modifiers    ;(si:bx) 1st member of modifer struct
        mov     ax, WMD_DLN             ;assume dragoff
        or      cx, cx                  ;correct?
        jz      g318                    ;->yes
        mov     ax, WMD_DLR
        dec     cx
        jz      g318
        mov     ax, WMD_DLL
        dec     cx
        jz      g318
        inc     bx
        inc     bx                      ;(bx) next member of structure
        mov     ax, WMD_SWY
        dec     cx                      ;Swap on?
        jz      g318                    ;->yes
        mov     ax, WMD_SWN             ;Swap off?
        dec     cx                      ;->yes
        jz      g318
        inc     bx
        inc     bx                      ;(bx) next member of structure
        mov     ax, WMD_ORN
        dec     cx
        jz      g318        
        mov     ax, WMD_ORS
        dec     cx
        jz      g318        
        mov     ax, WMD_ORE
        dec     cx
        jz      g318        
        mov     ax, WMD_ORW
        dec     cx
        jz      g318
        mov     ax, -1
        jmp SHORT g319
g318:
        EnterCrit
        mov     [si.bx], ax             ;(si.bx) = new val for struct member
        LeaveCrit
        or      bx, bx                  ;Need to set dragmask?
        jnz     g319                    ;->no
        call    SetDragMask
g319:
        
cEnd

;============================================================================
; int GetWmdParm();
;
; Returns the requested parameter to the caller. The passed parameter,
; AppToken, is an ordinal value that has the following values:
;
; WMD_DEVICE    0        
; WMD_PORT      1
; WMD_BATTERY   2
; WMD_CHANNEL   3
; WMD_VERSION   4
; WMD_BUTTONS   5
; WMD_ORIENT    6
; WMD_DRAG      7
; WMD_SWAP      8
; WMD_DUAL      9
; WMD_BAUD     10
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   GetWmdParm,<FAR,PUBLIC,WIN,PASCAL>
        parmW   AppToken
cBegin
;
        mov     cx, AppToken                    ;(cx) = parameter request
        mov     ax, Modifiers.Lefty             ;(ax) = assume lefty
        cmp     cx, WMD_LEFTY                   ;correct?
        jnz     g238                            ;->no
        jmp     g250         
g238:
        mov     cx, AppToken
        mov     ax, Modifiers.BaudRate
        cmp     cx, WMD_BAUD
        jnz     g239
        jmp     g250         
g239:
        cmp     DriverInfo.xType, WMD_RA        ;RA12 attached
        jnz     g241                            ;->no
        cmp     cx, WMD_BATTERY 
        jnz     g240
        cmp     DriverInfo.Port, WMD_PIX        ;RA12 attached to Pix Port
        jnz     not_pix1                        ;->
	test	WinFlags, WF_ENHANCED           ;Enhanced Mode ?
        jz      not_pix1                        ;->no
        mov     ax, DriverInfo.Battery
        jmp SHORT g250
not_pix1:
        call    disable_proc                    ;Disable the device
        call    enable_proc                     ;Enable the device
        mov     ax, DriverInfo.Battery
        jmp SHORT g250
g240:
        cmp     cx, WMD_CHANNEL
        jnz     g241
        cmp     DriverInfo.Port, WMD_PIX
        jnz     not_pix2
	test	WinFlags, WF_ENHANCED           ;Enhanced Mode ?
        jz      not_pix2                        ;->no
        mov     ax, DriverInfo.Channel
        jmp SHORT g250
not_pix2:
        call    disable_proc
        call    enable_proc
        mov     ax, DriverInfo.Channel
        jmp SHORT g250
g241:
        mov     ax, DriverInfo.xType
        cmp     cx, WMD_DEVICE
        jz      g250
        mov     ax, DriverInfo.Port
        cmp     cx, WMD_PORT
        jz      g250
        mov     ax, DriverInfo.Version
        cmp     cx, WMD_VERSION
        jz      g250
        mov     ax, DriverInfo.Buttons
        cmp     cx, WMD_BUTTONS
        jz      g250
        mov     ax, Modifiers.Orient
        cmp     cx, WMD_ORIENT
        jz      g250
        mov     ax, Modifiers.Drag
        cmp     cx, WMD_DRAG
        jz      g250
        mov     ax, Modifiers.Swap
        cmp     cx, WMD_SWAP
        jz      g250
        mov     ax, DriverInfo.Int33
        cmp     cx, WMD_DUAL
        jz      g250
        mov     ax, WMD_ERR
g250: 
        nop       
cEnd
;============================================================================
; void BugStop();
;
; Used for debuging the interaction between the application and driver.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   BugStop,<FAR,PUBLIC,WIN,PASCAL>
cBegin
;
        mov     ax, AppToken
        int     DBUGGER
        nop
cEnd
page


;============================================================================
; int CplApplet();
;
; Windows 3.1 entry point for Logitech Icon and Control Panel
;
; ENTRY hWnd  == Window Handle
;
; if    wCode == 5 -> launch Logipanel
; EXIT  ax = TRUE,  use LogiPanel
;       ax = FALSE, use the built in Ctrl Panel
;
; if    wCode == 3 -> Return far pointer to Control Panel Icon Structure
;       dw2   == Far Pointer to Windows Control Panel Struct (CPLINFO)
; EXIT  ax = TRUE,  Updated structure members with our icon and text id's
;
; NOTE:
; 1)    The Icon and Text ID's are generated in LMOUSE.RC 
; 2)    If we can't open the LPANEL.DLL file we force Windows to use the
;       built in control panel. Otherwise we get nasty messages from
;       Windows like "Insert Disk in A:, Can find etc...."
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   CplApplet,<FAR,PUBLIC,WIN,PASCAL>
        parmW   hWnd
        parmW   wCode
        parmD   dw1
        parmD   dw2

cBegin
        cmp     wCode, 3                        ;Icon info request?                   
        jnz     g400                            ;->no
        push    si
        push    es
        mov     LogiPanel, FALSE                ;Assume we dont find the file
        mov     di, OFFSET TmpBuf               ;(di) = buffer for filespec
        mov     ax, 71                          ;(ax) = lenght of buffer
        regPtr  ptr_to_Buffer <ds ,di>        
        cCall   GetSystemDirectory <ptr_to_Buffer, AX>
        or      ax, ax                          ;Call successful?
        jz      g390                            ;->no
        mov     di, OFFSET TmpBuf               ;(di) = Windows system dir
        push    di
        add     di, ax
        cmp     byte ptr [di-1], '\'            ;System directory in root?            
        jz      g380                            ;->yes
        mov     byte ptr[di], '\'               ;Fix path        
        mov     byte ptr[di+1], 0               ;Null string
g380:
        pop     di
        mov     ax, 143                         ;(ax) = size of buffer
        regPtr  ptr_to_Buffer <ds ,di>        
        mov     si, OFFSET dllName              ;"LMOUSE.DLL"
        regPtr  dll_Name <ds , si>        
        cCall   lstrcat <ptr_to_Buffer, dll_Name>

        mov     di, OFFSET TmpBuf               ;(di) = qualified filespec
        mov     ax, OF_READ
        regPtr  ptr_to_Name <ds ,di>        
        cCall   _lopen <ptr_to_Name, AX>        ;Try to open the file
        mov     bx, ax                          ;(bx) handle of file
        mov     ax, FALSE                       
        cmp     bx, -1                          ;LogiPanel exists?
        jz      g390                            ;->no
        cCall   _lclose <BX>                    ;Close the file
        les     si, dw2
        mov     word ptr es:[si], 7             ;IconID
        mov     word ptr es:[si+2], 8           ;TextID
        mov     ax, TRUE                        ;Use our Icon and Text
        mov     LogiPanel, AX                   ;Indicate LogiPanel exists
g390:
        pop     es
        pop     si
        jmp SHORT g504

                          
g400:
        cmp     wCode, 5                        ;Request for LogPanel?
        jnz     g504                            ;->no 
        cmp     LogiPanel, TRUE                 ;Logipanel exists?
        jz      g402                            ;->yes
g401:
        xor     di, di                          ;Make the LoadLibrary call
        regPtr  dll_Name <di , di>              ; with NULL's to force Windows
        cCall   LoadLibrary, <dll_Name>         ; to use the built in Panel
        mov     ax, FALSE
        jmp SHORT g504
g402:
        mov     di, OFFSET dllName              ;"LMOUSE.DLL"
        regPtr  dll_Name <ds , di>        
        cCall   LoadLibrary, <dll_Name>
        cmp     ax, 32                          ;Did we find the library?
        jb      g401                             ;->no, use built in Panel
        mov     hLib, ax                        ;Save the handle
        mov     di, OFFSET dllProc              ;Address of entry function
        regPtr  dll_Proc <ds , di>        
        cCall   GetProcAddress, < AX, dll_Proc >
        mov     word ptr (dllAddr), ax
        mov     word ptr (dllAddr)[2],dx        ;(dx:ax) = LogiPanel
        cCall   dllAddr, <hWnd, wCode, dw1, dw2>
        push    ax                              ;Save LPANEL return code
        mov     bx, hLib
        cCall   FreeLibrary, <BX>
        pop     ax
g504:
cEnd
page
;============================================================================
;                  P U B L I C    R O U T I N E S
;============================================================================
; HookInt
;
; This is a utility routine for the specific mouse handlers.  The
; following initialization will be performed in preperation of
; hooking in the interrupt handler:
;
;       save old 8259 mask
;       disable our IRQ at the 8259
;       save old interrupt vector contents
;       set  new interrupt vector
;
; Entry:
;       Offset in Data segment of interrupt handler
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  HookInt
HookInt      PROC    near
;
        mov     ah,mask_8259            ;Get our 8259 enable mask
        xor     ah,0FFh                 ;We have an IRQ?
        jz      s367                    ;->no
        cli
        in      al,MASK_PORT            ;Get current 8259 mask
        mov     bl,al
        or      al,ah
        and     bl,ah                   ;Isolate old mouse IRQ bit
        out     MASK_PORT,al            ;Disable mouse int
        sti
        mov     old_8259_mask,bl        ;Will be 0 if previously enabled
s367:
        mov     ah,35h                  ;Save old interrupt vector
        mov     al,vector
        int     21h
        mov     wptr bios_proc[0],bx
        mov     wptr bios_proc[2],es
        push    ds
        push    IntCS
        pop     ds
        mov     ah,25h                  ;Set our interrupt vector
        mov     al,vector
        mov     dx,DataOFFSET IntHandler
        int     21h
        pop     ds
        sti                             ;?????
        ret
HookInt      ENDP

;============================================================================
; EnableInt
;
; The 8259 is enabled for our interrupt, as specified by mask_8259.
;
; This routine will only be called by those functions which actually
; require an IRQ.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
                public  EnableInt
EnableInt  PROC    near
;
        mov     ah,mask_8259            ;Get our enable mask
        cli
        in      al,MASK_PORT            ;Get current 8259 mask
        and     al,ah                   ;Set our IRQ bit to 0 (enabled)
        out     MASK_PORT,al
        sti
        ret
EnableInt  ENDP

;============================================================================
; UnHookInt
;
; This is a utility routine for the specific mouse handlers.  The
; interrupt vector will be restored to its previous value and the
; old IRQ enable bit will be restored.
;
; Returns:
;       'Z' set   if IRQ should be left enabled  at the device
;       'Z' clear if IRQ should be left disabled at the device
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  UnHookInt
UnHookInt       PROC    near
;
        mov     ah,mask_8259            ;Disable our interrupt at the
        xor     ah,0FFh                 ; 8259 before changing the (not AH)
        jz      s442                    ; vector since old versions
        cli                             ; of DOS may not cli/sti
        in      al,MASK_PORT            ; while setting int vectors
        or      al,ah
        out     MASK_PORT,al
        sti
s442:
        cmp     wptr bios_proc[2],0     ;PS2 mouse may have failed enable
        jz      s443                    ; so bios proc might not be set.
        push    ds
        mov     ah,25h                  ;Restore old interrupt vector
        mov     al,vector
        lds     dx,bios_proc
        assumes ds,nothing
        int     21h
        pop     ds
        assumes ds,Data
s443:

;       If IRQ mask will be set to whatever value it was when we were
;       enabled.  If there is no Int 33h mouse driver in the system,
;       then flag the caller that interrupts should be disabled at the
;       device.  If there is an Int33h mouse driver and interrupts
;       were disabled upon entry, also flag the caller to disable
;       interrupts at the device.  Only allow device interrupts to
;       continue being generated if there is an Int33h mouse and
;       the IRQ was previously enabled.
;
;       This is in part a fix for running on IRQ2 in Compaqs and
;       other machines which try to allow this.  I don't recommend
;       IRQ2 for ATs and compatibles, but some people try and it
;       almost seems to work if mouse.com is there to handle the
;       interrupt.
;
        test    old_8259_mask, 0FFh     ;If interrupts were previous disabled
        jnz     s454                    ; then leave them disabled ('Z' clear)
        mov     ah, mask_8259
        cli
        in      al, MASK_PORT
        and     al, ah
        out     MASK_PORT, al
        sti
        mov     al, mouse_flags
        not     al
        and     al, MF_INT33H           ;'Z' clear if to disable at the device
s454:
        ret
UnHookInt       ENDP
page
;============================================================================
;             I N I T I A L I Z A T I O N  R O U T I N E S
;============================================================================
        assumes cs,Code
        assumes ds,Data
cProc   Initialize,<FAR,PUBLIC,WIN,PASCAL>,<si,di>
cBegin
        mov     DriverInfo.Buttons, WMD_PB3
        call    GetSysParms             ;Get parameters from SYSTEM.INI
        xor     bx, bx                  ;Check for DMD
        mov     ax, INT33H_GETINFO      ;Function 36
        int     MOUSE_SYS_VEC
        cmp     bh, 6                   ;Version >= 6 ?
        jae     s615                    ;->yes
        mov     ax, INT33H_SOFT_RESET
        int     MOUSE_SYS_VEC
        mov     DriverInfo.Int33, 0     ;Assume no DMD
        cmp     ax, -1                  ;Version < 6 ?
        jnz     s631                    ;->no DMD
s615:                                   ;We have a DMD, look for OS/2
        mov     DriverInfo.Int33, 1
        or      mouse_flags, MF_INT33H  ;Show DMD is present to disable IRQs
        mov     ah, 30h                 ;  if we find a mouse
        int     21h                     ;
        cmp     al, OS2                 ;OS/2?
        jb      s631                    ;->no
        call    AttachI33               ;Use the installed I33 mouse driver
        mov     DriverInfo.xType, WMD_OS2         
        jmp     s680                    ;  if it exists

s631:                                   ;Not OS/2 with a DMD
        mov     SearchCnt, 0            ;Assume no device proposed
        mov     ax, DriverInfo.Device
        cmp     ax, WMD_NOPARM          ;Device proposed?
        jz      s645                    ;->no
        inc     SearchCnt               ;Only look for the proposed device
        cmp     ax, BUS
        jz      s658
        cmp     ax, INPORT
        jz      s664
        cmp     ax, PS2
        jz      s670
        cmp     DriverInfo.Model, WMD_MSERIES
        jz      s652
s645:
        mov     mouse_type, MT_SERIAL   ;Assume serial mouse
        mov     DriverInfo.xType, WMD_CS
        mov     ax, DriverInfo.Port
        call    LookForCseries          ;Find a C series device?
        jc      s680                    ;->yes
s652:        
        mov     mouse_type, MT_SERIAL   ;Assume serial mouse
        mov     DriverInfo.xType, WMD_MS
        mov     ax, DriverInfo.Port
        call    LookForMseries          ;Find a M series device?
        jc      s680                    ;->yes
        cmp     SearchCnt, 1            ;default search?
        jz      s676                    ;->no        
s658:
        mov     mouse_type, MT_BUS
        mov     DriverInfo.xType, WMD_BUS
        call    LookForBus              ;Find a Bus Device?
        jc      s680                    ;->yes
        cmp     SearchCnt, 1            ;default search?
        jz      s676                    ;->no        
s664:
        mov     mouse_type, MT_INPORT
        mov     DriverInfo.xType, WMD_INP
        call    LookForInport           ;Find an InPort?
        jc      s680                    ;->yes
        cmp     SearchCnt, 1            ;default search?
        jz      s676                    ;->no        
s670:
        mov     mouse_type, MT_PS2
        mov     DriverInfo.xType, WMD_PS2
        call    LookForPS2              ;Find a PS2 ?
        jc      s680                    ;->yes
s676:                                   ;No device was found
        mov     DriverInfo.Port, WMD_ERR;Force both port search
        dec     SearchCnt               ;Now try a default search ?
        jz      s645                    ;->yes
        mov     mouse_type, MT_NO_MOUSE ;No device was found during a proposal
        mov     si, DataOFFSET IntHandler; search or a default search,
        jmp SHORT s755                   ; return to Windows mouseless.
s680:
        push    cx
        push    si
        call    SetUpLVMD               ;Set up the Virtual Driver
        call    SetUpHandler            ;Copy the handler to the Data Segment
        call    PutSysParms             ;Update the proposals if required
        call    LookForDual             ;Fix up if DMD in Dual Mode
        call    FixComBoost             ;Fix the port if required
        call    FixPS2_RA12
        call    Fix4Lefty
        pop     si                      ;(si) offset of handler
        pop     cx                      ;(cx) address of handler
s755:
        dec     si                      ;(si + cs -1) length of DS
        mov     ax,1                    ;Back to Windows 
cEnd

;============================================================================
; GetSysParms
;
; Recover the parmeters from the SYSTEM.INI file. First try to recover the
; parameter in its int form. If not found try the string form. If no
; or invalid paramters are found the default values will be used for each
; missing/incorrect value and the IniBogus Flag is set to indicate the
; file must be updated.
; 
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  GetSysParms
GetSysParms     PROC    NEAR
;       
;       Update mouse buttons and version
;
        mov     al, wVerLoByte
        mov     ah, wVerHiByte
        mov     DriverInfo.Version, ax

        mov     cx, offset TypeKeyStr   ;(cx) = ptr to type keyword
        call    ReadIntParm             ;See if the file has a TYPE=n
        cmp     ax, WMD_NOPARM          ;Did we find an int ?
        jz      s611                    ;->no, look for a string parameter
        cmp     ax, MT_PS2              ;Value ok? (ps2 is max ordinal)
        jbe     s612                    ;->yes        
s611:                                   ;(cx) = ptr to type keyword       
        mov     di, offset TypeXlate    ;(di) = look up table
        call    ReadStrParm             ;See if the file has a TYPE=string
s612:
        mov     DriverInfo.Device, ax   ;InfoStruct has ini data or WMD_NOPARM

        mov     cx, offset ModelKeyStr
        mov     di, offset ModelXlate    
        call    ReadStrParm
s619:
        mov     DriverInfo.Model,ax 

        mov     cx, offset PortKeyStr
        call    ReadIntParm             ;Port is an int
        cmp     ax, WMD_NOPARM          ;Did we find an int 
        jz      g619a                   ;->no, default
        dec     ax                      ;Adjust for index
        cmp     ax, WMD_C2              ;Valid int? (comm2 is max ordinal)
        jbe     g619b                   ;->yes
g619a:
        mov     ax, WMD_ERR
g619b:
        mov     DriverInfo.Port, ax 



        mov     cx, offset OrientKeyStr
        call    ReadIntParm
        cmp     ax, WMD_NOPARM
        jz      s620
        dec     ax                      ;Adjust for index
        cmp     ax, WMD_ORW             ;valid int? (west is max ordinal)
        jbe     s639                    ;->yes
s620:
        mov     di, offset OrientXlate    
        call    ReadStrParm
s639:
        mov     Modifiers.Orient, ax 

        mov     cx, offset BaudKeyStr
        call    ReadIntParm
        mov     Modifiers.BaudRate, ax 
        
        mov     cx, offset DragKeyStr
        mov     di, offset DragXlate    
        call    ReadStrParm
        mov     Modifiers.Drag, ax 

        mov     cx, offset LeftyKeyStr
        mov     di, offset LeftyXlate    
        call    ReadStrParm
        mov     Modifiers.Lefty,ax 

        mov     cx, offset SwapKeyStr
        mov     di, offset SwapXlate    
        call    ReadStrParm
        mov     Modifiers.Swap,ax 
        ret
 
GetSysParms ENDP

;============================================================================
; ReadStrParm
;
; Reads the string parameter from the SYSTEM.INI file. Traslates the string
; via a look-up table into the integer value associated with the string.
; NOTE:  The LUT format is:
;        4, 'A', 1, W, 7, 0 
;        4 = Bytes in Table
;        If an 'A' is recovered from the int string return 1
;        If an 'W' is recovered from the int string return 7
;
; ENTRY: DS:CX pointer to parameter ASCII string to recover
;        DS:DI pointer to ASCII/INT lookup table for the parameter
;
; EXIT:  AX value of parm (can be WMD_NOPARM)
;        CY indicates a paramter was recovered
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  ReadStrParm
ReadStrParm     PROC    NEAR
;
        push    di                      ;Save the LUT pointer
        push    si
        mov     ax, MAX_SIZE
        farPtr  lpKeyName, ds, cx       ;(cx) pointer to string we want
        mov     si, offset NullStr      ;(si) if no keyname use use null
        farPtr  lpDefault, ds, si        
        mov     bx, offset AppNameStr
        farPtr  lpAppName, ds, bx
        mov     dx, offset SystemIniStr 
        farPtr  lpFileName, ds, dx
        mov     di, offset TmpBuf
        farPtr  lpTmpBuf, ds, di
        cCall   GetPrivateProfileString, <lpAppName, lpKeyName, lpDefault, lpTmpBuf, AX, lpFileName>
        pop     si
        pop     di
        push    es
        push    ds
        pop     es                      ;(es:di) = look up table
        or      ax, ax                  ;Did we find a string?
        jz      s716                    ;->no (zero bytes copied to buffer)
        cld        
        xor     ch, ch
        mov     cl, [di]                ;(cx) = max chars to scan
        inc     di
        mov     al, TmpBuf              ;(al) = first char in recovered string
        and     al, TO_UPPER            ;Make sure we match case's (upper)
        repne   scasb
        mov     ax, [di]                
        cbw                             ;(al) = parameters int value
s716:
        pop     es
        ret
ReadStrParm     ENDP


;============================================================================
; ReadIntParm
;
; Reads the integer parameter from the SYSTEM.INI file.
;
; ENTRY: DS:CX  pointer to parameter ASCIIZ string
; EXIT:  AX     value of parm (can be WMD_NOPARM)
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  ReadIntParm
ReadIntParm     PROC    NEAR
;
        push    cx
        mov     ax, WMD_NOPARM          ;Assume no parameter exists
        mov     dx, offset SystemIniStr 
        mov     bx, offset AppNameStr
        farPtr  lpAppName, ds, bx
        farPtr  lpKeyName, ds, cx
        farPtr  lpFileName, ds, dx
        cCall   GetPrivateProfileInt, <lpAppName, lpKeyName, AX, lpFileName>
        pop     cx
        ret
ReadIntParm     ENDP


;============================================================================
; SetupLVMD
;
; See if int 2f returns an API entry to the Logitch Virtual Mouse Driver.
; If it does then we call out to the LVMD and give it the device type and
; vector. Be real cautious with the call-out and return (that might not be
; the LVMD out there). DX can be used to pass data to the LVMD. Note the
; value in AX is the "mouse id" number that the LVMD checks to see if it's
; really the Windows mouse driver calling.
;
; EXIT  DX = virtual info when attached to an INT 15 Mouse Port.
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  SetUpLVMD
SetUpLVMD        PROC    NEAR
;
        push    cx
        xor     di, di
        mov     es, di
        mov     ax, 1684h               ;Get device API entry point
        mov     bx, VMD_DEVICE_ID       ;   for the Virtual Mouse Device
        int     2Fh
        mov     ax, es
        or      ax, di                  ;Does VMD have API entry point?
        jz      BogusRetAddr            ;->no
        push    cs                      ;Return to here after calling VMD
        mov     bx, offset BogusRetAddr
        push    bx
        push    es                      ;Call this SEG:OFF by doing a far
        push    di                      ; return! (very tricky)
        xor     dx, dx                  ;(dx) = info to VMD not used
        xor     cx, cx
        mov     ax, 100h
        mov     bl, mouse_type          ;(bl) = type ie. serial = 2 etc
        mov     bh, vector              ;(bh) = vector 
        cmp     bl, MT_SERIAL
        jnz     NotSerial
        or      bl, 80H                 ;For Win 3.1 VMD to indicate serial
NotSerial:                              ;port is in CL
        mov     cx, DriverInfo.Port
        inc     cx                      ;Port 1 or 2        
        vret                            ;Bogus far ret for Virtual API
BogusRetAddr:
        mov     wVirtInfo, ax
        pop     cx
        ret

SetUpLVMD       ENDP


;============================================================================
; SetupHandler
;
; Copy the attached devices' interrupt handler into the DS. Then get an
; alias so Windows can call the handler.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  SetUpHandler
SetUpHandler    PROC    NEAR
;
        or      mouse_flags, MF_MOUSE_EXISTS
        mov     di, DataOFFSET IntHandler
        push    ds
        pop     es                      ;es:di = destination in Data
        assumes es, Data
        push    cs
        pop     ds                      ;cs:ds = source in Code
        assumes cs, Code
        rep     movsb
        push    es
        pop     ds
        assumes ds, Data
        push    ds
        cCall   AllocDStoCSAlias,<ds>
        mov     IntCS, ax               ;Alias addr of int handler
        pop     ds
        ret
SetUpHandler        ENDP

;============================================================================
; PutSysParms
;
; Updates the SYSTEM.INI file. If the parameter has changed the new value
; will be entered. If no parameters are in the file we create them. If
; the device has changed and the parameter is not used (ie. Port for a
; BUS device) the line is deleted from the file (if found).
; Since the Mode=Lefty line can be present in the file just by using the
; Lefty installation we need to insure that the attached device is an M
; before we commit to Lefty mode. 
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  PutSysParms
PutSysParms     PROC    NEAR

;
;       See if an M device that can't be a lefty is attached
;
        cmp     DriverInfo.xType, WMD_TM        ;TrackMan2 attached ?
        jz      s814                            ;->yes
        cmp     DriverInfo.xType, WMD_PH        ;Phasor attached ?
        jz      s814                            ;->yes
        cmp     DriverInfo.xType, WMD_RA        ;RA12 attached ?
        jz      s814                            ;->yes
        cmp     DriverInfo.Model, WMD_MSERIES   ;Lefty can be valid?
        jz      s815                            ;->yes
s814:
        mov     Modifiers.Lefty, 0              ;Ignore INI value of Lefty
s815:
        mov     cx, offset TypeSerStr           ;(cx) = ptr to device string
        cmp     mouse_type, MT_SERIAL           ;Serial attached?
        jz      s817                            ;->yes
;
;       These are not used on non-serial devices so we null them
;
        mov     DriverInfo.Model, WMD_ERR
        mov     DriverInfo.Port, WMD_ERR        ;Pix will change to WND_PIX
        cmp     mouse_type, MT_PS2
        jz      s816
        mov     Modifiers.Swap, WMD_ERR         ;Pix can have a Phaser so
s816:                                           ;we enable the swap parm
        mov     cx, offset TypeBusStr
        cmp     mouse_type, MT_BUS 
        jz      s817
        mov     cx, offset TypeInpStr
        cmp     mouse_type, MT_INPORT
        jz      s817
        mov     cx, offset  TypePs2Str
s817:
        mov     bx, offset TypeKeyStr
        call    WriteParms                      ;Write the "Type=" parm
        mov     cx, offset ModelCStr
        cmp     DriverInfo.Model, WMD_CSERIES
        jz      s827
        mov     cx, offset ModelMStr
        cmp     DriverInfo.Model, WMD_MSERIES
        jz      s827
        mov     cx, offset NullStr              ;Not serial
s827:
        mov     bx, offset ModelKeyStr
        call    WriteParms                      ;Write the "Model" parm

        mov     cx, offset Port1Str
        cmp     DriverInfo.Port, WMD_C1
        jz      s837
        mov     cx, offset Port2Str
        cmp     DriverInfo.Port, WMD_C2
        jz      s837
        mov     DriverInfo.Port, WMD_ERR
        mov     cx, offset NullStr
s837:
        mov     bx, offset PortKeyStr
        call    WriteParms                      ;Write the "Port" parm if required
;
;       Only the Phasor uses orientation. We ignore the INI info and]
;       internally force North for all other devices
;
        mov     cx, offset NullStr
        cmp     DriverInfo.xType, WMD_PH        ;Phasor?
        jz      s847b                           ;->yes
        mov     Modifiers.Orient, WMD_ORN       ;Force North
        jmp SHORT s847c
s847b:
        mov     cx, offset OnorthStr
        cmp     Modifiers.Orient, WMD_ORN       ;North or no parameter?
        jbe     s847                            ;->yes
        mov     cx, offset OsouthStr
        cmp     Modifiers.Orient, WMD_ORS
        jz      s847
        mov     cx, offset OeastStr
        cmp     Modifiers.Orient, WMD_ORE
        jz      s847
        mov     cx, offset OwestStr
        cmp     Modifiers.Orient, WMD_ORW
        jz      s847
        mov     Modifiers.Orient, WMD_ORN       ;Force north
        mov     cx, offset OnorthStr
        cmp     mouse_type, MT_INPORT
        jnz     s847
        mov     cx, offset NullStr              ;No string for Inport
s847:
        mov     bx, offset OrientKeyStr
        call    WriteParms                      ;Write the "Orientation" parm
s847c:
;
;       Drag Lock
;
        cmp     mouse_type, MT_INPORT
        jnz     s848
        mov     cx, offset NullStr
        mov     Modifiers.Drag, WMD_NOPARM
        jmp SHORT s857                          ;No DragLock for InPort
s848:
        mov     cx, offset Drag2Str
        cmp     Modifiers.Drag, WMD_DLR
        jz      s857
        mov     cx, offset Drag3Str
        cmp     Modifiers.Drag, WMD_DLL
        jz      s857
        cmp     Modifiers.Drag, WMD_DLN
        mov     cx, offset Drag1Str             ;Disabled
s857:
        mov     bx, offset DragKeyStr
        call    WriteParms                      ;Write the "Drag" parm
        call    SetDragMask
;
;       Swap
;
        cmp     DriverInfo.xType, WMD_PH        ;Phasor ?
        jz      s865                            ;->yes
        cmp     DriverInfo.xType, WMD_PS2       ;Pix Device
        jnz     s866                            ;->no
s865:
        mov     cx, offset Swap1Str
        cmp     Modifiers.Swap, WMD_SWN
        jz      s867
        mov     cx, offset Swap2Str
        cmp     Modifiers.Swap, WMD_SWY
        jz      s867
s866:
        mov     cx, offset NullStr
        mov     Modifiers.Swap, WMD_ERR
s867:
        mov     bx, offset SwapKeyStr
        call    WriteParms                      ;Write the "Swap" parm
        mov     cx, offset AppVerNum
        mov     bx, offset AppVerStr
        call    WriteParms
        mov     cx, offset NullStr
        mov     bx, offset ButtonsStr
        call    WriteParms                      ;Purge Buttons parm 

        ret
PutSysParms     ENDP
;============================================================================
; WriteParms
;
; Writes the passed parameter to the SYSTEM.INI file. If ds:cx points to
; a NULL string we pass a NULL pointer to the function to delete the item
; from the file.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
        assumes es,Data
                PUBLIC  WriteParms
WriteParms      PROC    NEAR
;
        push    ds
        pop     si
        mov     di, cx
        cmp     bptr[di], 0     ;Pointing to a null string?
        jnz     g1062           ;->no
        xor     cx, cx          ;Set up a null to delete the entry
        push    cx
        pop     si              ;SI:CX = 0:0 (Don't try this with ES!)
g1062:
        farPtr  StrPtr, si, cx
        farPtr  KeyPtr, ds, bx
        mov     ax, offset AppNameStr
        farPtr  AppPtr, ds, ax 
        mov     dx, offset SystemIniStr
        farPtr  lpFileName, ds, dx
        cCall   WritePrivateProfileString, <AppPtr, KeyPtr, StrPtr, lpFileName>
        ret        
WriteParms      ENDP
;

;============================================================================
; LookForDual
;
; Check if the DMD is in dual mode. If dual active we disable the 'other'
; device. We will re-attach this device when windows exits in the WEP
; NOTE: In 386 mode this has a problem. When the DMD tries to change the
;       interupt masks in response to this call Windows will not co-
;       operate.......This will be fixed in the DMD by just faking the
;       operation and blocking the 'other' device.        
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  LookForDual
LookForDual     PROC    NEAR
;
        mov     DriverInfo.Dual, WMD_NOPARM

	test	WinFlags, WF_ENHANCED   ;Enhanced Mode ?
	rnz                             ;->yes (this won't work in /3 mode)
        test    mouse_flags, MF_INT33H  ;Do we have a DMD ver 6 or > ?
        rz                              ;->no
        mov     bl, GET_DUAL
        mov     ax, INT33H_LOGIDUAL
        int     MOUSE_SYS_VEC
        or      ax, ax                  ;DMD in dual mode?
        rz                              ;->no
        or      bl, cl                  ;Either device already disabled
        rz                              ;->yes
;
;       The DMD is in dual mode, lets disable the 'other' device
;
        mov     ax, DriverInfo.Port
        inc     al
        mov     ah, mouse_type          ;(ah-al) type/port of windows device
        mov     bl, dh                  ;(bh-bl) type/port of mouse #1
        mov     cl, dl                  ;(ch-cl) type/port of mouse #2
;
;       The DMD does not guarantee the port values for any type except
;       serial (2), so zero them if the type is not serial.
;
        cmp     ah, MT_SERIAL
        jz      s270
        xor     al, al
s270:
        cmp     bh, MT_SERIAL
        jz      s271
        xor     bl, bl
s271:
        cmp     ch, MT_SERIAL
        jz      s272
        xor     cl, cl
s272:
        mov     dx, 2                   ;Assume we disable mouse #2
        cmp     ax, bx                  ;Windows match with mouse #1
        jz      s275                    ;->yes, disable the 'other' device
        dec     dx
s275:
        mov     cx, dx
        mov     DriverInfo.Dual, cx     ;Save for re-enable at WinExitProc
        mov     bl, SET_DUAL
        mov     ax, INT33H_LOGIDUAL
        int     MOUSE_SYS_VEC
        ret        
LookForDual     ENDP

;============================================================================
; SetDragMask
;
; Sets up the bit-masks for the drag lock logic, button dependent.
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  SetDragMask
SetDragMask     PROC    NEAR
;
        cmp     Modifiers.Drag, WMD_DLN + WMD_CPO
        rz                                      ;->yes
        mov     DragButtonDown, SF_B2_DOWN
        mov     DragButtonUp, SF_B2_UP
        mov     DragButtonUpDn, not SF_B2_UPDN
        cmp     Modifiers.Drag, WMD_DLR         ;Correct?
        rz      g1005                           ;->yes
        mov     DragButtonDown, SF_B1_DOWN
        mov     DragButtonUp, SF_B1_UP
        mov     DragButtonUpDn, not SF_B1_UPDN
        ret
SetDragMask     ENDP
;
;============================================================================
; FixComBoost
;
; We test if we need to add or delete theRA12 9600 baud fixup parameters
; to the SYSTEM.INI file
;
; if (RA12 || Enhanced Mode || 9600 baud)
;   FixCOMBoostTimeAndComBufSize;
; else if(Our_Vals_Exist)
;   DeleteBoostParms; 
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  FixComBoost
FixComBoost     PROC    NEAR
;
        cmp     Modifiers.BaudRate, M_BR1200    ;RA12 at 1200 baud?
        jz      s279                            ;->yes
        cmp     DriverInfo.xType, WMD_RA        ;RA12 attached ?
        jnz     s279                            ;->no
	test	WinFlags, WF_ENHANCED           ;Enhanced Mode ?
	jnz     s281                            ;->yes
;
;       See if the ComBoost and ComBuffer parameters are in the SYSTEM.INI 
;       file and match the values we use.       
s279:
        mov     cx, offset ComBoostStr
        call    Read386EnhParm
        cmp     ax, 13                          ;Our value
        rnz                                     ;->no (done)
        mov     cx, offset Com1BufStr
        push    cx
        call    Read386EnhParm
        pop     bx
        cmp     ax, 999                         ;Our value?
        jz      s280                            ;->yes
        mov     cx, offset Com2BufStr
        push    cx
        call    Read386EnhParm
        pop     bx
        cmp     ax, 999                         ;Our Value?
        rnz                                     ;->no (done)
;
;       We found the values we write when we match the RA12's boost requirments.
;       Lets get them out of the file since we no longer meet those requirments.
;
s280:                                           ;(bx) = Keyword
        mov     cx, offset NullStr
        call    Write386EnhParms                ;Purge Buffer parm 
        mov     cx, offset NullStr
        mov     bx, offset ComBoostStr
        call    Write386EnhParms              ;Purge Boost parm 
        ret
;        
;       Write the ComBoost and ComBuffer parameters to SYSTEM.INI        
s281:
        mov     bx, offset ComBoostStr
        mov     cx, offset ComBoostVal
        call    Write386EnhParms              ;Write Boost parm 
        mov     bx, offset Com1BufStr
        cmp     DriverInfo.Port, WMD_C1
        jz      s282
        mov     bx, offset Com2BufStr
s282:
        mov     cx, offset ComBufVal
        call    Write386EnhParms              ;Write Buffer parm 
        ret
FixComBoost     ENDP
;============================================================================
; Read386EnhParm
;
; Read the passed parameter from the [386Enh] SYSTEM.INI file.
;
; ENTRY: DS:CX  pointer to parameter ASCIIZ string
; EXIT:  AX     value of parm (can be WMD_NOPARM)
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  Read386EnhParm
Read386EnhParm  PROC    NEAR
;
        push    cx
        mov     ax, WMD_NOPARM          ;Assume no parameter exists
        mov     dx, offset SystemIniStr 
        mov     bx, offset EnhNameStr
        farPtr  lpAppName, ds, bx
        farPtr  lpKeyName, ds, cx
        farPtr  lpFileName, ds, dx
        cCall   GetPrivateProfileInt, <lpAppName, lpKeyName, AX, lpFileName>
        pop     cx
        ret
Read386EnhParm  ENDP
;============================================================================
; Write386EnhParms
;
; Writes the passed parameter to the [386Enh] SYSTEM.INI file.
; ENTRY DS:BX  Keyword to write/delete
;       CX     Value for Keyword (null deletes the line)   
;
;============================================================================
        assumes cs,Code
        assumes ds,Data
        assumes es,Data
                PUBLIC  Write386EnhParms
Write386EnhParms      PROC    NEAR
;
        push    ds
        pop     si
        mov     di, cx
        cmp     bptr[di], 0             ;Pointing to a null string?
        jnz     b1062                   ;->no
        xor     cx, cx                  ;Set up a null to delete the entry
        push    cx
        pop     si                      ;SI:CX = 0:0 (Don't try this with ES!)
b1062:
        farPtr  StrPtr, si, cx
        farPtr  KeyPtr, ds, bx
        mov     ax, offset EnhNameStr
        farPtr  AppPtr, ds, ax 
        mov     dx, offset SystemIniStr
        farPtr  lpFileName, ds, dx
        cCall   WritePrivateProfileString, <AppPtr, KeyPtr, StrPtr, lpFileName>
        ret        
Write386EnhParms      ENDP
;
;============================================================================
; FixPS2_RA12
;
; If this is a PIX port with a TrackMan 2 or RA12 attached AND Windows is 
; in Enhanced Mode we need to fix the data structure for the Logitech Control
; Panel. This info was returned from the VMD. It was acquired during real
; mode init. This info is not available during the WMD initialization
; because the Pix port has been virtualized and we can't querry it.
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  FixPS2_RA12
FixPS2_RA12     PROC    NEAR
;                
        cmp     wVirtInfo, 0                    ;Any LVMD info?
        rz                                      ;->no
        cmp     DriverInfo.xType, WMD_PS2       ;PS2 attached ?
        rnz                                     ;->no
	test	WinFlags, WF_ENHANCED           ;Enhanced Mode ?
	rz                                      ;->no
;
;       We have a Mouse Port device attached in Enhanced Mode. We need
;       to decode the info the Virtual Mouse Driver passed in order to
;       correctly identify this device for the Control Panel.
;
        cmp     wVirtInfo, PIX_PHASOR
        jnz     g1313
        mov     DriverInfo.xType, WMD_PH        ;Phasor attached
        ret
g1313:
        cmp     wVirtInfo, PIX_TRACKMAN
        jnz     g1113
        mov     DriverInfo.xType, WMD_TM        ;TrackMan 2 attached
        ret
g1113:
        cmp     wVirtInfo, PIX_2BUTTON
        jnz     g1333
        mov     DriverInfo.Buttons, WMD_PB2     ;2 button mouse on Pix
        mov     MouseButtons, 2
        ret
g1333:
        mov     dx, wVirtInfo
        and     dx, 7FFFh
        mov     al, dl
        cbw
        mov     DriverInfo.Channel, ax
        mov     al, dh
        cbw
        or      ax, ax
        jnz     g1314
        mov     ax, WMD_BUK
g1314:
        mov     DriverInfo.Battery,ax
        mov     DriverInfo.xType, WMD_RA        ;RA12 attached
        ret        
FixPS2_RA12    ENDP


;============================================================================
; Fix4Lefty
;
; If we have a Lefty attached we need to swap the draglock 
;============================================================================
        assumes cs,Code
        assumes ds,Data
                PUBLIC  Fix4Lefty
Fix4Lefty       PROC    NEAR
;                
        
        cmp     Modifiers.Lefty, 0      ;Lefty active ?
        rz        
        cmp     Modifiers.Drag, WMD_DLN ;Draglock active
        rz
        mov     ax, WMD_DLR
        mov     dx, WMD_DLL
        cmp     Modifiers.Drag, WMD_DLR ;Drag is left button?
        jz      g1579                   ;->yes, we'll make it right button
        xchg    dx, ax                  ;Was right so we make it left
g1579:
        mov     Modifiers.Drag, dx      ;Plug the structure....
        ret        
Fix4Lefty  ENDP


;
sEnd    Code



end     Initialize
;=================================PVCS======================================
;
;$Header:   P:/SRC/WIN-DRIV/PVCS/LMOUSE.ASV   2.28   09 Jan 1992 18:42:20   Wynn  $
;
;$Log:   P:/SRC/WIN-DRIV/PVCS/LMOUSE.ASV  $
;  
;     Rev 2.28   09 Jan 1992 18:42:20   Wynn
;  Windows 3.1 retail
;  
;     Rev 2.24   26 Nov 1991 14:34:18   Wynn
;  Notes for MS Win 3.1
;  
;     Rev 2.20   25 Jun 1991 11:38:14   Wynn
;  Added support for Windows 3.1 expanded MOUSEINFO structure
;  
;     Rev 2.19   17 May 1991 13:24:48   Wynn
;  Changed lenght of TmpBuf. This brought the file size down below 12k and fixed
;  the bug that caused by the exe header requesting 11K when the file had 
;  grown to over 12k but not to 12k PLUS ONE PARAGRAPH!
;  
;     Rev 2.18   15 May 1991 17:43:40   Wynn
;  ComBoost value correction
;  
;     Rev 2.14   23 Apr 1991 16:52:16   Wynn
;  Changed control panel hook to enable the driver to dispaly the built in 
;  control panel if the Logitech panel was not available
;  
;     Rev 2.13   09 Apr 1991 16:45:24   Wynn
;  Added support for control panel icon
;  
;     Rev 2.12   08 Apr 1991  7:43:58   Wynn
;  Updated contol panel callup function for Window 3.1
;  
;     Rev 2.11   27 Mar 1991 12:15:46   Wynn
;  new version info
;  
;     Rev 2.9   20 Mar 1991  7:49:26   Wynn
;  
;     Rev 2.8   15 Mar 1991 10:58:38   Wynn
;  
;     Rev 2.4   15 Mar 1991  9:46:52   Wynn
;  beta2
;  
;     Rev 2.2   04 Mar 1991 10:22:42   Wynn
;  changed 1) number of entries in drag table from 4 to 6
;          2) max ordinal was East, changed to West
;          3) When swap in INI but not valid null the structure
;  
;     Rev 2.1   27 Feb 1991 15:29:42   Wynn
;  beta1
;  
;     Rev 2.0   05 Feb 1991  9:50:06   Wynn
;  version 2.0


