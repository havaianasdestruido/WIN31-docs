    page    , 132

;-----------------------------Module-Header---------------------------------;
;
;   VADLIBD.ASM -- Copyright (c) 1991 Microsoft Corporation
;
;   DESCRIPTION:
;       This VxD handles contention for the AdLib Synth between VMs.  Note
;       this is NOT a full virtualizing driver.
;
;
;   HISTORY:
;       10/ 9/91    cjp     Created it.
;
;   NOTES:
;
;---------------------------------------------------------------------------;

        .386p

;---------------------------------------------------------------------------;
;                            I N C L U D E S
;---------------------------------------------------------------------------;

        .xlist
        include vmm.inc
        include debug.inc
        include shell.inc

Create_VADLIBD_Service_Table    equ 1   ; VADLIBD service table created
        include vadlibd.inc
        .list

;---------------------------------------------------------------------------;
;                              E Q U A T E S
;---------------------------------------------------------------------------;

SQUIRTY macro stuff
IF1
%out ----&stuff&
ENDIF
endm


VADLIBD_CB_STRUCT struc
        dwAdLibCBFlags  dd  ?
VADLIBD_CB_STRUCT ends

fCBAlreadyWarned    equ 00000001h


;
; Register offsets from base port for AdLib chip
;

ADLIB_FMD0              equ 0h      ; reg select/status port, read/write 
ADLIB_FMR0              equ 1h      ; data port, write only


;
; Flags for gwAdLibFlags
;

fAdLibDisableWarning    equ 00000001b
fAdLibInWarning         equ 00000010b


;---------------------------------------------------------------------------;
;           V I R T U A L   D E V I C E   D E C L A R A T I O N
;---------------------------------------------------------------------------;

Declare_Virtual_Device VADLIBD, 3, 0, VADLIBD_Control, VADLIBD_Device_ID  \
            ,VADLIBD_Init_Order, VADLIBD_API_Handler, VADLIBD_API_Handler


;---------------------------------------------------------------------------;
;                  I N I T .   T I M E   O N L Y   D A T A
;---------------------------------------------------------------------------;

VxD_IDATA_SEG

gszAdLibSection         db  "adlib.drv", 0
gszDefaultPort          db  "port", 0
gszDisableWarning       db  "DisableWarning", 0

gdwVirtAdLibError       dd  0
gfInitCompletePhase     db  0


Begin_VxD_IO_Table VADLIBD_PORT_TABLE
        VxD_IO  ADLIB_FMD0,     VADLIBD_IO_Default
        VxD_IO  ADLIB_FMR0,     VADLIBD_IO_Default
End_VxD_IO_Table VADLIBD_PORT_TABLE

VADLIBD_Port_Table_Entries EQU (($-VADLIBD_Port_Table)-(SIZE VxD_IOT_Hdr)) / (SIZE VxD_IO_Struc)

VxD_IDATA_ENDS


;---------------------------------------------------------------------------;
;                   N O N P A G E A B L E   D A T A
;---------------------------------------------------------------------------;

VxD_LOCKED_DATA_SEG


VxD_LOCKED_DATA_ENDS


;---------------------------------------------------------------------------;
;                P A G E A B L E  D A T A  ( 3.2 ??? )
;---------------------------------------------------------------------------;

VxD_DATA_SEG

;
; In 3.0 and 3.1, this is NONPAGEABLE!
;

extrn gszNoAccessMessage:byte

gdwAdLibCBOffset        dd  0               ; VM control block offset

grgdwAdLibSynths        dd  VADLIBD_Max_Synths dup(0)
gwAdLibFlags            dw  0               ; global flags



VADLIBD_Enable_List dw  ADLIB_FMD0
                    dw  ADLIB_FMR0

VADLIBD_Enable_Max  EQU ($-VADLIBD_Enable_List)/2


VADLIBD_API_TABLE   LABEL DWORD
              .errnz ADLIB_API_Get_Version - ($-VADLIBD_API_TABLE)/4
        dd  offset32 VADLIBD_API_Get_Version
              .errnz ADLIB_API_Acquire_Synth - ($-VADLIBD_API_TABLE)/4
        dd  offset32 VADLIBD_API_Acquire_Synth
              .errnz ADLIB_API_Release_Synth - ($-VADLIBD_API_TABLE)/4
        dd  offset32 VADLIBD_API_Release_Synth
              .errnz ADLIB_API_Get_Synth_Array - ($-VADLIBD_API_TABLE)/4
        dd  offset32 VADLIBD_API_Get_Synth_Array
VADLIBD_API_MAX     EQU ($-VADLIBD_API_TABLE)/4


VxD_DATA_ENDS


;---------------------------------------------------------------------------;
;                             I C O D E
;---------------------------------------------------------------------------;

VxD_ICODE_SEG

;---------------------------------------------------------------------------;
;
;   VADLIBD_Sys_Critical_Init
;
;   DESCRIPTION:
;       Device critical initialization routine
;
;   ENTRY:
;
;   EXIT:
;       Carry Clear if no error--else Carry Set
;
;   USES:
;       FLAGS
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Sys_Critical_Init

        VMMcall _Allocate_Device_CB_Area, <<size VADLIBD_CB_STRUCT>, 0>
        or      eax, eax
        jz      short VADLIBD_Crit_Init_Fail
        mov     [gdwAdLibCBOffset], eax

        mov     esi, offset32 gszAdLibSection   ; ini from this section

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   find the switch that turns off the "app. cannot use synth" warning
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     edi, offset32 gszDisableWarning ; Look for this entry...
        xor     eax, eax                        ; default is warning on
        VMMcall Get_Profile_Boolean
        or      eax, eax                        ; Q: disable warning?
        jz      short VADLIBD_Crit_Init_Warn    ;   N: then continue
        or      [gwAdLibFlags], fAdLibDisableWarning

VADLIBD_Crit_Init_Warn:

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   find the base IO address of the synth
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     edi, offset32 gszDefaultPort    ; Look for this entry..
        mov     eax, VADLIBD_DEFAULT_BASE       ; default for AdLib's
        VMMcall Get_Profile_Hex_Int         

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   EAX = base port address to virtualize by default
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        or      eax, eax                        ; if 0 then don't virt nothin'
        jz      short VADLIBD_Crit_Init_Exit

        xor     ebx, ebx                        ; set flags to 0
        VxDcall VADLIBD_Virtualize_Synth        ; attempt to virtualize synth


VADLIBD_Crit_Init_Exit:

        clc                                     ; succeed
        ret


VADLIBD_Crit_Init_Fail:

        stc
        ret

EndProc VADLIBD_Sys_Critical_Init


;---------------------------------------------------------------------------;
;
;   VADLIBD_Init_Complete
;
;   DESCRIPTION:
;       Sets a flag stating we are in the Init_Complete phase...
;
;   ENTRY:
;
;   EXIT:
;       Carry Clear if no error--else Carry Set
;
;   USES:
;       FLAGS
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Init_Complete

        mov     [gfInitCompletePhase], 0FFh
        clc                                     ; always succeed
        ret

EndProc VADLIBD_Init_Complete


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_Install_Handler, SERVICE
;
;   DESCRIPTION:
;       This service installs a handler for a synth that has already been
;       virtualized.
;
;       CAN ONLY BE CALLED DURING VxD Init_Complete! (3rd phase of init)
;
;   ENTRY:
;       EBX = Flags, should be 0!
;       EDX = Base Port of Synth (for example 0388h)
;       EDI = handler addr to call on acquire and release
;
;
;       The handler receives:
;           EBX = VM handle attempting acquire/release
;           ECX = 0 = acquire, 1 = release
;           EDX = base port addr of synth (for example 0388h)
;
;       The handler may only trash EAX and Flags--ALL OTHER REGISTERS MUST
;       BE PRESERVED!
;
;   EXIT:
;       IF carry clear
;           success
;           EAX = 0
;       ELSE
;           carry set
;               ADLIB_IH_Err_Bad_Synth      equ 01h
;               ADLIB_IH_Err_Already_Owned  equ 02h
;               ADLIB_IH_Err_Wrong_Phase    equ 03h
;
;   USES:
;       FLAGS, EAX
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_Install_Handler, SERVICE

;;;;;;;;Trace_Out 'VADLIBD_Install_Handler  Port #EDX  Flags #EBX  Handler #EDI'

        push    edx
        push    esi

        mov     eax, ADLIB_IH_Err_Wrong_Phase
        test    [gfInitCompletePhase], 0FFh
        jz      short VADLIBD_IH_Error


ifdef DEBUG
        or      ebx, ebx
        jz      short @F
        Debug_Out 'VADLIBD_Install_Handler: Non-zero reserved flag bits: #EBX!'
        xor     eax, eax
        jmp     short VADLIBD_IH_Error
@@:
endif

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Find synth control block...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     eax, ADLIB_IH_Err_Bad_Synth
        call    VADLIBD_Find_Synth          ; sets/clears ZF; returns ESI
        jz      short VADLIBD_IH_Continue   ; Z clear=not found!

        Debug_Out 'VADLIBD_Install_Handler: Port #EDX not virtualized!'

VADLIBD_IH_Error:

        pop     esi
        pop     edx
        stc
        ret

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   If there is a custom handler that should be installed, then save the
;   callback address.
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

VADLIBD_IH_Continue:

        mov     eax, ADLIB_IH_Err_Already_Owned
        cmp     [esi.dwAdLibHandler], 0     ; Q: is there already a handler?
        jne     short VADLIBD_IH_Error      ;   Y: then fail!

        mov     [esi.dwAdLibHandler], edi   ; save handler addr
        xor     eax, eax

        pop     esi
        pop     edx
        clc
        ret

EndProc VADLIBD_Install_Handler


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_Virtualize_Synth, SERVICE
;
;   DESCRIPTION:
;       Virtualize an AdLib Synth.  Actually, this VxD will only do 
;       contention stuff, so this is a bad name for this service.
;
;       CAN ONLY BE CALLED DURING FIRST TWO PHASES OF VxD INITIALIZATION!
;       Sys_Critical_Init and Device_Init.
;
;       Allocates an ADLIB_STRUC control structure and adds pointer to
;       grgdwAdLibSynths.  Trapping will be enabled on the ports.
;
;   ENTRY:
;       EAX = Base Port of Synth (for example 0388h)
;       EBX = Flags
;               fADLIB_VS_Install_Handler = custom handler addr in EDI
;               all other bits reserved, must be 0
;       EDI = if fADLIB_VS_Install_Handler is set:
;               handler addr to call on acquire and release
;             else
;               ignored
;
;   EXIT:
;       IF carry clear
;           success
;           EAX = ADLIB_VS_Err_No_Error (0)
;       ELSE
;           carry set--EAX contains error code:
;
;           ADLIB_VS_Err_Already_Virtualized    equ 01h
;               The synth has already been virtualized by another VxD.
;
;           ADLIB_VS_Err_No_Available_Slots     equ 03h
;               Too many synths are already being virtualized by VADLIBD.
;               Only ADLIB_Max_Synths (4) synths can be handled at a time.
;
;           ADLIB_VS_Err_Memory_Alloc_Failed    equ 04h
;               Memory could not be allocated for the control structure
;               required to virtualize a synth.
;
;           ADLIB_VS_Err_Ports_Hooked           equ 05h
;               Another VxD has already hooked one or more ports required
;               to virtualize the synth specified.
;
;   USES:
;       FLAGS, EAX
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_Virtualize_Synth, SERVICE

        Trace_Out 'VADLIBD_Virtualize_Synth  Port #EAX  Flags #EBX'

        pushad
        mov     edx, eax                    ; put port in EDX!
        mov     ebp, edi                    ; save handler addr (if there is one)

ifdef DEBUG
        mov     eax, -1                     ; assume bad things...

        or      edx, edx
        jnz     short @F
        Debug_Out 'VADLIBD_Virtualize_Synth: HUH??  Virt #EDX?????'
        jmp     short VADLIBD_VS_Error
@@:
        test    ebx, not fADLIB_VS_Install_Handler
        jz      short @F
        Debug_Out 'VADLIBD_Virtualize_Synth: Non-zero reserved flag bits: #EBX!'
        jmp     short VADLIBD_VS_Error
@@:
endif


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Need to check if Synth is already virtualized...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        push    esi                         ; trashed by VADLIBD_Find_Synth
        call    VADLIBD_Find_Synth          ; sets/clears ZF; kills ESI
        pop     esi
        mov     eax, ADLIB_VS_Err_Already_Virtualized
        jz      short VADLIBD_VS_Error      ; Z set=already virtualized!!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   We need to find an open slot in our array of synths that we are
;   'virtualizing.'  We don't grow dynamically at this time...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        xor     edi, edi                    ; index = 0

VADLIBD_VS_Next:

        cmp     grgdwAdLibSynths[edi*4], 0  ; Q: this slot free?
        je      short VADLIBD_VS_Open_Slot  ;   Y: cool! use it...
        inc     di                          ;   N: try next one
        cmp     di, VADLIBD_Max_Synths      ; Q: more to go?
        jne     short VADLIBD_VS_Next       ;   Y:

        mov     eax, ADLIB_VS_Err_No_Available_Slots

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   We failed to virtualize the port.  EAX is the error return code.
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

VADLIBD_VS_Error:

        mov     [gdwVirtAdLibError], eax    ; save return code
        popad
        mov     eax, [gdwVirtAdLibError]    ; get return code
        Debug_Out 'VADLIBD_Virtualize_Synth FAILED!  Error: #EAX'
        stc                                 ; flag error
        ret                                 ; ...and leave


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   EBX = flags
;   EDX = synth base port
;   EDI = contains the index of an available slot in grgdwAdLibSynths.
;
;   Now we need to allocate the control structure for the synth
;   and initialize it to defaults...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

VADLIBD_VS_Open_Slot:

;;;;;;;;push    ecx
        push    edx
        mov     eax, size ADLIB_STRUC
        VMMcall _HeapAllocate, <eax, HeapZeroInit>
        pop     edx
;;;;;;;;pop     ecx
        or      eax, eax                        ; Q: did we get the memory?
        jnz     short VADLIBD_VS_Got_Memory     ;   Y: continue

        mov     eax, ADLIB_VS_Err_Memory_Alloc_Failed
        jz      short VADLIBD_VS_Error          ;   N: !!!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Good news.  We have our control structure allocated--now we
;   just need to finish initializing the struc...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

VADLIBD_VS_Got_Memory:

        mov     grgdwAdLibSynths[edi*4], eax    ;   Y: save pointer!
        mov     [eax.wAdLibBasePort], dx        ; synth base port


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   If there is a custom handler that should be installed, then save the
;   callback address.  EBP = callback addr
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        test    ebx, fADLIB_VS_Install_Handler
        jz      short VADLIBD_VS_No_Handler

        mov     [eax.dwAdLibHandler], ebp       ; save handler addr


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   This is almost certainly too robust for the AdLib chip, but we build
;   an IO port table for Install_Mult_IO_Handlers based on the base port
;   address.
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

VADLIBD_VS_No_Handler:

        mov     ecx, VADLIBD_Port_Table_Entries ; number of IO ports (2)
        mov     esi, offset32 VADLIBD_Port_Table
        add     esi, (size VxD_IOT_Hdr)

VADLIBD_VS_IO_Loop:

        mov     [esi.VxD_IO_Port], dx       ; plug in port
        inc     dx                          ; step to next port
        add     esi, (size VxD_IO_Struc)
        loop    VADLIBD_VS_IO_Loop

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   tell VMM to trap AdLib ports
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        push    eax 
        mov     edi, offset32 VADLIBD_Port_Table
        VMMcall Install_Mult_IO_Handlers
        pop     eax
        jnc     short VADLIBD_VS_Success

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Most untriumphant!  Free memory and return error condition...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

SQUIRTY <VADLIBD_Virtualize_Synth: A slot is being burned up here!!!>

        xor     edi, edi
        VMMcall _HeapFree, <eax, edi>
        mov     eax, ADLIB_VS_Err_Ports_Hooked
        jmp     VADLIBD_VS_Error


VADLIBD_VS_Success:

        popad
        xor     eax, eax                    ; no error
        clc
        ret

EndProc VADLIBD_Virtualize_Synth


VxD_ICODE_ENDS


;---------------------------------------------------------------------------;
;                   N O N P A G E A B L E   C O D E
;---------------------------------------------------------------------------;

VxD_LOCKED_CODE_SEG

;---------------------------------------------------------------------------;
;
;   VADLIBD_Control
;
;   DESCRIPTION:
;       Dispatch control messages to the correct handlers. Must be in locked
;       code segment. (All VxD segments are locked in 3.0 and 3.1)
;
;   ENTRY:
;
;   EXIT:
;       Carry Clear success; Carry Set if fail.
;
;   USES:
;       FLAGS
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Control

        Control_Dispatch Sys_Critical_Init,     VADLIBD_Sys_Critical_Init
        Control_Dispatch Init_Complete,         VADLIBD_Init_Complete
        Control_Dispatch VM_Not_Executeable,    VADLIBD_VM_Not_Executeable

ifdef DEBUG
        Control_Dispatch Debug_Query,           VADLIBD_Debug_Dump
endif
        clc
        ret

EndProc VADLIBD_Control

VxD_LOCKED_CODE_ENDS


;---------------------------------------------------------------------------;
;                P A G E A B L E  C O D E  ( 3.2 ??? )
;---------------------------------------------------------------------------;

VxD_CODE_SEG

;---------------------------------------------------------------------------;
;
;   VADLIBD_Enable_Trapping
;
;   DESCRIPTION:
;       Enables trapping of board's ports in owning VM
;
;   ENTRY:
;       ESI = pointer to AdLib struct WITH owner VM handle to enable
;             trapping for (that is, not 'released' yet).
;
;   EXIT:
;       Carry clear if success; carry set if fail.
;
;   USES:
;       FLAGS
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Enable_Trapping

        push    eax
        push    ebx
        push    ecx
        push    edx

        mov     ebx, [esi.dwAdLibOwner]         ; need VM handle in EBX
        Assert_VM_Handle ebx

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   step through all two ports to re-enable trapping for VM handle EBX
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     ecx, VADLIBD_Enable_Max
        xor     eax, eax

VADLIBD_Enable_Trap_IO:

        movzx   edx, VADLIBD_Enable_List[eax]
        add     dx, [esi.wAdLibBasePort]
        VMMcall Enable_Local_Trapping
        add     eax, 2                          ; ports are words (2 bytes)
        loop    VADLIBD_Enable_Trap_IO

        Assumes_Fall_Through VADLIBD_Enable_Trapping_Exit

VADLIBD_Enable_Trapping_Exit:

        pop     edx
        pop     ecx
        pop     ebx
        pop     eax
        clc
        ret

EndProc VADLIBD_Enable_Trapping


;---------------------------------------------------------------------------;
;
;   VADLIBD_Disable_Trapping
;
;   DESCRIPTION:
;       Disables trapping of board's ports in an owning VM
;
;   ENTRY:
;       ESI = pointer to AdLib struct with owner VM handle to disable
;             trapping for
;
;   EXIT:
;       Carry clear if success; carry set if fail.
;
;   USES:
;       FLAGS
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Disable_Trapping

        push    eax
        push    ebx
        push    ecx
        push    edx

        mov     ebx, [esi.dwAdLibOwner]         ; need VM handle in EBX
        Assert_VM_Handle ebx

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   step through all two ports to disable trapping for VM handle EBX
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     ecx, VADLIBD_Enable_Max
        xor     eax, eax

VADLIBD_Disable_Trap_IO:

        movzx   edx, VADLIBD_Enable_List[eax]
        add     dx, [esi.wAdLibBasePort]
        VMMcall Disable_Local_Trapping
        add     eax, 2                          ; ports are words (2 bytes)
        loop    VADLIBD_Disable_Trap_IO

        Assumes_Fall_Through VADLIBD_Disable_Trapping_Exit


VADLIBD_Disable_Trapping_Exit:

        pop     edx
        pop     ecx
        pop     ebx
        pop     eax
        clc
        ret

EndProc VADLIBD_Disable_Trapping


;---------------------------------------------------------------------------;
;
;   VADLIBD_VM_Not_Executeable
;
;   DESCRIPTION:
;       This procedure checks whether the VM being destroyed owns an AdLib.
;       If it does, then dwAdLibOwner is cleared and the synth is reset.
;
SQUIRTY <VADLIBD_VM_Not_Executeable: should only reset on crash!>
;       Note that we reset because the VM could have crashed and left the
;       AdLib in an audibly annoying state.
;
;   ENTRY:
;       EBX = handle of VM being destroyed
;       EDX = Flags: VNE_Crashed, VNE_Nuked, VNE_CreateFail,
;                    VNE_CrInitFail, VNE_InitFail
;
;   EXIT:
;       Carry clear
;
;   USES:
;       FLAGS, ESI, EDI, EAX, EDX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_VM_Not_Executeable

;;;;;;;;Trace_Out "VADLIBD: VM #EBX being destroyed!"

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   we need to step through ALL synths that we are currently handling VM
;   contention for and release all of the synths owned by this terminating
;   VM (VM handle in EBX)
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        xor     edi, edi                        ; index = 0

VADLIBD_VNE_Loop:

        mov     esi, grgdwAdLibSynths[edi*4]
        or      esi, esi
        jz      short VADLIBD_VNE_Next_Synth    ; if unused, skip to next slot

        cmp     [esi.dwAdLibOwner], ebx         ; Q: owner?
        jne     short VADLIBD_VNE_Next_Synth    ;   N:

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   ok, ESI is owned by VM EBX.  We need to first attempt to release the
;   synth--if we can, then we reset the AdLib chip...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        movzx   edx, [esi.wAdLibBasePort]
        VxDcall VADLIBD_Release_Synth           ; release synth (and shadows)
        jc      short VADLIBD_VNE_Next_Synth    ; fail if carry set!

        call    VADLIBD_Reset_Synth             ; reset synth (pass EDX)

VADLIBD_VNE_Next_Synth:

        inc     di                              ; step to next synth
        cmp     di, VADLIBD_Max_Synths          ; Q: more to go?
        jne     short VADLIBD_VNE_Loop          ;   Y:


VADLIBD_VNE_Exit:

        clc
        ret

EndProc VADLIBD_VM_Not_Executeable


;---------------------------------------------------------------------------;
;---------------------------------------------------------------------------;
;---------------------------------------------------------------------------;


;---------------------------------------------------------------------------;
;
;   VADLIBD_Find_Synth
;
;   DESCRIPTION:
;       Scans the grgdwAdLibSynths for the port base given in DX.
;
;   ENTRY:
;       DX  :   Synth port to find.
;
;   EXIT:
;       IF Z flag SET
;           ESI :  Pointer to ADLIB_STRUC for port
;       ELSE
;           Port not found, Z flag clear and ESI = 0
;
;   USES:
;       Flags, ESI
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Find_Synth

        push    edi
        push    edx

        mov     di, 0FFFEh
        and     dx, di                          ; DX -> base port address
        jz      short VADLIBD_FS_Fail           ; DI must be non-zero!

        xor     edi, edi                        ; index = 0

VADLIBD_FS_Next:

        mov     esi, grgdwAdLibSynths[edi*4]    ; get struc pointer
        or      esi, esi                        ; Q: allocated yet?
        jz      short VADLIBD_FS_Not_Allocated  ;   N: skip port check

        cmp     [esi.wAdLibBasePort], dx        ; Q: this the one?
        je      short VADLIBD_FS_Exit           ;   Y: good! (Z bit set)

VADLIBD_FS_Not_Allocated:

        inc     di                              ; next one
        cmp     di, VADLIBD_Max_Synths          ; Q: more to go?
        jne     short VADLIBD_FS_Next           ;   Y:

        Assumes_Fall_Through VADLIBD_FS_Fail


VADLIBD_FS_Fail:

        xor     esi, esi                        ; clear ESI
        or      di, di                          ; clear Z bit to show !found

VADLIBD_FS_Exit:

        pop     edx
        pop     edi
        ret

EndProc VADLIBD_Find_Synth


;---------------------------------------------------------------------------;
;
;   VADLIBD_Reset_Synth
;
;   DESCRIPTION:
;
;   ENTRY:
;       EDX = base port of synth to reset
;
;   EXIT:
;
;   USES:
;       Flags
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Reset_Synth

        push    eax                             ; only destroy flags!
        push    edx

        Trace_Out "VADLIBD: Resetting Synth #DX"

ifdef DEBUG
        push    esi
        call    VADLIBD_Find_Synth
        pop     esi
        jz      short @F                        ; Z set if found...
        Debug_Out "VADLIBD: Unvirtualized synth being reset!?!?!  #EDX"
        jmp     short VADLIBD_Reset_Synth_Exit
@@:
endif

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   *** RESET CODE GOES HERE ***
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

SQUIRTY <FINISH: VADLIBD_Reset_Synth>

;;;;;;;;Trace_Out "VADLIBD: Resetting AdLib synth #EDX!  NOT!"


VADLIBD_Reset_Synth_Exit:

;;;;;;;;Trace_Out "VADLIBD: Reset complete for #EDX"

        pop     edx
        pop     eax
        clc
        ret

EndProc VADLIBD_Reset_Synth


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_Release_Synth, SERVICE
;
;   DESCRIPTION:
;       This function will release a synth from ownership by a VM.  You
;       supply the AdLib synth port base.
;
;   ENTRY:
;       EBX = VM handle to release synth
;       EDX = Synth base port to release.
;
;   EXIT:
;       IF Carry Clear
;           success, ownership released from EBX, EAX = 0
;       ELSE
;           carry set--fail
;           EAX = error code
;                   ADLIB_RS_Err_Bad_Synth      equ 01h
;                   ADLIB_RS_Err_Not_Yours      equ 02h
;
;   USES:
;       Flags, EAX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_Release_Synth, SERVICE

;;;;;;;;Trace_Out "VADLIBD_Release_Synth: VM #EBX  Port #DX"

        push    ecx
        push    esi

        Assert_VM_Handle ebx

        mov     eax, ADLIB_RS_Err_Bad_Synth ; assume bad things...

        call    short VADLIBD_Find_Synth        ; find the synth (EDX->ESI)
        jnz     short VADLIBD_RelSynth_Exit

        
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   ESI = pointer to control block for synth
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     eax, ADLIB_RS_Err_Not_Yours
        cmp     [esi.dwAdLibOwner], ebx         ; Q: is it owned by caller?
        jne     short VADLIBD_RelSynth_Exit     ;   N: fail!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Call the custom handler.  The handler can fail the release of the synth
;   by setting the carry and returning the appropriate error code in EAX.
;   If the carry is clear, the synth will be released.
;
;   The handler receives:
;       EBX = VM handle attempting aquire
;       ECX = 1 (query for 'release' of synth)
;       EDX = base port addr of synth
;
;   The handler may only trash EAX and Flags--ALL OTHER REGISTERS MUST BE
;   PRESERVED!
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        cmp     [esi.dwAdLibHandler], 0         ; Q: is there a handler?
        je      short VADLIBD_RelSynth_Continue ;   N: then continue

        mov     ecx, 1                          ; signal 'release'
        call    [esi.dwAdLibHandler]            ; call handler
        jc      short VADLIBD_RelSynth_Exit     ; fail if carry set!


VADLIBD_RelSynth_Continue:

        call    VADLIBD_Enable_Trapping         ; enable trapping again
        xor     eax, eax                        ; return code
        mov     [esi.dwAdLibOwner], eax         ; zero out owner VM handle

        mov     esi, ebx
        add     esi, [gdwAdLibCBOffset]
        and     [esi.dwAdLibCBFlags], not fCBAlreadyWarned


VADLIBD_RelSynth_Exit:

;;;;;;;;Trace_Out "VADLIBD_Release_Synth: return code #EAX"

        mov     si, ax
        neg     si                              ; set carry if SI != 0
        pop     esi
        pop     ecx
        ret
 
EndProc VADLIBD_Release_Synth


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_Acquire_Synth, SERVICE
;
;   DESCRIPTION:
;       This function acquires a synth for a VM.
;
;   ENTRY:
;       EBX = VM handle to own synth
;       EDX = Synth base port to acquire.
;
;   EXIT:
;       IF Carry Clear
;           success, ownership assigned to EBX, EAX = 0
;       ELSE
;           carry set--fail
;           EAX = error code
;                   ADLIB_AS_Err_Bad_Synth      equ 01h
;                   ADLIB_AS_Err_Already_Owned  equ 02h
;
;   USES:
;       Flags, EAX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_Acquire_Synth, SERVICE

;;;;;;;;Trace_Out "VADLIBD_Acquire_Synth: VM #EBX  Port #DX"

        push    ecx
        push    esi

        Assert_VM_Handle ebx

        mov     eax, ADLIB_AS_Err_Bad_Synth     ; assume bad things...

        call    short VADLIBD_Find_Synth        ; find the synth (EDX->ESI)
        jnz     short VADLIBD_AcqSynth_Exit

        
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   ESI = pointer to control block for synth
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     eax, ADLIB_AS_Err_Already_Owned
        cmp     [esi.dwAdLibOwner], 0           ; Q: is it owned?
        je      short VADLIBD_AcqSynth_Assign   ;   N: then assign

        cmp     [esi.dwAdLibOwner], ebx         ; Q: is it owned by EBX?
        je      short VADLIBD_AcqSynth_Continue ;   Y: success, no callback
        jmp     short VADLIBD_AcqSynth_Exit     ;   N: fail!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Call the custom handler.  The handler can fail the acquire of the synth
;   by setting the carry and returning the appropriate error code in EAX.
;   If the carry is clear, the synth will be acquired.
;
;   The handler receives:
;       EBX = VM handle attempting acquire
;       ECX = 0 (query for 'acquire' of synth)
;       EDX = base port addr of synth
;
;   The handler may only trash EAX and Flags--ALL OTHER REGISTERS MUST BE
;   PRESERVED!
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

VADLIBD_AcqSynth_Assign:

        cmp     [esi.dwAdLibHandler], 0         ; Q: is there a handler?
        je      short VADLIBD_AcqSynth_Continue ;   N: then continue

        xor     ecx, ecx                        ; signal 'acquire'
        call    [esi.dwAdLibHandler]            ; call handler
        jc      short VADLIBD_AcqSynth_Exit     ; fail if carry set!


VADLIBD_AcqSynth_Continue:

        mov     [esi.dwAdLibOwner], ebx         ; assign ownership
        call    VADLIBD_Disable_Trapping
        xor     eax, eax                        ; return code

VADLIBD_AcqSynth_Exit:

        mov     si, ax
        neg     si                              ; set carry if AL != 0
        pop     esi
        pop     ecx
        ret
 
EndProc VADLIBD_Acquire_Synth


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_Get_Version, SERVICE
;
;   DESCRIPTION:
;       Get VADLIBD device version.
;
;   ENTRY:
;
;   EXIT:
;       IF Carry clear
;           EAX is version; AH = Major, AL = Minor
;       ELSE
;           VADLIBD device not installed
;
;   USES:
;       Flags, EAX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_Get_Version, SERVICE

        mov     eax, (VADLIBD_Ver_Major shl 8) or VADLIBD_Ver_Minor
        clc
        ret

EndProc VADLIBD_Get_Version


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_Get_Synth_Focus, SERVICE
;
;   DESCRIPTION:
;       Return the VM handle of the current owner of an AdLib Synth. Focus
;       can be set with a Set_Device_Focus System_Control call specifying
;       the VADLIBD device.
;
;   ENTRY:
;       EDX = Base port address of synth in question.
;
;   EXIT:
;       Carry clear - EBX = VM Handle, 0 if no owner
;       Carry set - port not virtualized, EBX remains unchanged
;
;   USES:
;       Flags, EBX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_Get_Synth_Focus, SERVICE

        Trace_Out "VADLIBD_Get_Synth_Focus:  VM: #EBX  Base: #EDX"

        push    esi

        call    VADLIBD_Find_Synth
        or      esi, esi                    ; Q: found? (clear carry)
        jz      short VADLIBD_GSF_Exit      ;   N: fail call

        mov     ebx, [esi.dwAdLibOwner]     ; put owner in EBX
        stc                                 ; show no error (cmc on exit)
        Assumes_Fall_Through VADLIBD_GSF_Exit
        
VADLIBD_GSF_Exit:

        cmc                                 ; set carry if not found
        pop     esi
        ret

EndProc VADLIBD_Get_Synth_Focus


;---------------------------------------------------------------------------;
;---------------------------------------------------------------------------;
;---------------------------------------------------------------------------;

;---------------------------------------------------------------------------;
;
;   VADLIBD_Warning
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Warning

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   First check to see if warnings are enabled (default).  If they are,
;   then see if we are currently sitting in a warning waiting for the
;   user's response; if all is clear then put up the warning
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        test    [gwAdLibFlags], fAdLibDisableWarning; Q: warning disabled?
        jnz     short VADLIBD_IO_Skip_Warning       ;   Y: skip warning

        test    [gwAdLibFlags], fAdLibInWarning     ; Q: already warning?
        jnz     short VADLIBD_IO_Skip_Warning       ;   Y: skip warning
        or      [gwAdLibFlags], fAdLibInWarning     ; we are now in a warning


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Have SHELL put up an appropriate warning... this needs to be changed
;   to a contention dlg box soon!
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     eax, MB_OK or MB_ICONEXCLAMATION        ; message box flags
        mov     ecx, offset32 gszNoAccessMessage        ; string
        mov     esi, offset32 VADLIBD_Warning_Callback  ; callback
        xor     edi, edi                                ; default caption
        VxDcall SHELL_Message               

VADLIBD_IO_Skip_Warning:

        ret

EndProc VADLIBD_Warning


;---------------------------------------------------------------------------;
;
;   VADLIBD_Warning_Callback
;
;   DESCRIPTION:
;       Ensures we never do a nested warning
;
;   ENTRY:
;       EAX = Response from callback
;       EDX = Ref. Data
;
;   EXIT:
;
;   USES:
;       FLAGS 
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Warning_Callback

        and     [gwAdLibFlags], not fAdLibInWarning    ; now done with the warning
        ret

EndProc VADLIBD_Warning_Callback


;---------------------------------------------------------------------------;
;
;   VADLIBD_IO_Default
;
;   DESCRIPTION:
;       Handle IO trapping of the AdLib ports.
;
;
;   ENTRY:
;       EBX = VM Handle.
;       ECX = Type of I/O
;       EDX = Port number
;       EBP = Pointer to client register structure
;
;   EXIT:
;       EAX = data input or output depending on type of I/O
;
;   USES:
;       FLAGS
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_IO_Default

        call    VADLIBD_Find_Synth              ; get control handle in ESI

        push    eax                             ; save
        mov     eax, [esi.dwAdLibOwner]         ; get synth owner

        cmp     eax, ebx                        ; Q: does this VM own it?

ifdef DEBUG
        jne     short VADLIBD_IODef_New_Owner   ;   N: then try to assign owner
        Debug_Out "VADLIBD: #EAX OWNS ADLIB AND TRAPPING IS ENABLED!?!"
endif

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Trapping should have been disabled for the owning VM!  But, if
;   somehow we got hosed, allow access to the owner...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        je      short VADLIBD_IODef_Allow_Access


VADLIBD_IODef_New_Owner:

        or      eax, eax                        ; Q: is there already an owner?
        jnz     short VADLIBD_IODef_Not_Owner   ;   Y: yes, fail call!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   We are going to auto-assign this synth to VM that is trying to use the
;   synth; it is currently unowned.  HOWEVER, the acquire synth CAN fail
;   from a custom handler...
;
;   EAX = 0
;   EDX = port being touched
;   ESI = handle of synth being touched
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

VADLIBD_IODef_Assign_Owner:

        VxDcall VADLIBD_Acquire_Synth           ; aquire synth and shadows
        jc      short VADLIBD_IODef_Not_Owner   ;   fail acquire (and I/O)!


VADLIBD_IODef_Allow_Access:

        pop     eax                             ; restore

        Dispatch_Byte_IO Fall_Through, <short VADLIBD_IODef_Real_Out>
        in      al, dx                          ; input from physical port
        jmp     short VADLIBD_IODef_Exit


VADLIBD_IODef_Real_Out:

        out     dx, al                          ; output to physical port
        Assumes_Fall_Through VADLIBD_IODef_Exit


VADLIBD_IODef_Exit:

        ret


VADLIBD_IODef_Not_Owner:

        pop     eax

        mov     edi, ebx
        add     edi, [gdwAdLibCBOffset]
        test    [edi.dwAdLibCBFlags], fCBAlreadyWarned
        jnz     short VADLIBD_IODef_Skip_Warning    ;   Y: 

ifdef DEBUG
        mov     eax, [esi.dwAdLibOwner]             ; get AdLib owner
        Trace_Out "VADLIBD: #EBX is touching AdLib Port #DX--#EAX owns it!!"
@@:
endif

        test    [gwAdLibFlags], fAdLibInWarning     ; Q: already warning?
        jnz     short VADLIBD_IODef_Skip_Warning    ;   Y: 

        or      [edi.dwAdLibCBFlags], fCBAlreadyWarned
        call    VADLIBD_Warning

VADLIBD_IODef_Skip_Warning:

        xor     eax, eax                        ; fail input with -1 value
        dec     eax
        ret

EndProc VADLIBD_IO_Default


;---------------------------------------------------------------------------;
;---------------------------------------------------------------------------;
;---------------------------------------------------------------------------;


;---------------------------------------------------------------------------;
;
;   VADLIBD_API_Handler
;
;   DESCRIPTION:
;       This is the single entry point for a VM (pmode of rmode) to make
;       an AdLib Synth driver's life easier.
;
;   ENTRY:
;       EBX = Current VM Handle
;       EBP = Pointer to Client Register Structure.
;
;       Client_DX = Function number
;
;       And API specific Client_?? registers.
;
;   EXIT:
;       Client_Flags _PLUS_ any API specific Client_?? registers.
;
;   USES:
;       FLAGS
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_API_Handler

        movzx   eax, [ebp.Client_DX]            ; get API index
        cmp     eax, VADLIBD_API_MAX            ; Q: index in range?
        jae     short VADLIBD_API_Fail          ;   N: hmm...

        call    VADLIBD_API_Table[eax*4]        ;   Y: call appropriate API
        jc      short VADLIBD_API_Fail

        and     [ebp.Client_Flags], not CF_Mask ; clear carry
        ret


VADLIBD_API_Fail:

ifdef DEBUG
        movzx   eax, [ebp.Client_DX]            ; get API index
        Trace_Out "VADLIBD_API_Handler: Function #EAX FAILED!"
endif
        or      [ebp.Client_Flags], CF_Mask     ; set carry
        ret

EndProc VADLIBD_API_Handler


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_API_Get_Version, PMAPI, RMAPI
;
;   DESCRIPTION:
;       Version call for API entry point
;
;   ENTRY:
;       EBX = Current VM Handle
;       EBP = Pointer to Client Register Structure.
;
;       Client_DX = ADLIB_API_Get_Version (0)
;
;   EXIT:
;       Client_EFLAGS = carry clear
;       Client_AX = Version
;
;   USES:
;       FLAGS, EAX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_API_Get_Version

        Assert_Client_Ptr ebp

        VxDcall VADLIBD_Get_Version             ; get version in EAX
        mov     [ebp.Client_AX], ax             ; dump it in client's AX
        clc
        ret

EndProc VADLIBD_API_Get_Version


BeginDoc
;---------------------------------------------------------------------------;
;
;   VADLIBD_API_Acquire_Synth, PMAPI, RMAPI
;
;   DESCRIPTION:
;       Assigns ownership to VM
;
;   ENTRY:
;       EBX = Current VM Handle (VM to assign ownership to)
;       EBP = Pointer to Client Register Structure.
;
;       Client_AX = Base of synth to acquire (for example, 0388h)
;       Client_BX = Flags, must be zero!
;       Client_DX = ADLIB_API_Acquire_Synth (1)
;
;   EXIT:
;       Carry clear if success; clear if fail.
;
;       IF Client_EFLAGS = carry clear
;           success, ownership assigned
;       ELSE Client_EFLAGS = carry set
;           fail, Client_AX is error code:
;
;           ADLIB_AS_Err_Bad_Synth      equ 01h
;               The synth base specified is not being virtualized by
;               VADLIBD.
;
;           ADLIB_AS_Err_Already_Owned  equ 02h
;               The synth is currently owned by another VM.
;
;   USES:
;       Flags, EAX, EDX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;
EndDoc
BeginProc VADLIBD_API_Acquire_Synth

        Assert_Client_Ptr ebp
        movzx   eax, [ebp.Client_BX]            ; flags in EAX

ifdef DEBUG
        or      eax, eax                        ; Q: bogus flags??
        jz      short @F                        ;   N: nope
        Debug_Out 'ADLIB_API_Acquire_Synth: Reserved flags used! #EAX'
        mov     [ebp.Client_AX], -1
        stc
        ret
@@:
endif


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   EAX = flags (ignored for now)
;   EBX = VM handle to own synth
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        movzx   edx, [ebp.Client_AX]            ; synth base in EDX
        VxDcall VADLIBD_Acquire_Synth           ; assign ownership
        mov     [ebp.Client_AX], ax             ; error code
        ret                                     ; return EAX and carry state
    
EndProc VADLIBD_API_Acquire_Synth


;---------------------------------------------------------------------------;
;
;   VADLIBD_API_Release_Synth, PMAPI, RMAPI
;
;   DESCRIPTION:
;       Releases ownership of an owned synth so other VM's can use it.
;       Only the current owning VM can release a synth!
;
;   ENTRY:
;       EBX = Current VM Handle (VM to release ownership)
;       EBP = Pointer to Client Register Structure.
;
;       Client_AX = Base of synth to release (for example, 0388h)
;       Client_BX = Flags, must be zero!
;       Client_DX = ADLIB_API_Release_Synth (2)
;
;   EXIT:
;       Carry clear if success; clear if fail.
;
;       IF Client_EFLAGS = carry clear
;           success, ownership released
;       ELSE Client_EFLAGS = carry set
;           fail, Client_AX is error code:
;
;           ADLIB_RS_Err_Bad_Synth      equ 01h
;               The synth base specified is not being virtualized by
;               VADLIBD.
;
;           ADLIB_RS_Err_Not_Yours      equ 02h
;               The synth is NOT owned by callers VM.
;
;   USES:
;       Flags, EAX, EDX
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc  VADLIBD_API_Release_Synth

        Assert_Client_Ptr ebp
        movzx   eax, [ebp.Client_BX]            ; flags in EAX

ifdef DEBUG
        or      eax, eax                        ; Q: bogus flags??
        jz      short @F                        ;   N: nope
        Debug_Out 'ADLIB_API_Release_Synth: Reserved flags used! #EAX'
        mov     [ebp.Client_AX], -1
        stc
        ret
@@:
endif

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   EAX = flags (ignored for now)
;   EBX = VM handle to release synth
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        movzx   edx, [ebp.Client_AX]            ; synth base in EDX
        VxDcall VADLIBD_Release_Synth           ; release ownership
        mov     [ebp.Client_AX], ax             ; error code
        ret                                     ; return EAX and carry state

EndProc VADLIBD_API_Release_Synth



;---------------------------------------------------------------------------;
;
;   VADLIBD_Get_Synth_Array, PMAPI, RMAPI
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_API_Get_Synth_Array

SQUIRTY <FINISH: VADLIBD_API_Get_Synth_Array>

        Assert_Client_Ptr ebp

        Debug_Out "VADLIBD_API_Get_Synth_Array - NOT IMPLEMENTED!!!"



VADLIBD_API_GSA_Fail:   

        stc
        ret
    
EndProc VADLIBD_API_Get_Synth_Array


ifdef DEBUG

;---------------------------------------------------------------------------;
;              B E G I N:  D E B U G G I N G   A N N E X
;---------------------------------------------------------------------------;

;---------------------------------------------------------------------------;
;
;   VADLIBD_Debug_Dump
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;       Flags
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Debug_Dump

        pushad

        Trace_Out "VADLIBD Debug Dump-O-Matic:"
        movzx   eax, [gwAdLibFlags]
        VMMcall Debug_Convert_Hex_Binary
        Trace_Out "     gwAdLibFlags: #EAX"
        Trace_Out "            flags: 1=fAdLibInWarning   0=fAdLibDisableWarning"
        VMMcall Get_Cur_VM_Handle
        Trace_Out "       Current VM: #EBX"

        Trace_Out "Press any key to dump AdLib Synths..."
        VMMcall In_Debug_Chr
        jz      short VADLIBD_Debug_Exit
        Trace_Out " "


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   dump all synths currently registered for virtualization
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        xor     eax, eax

VADLIBD_Debug_Dump_Loop:
        
        call    VADLIBD_Dump2
        jz      short VADLIBD_Debug_Exit
        inc     eax
        cmp     eax, VADLIBD_Max_Synths
        jne     short VADLIBD_Debug_Dump_Loop

        Assumes_Fall_Through VADLIBD_Debug_Exit

VADLIBD_Debug_Exit:
        popad
        ret

EndProc VADLIBD_Debug_Dump


;---------------------------------------------------------------------------;
;
;   VADLIBD_Dump2
;
;   DESCRIPTION:
;
;   ENTRY:
;       EAX = slot number in grgdwAdLibSynths
;
;   EXIT:
;       ZF set means user hit ESC
;
;   USES:
;       Flags
;
;   HISTORY:
;       10/ 9/91     cjp     created.
;
;---------------------------------------------------------------------------;

BeginProc VADLIBD_Dump2

        pushad

        Trace_Out "ADLIB[#AL]:"

        mov     esi, grgdwAdLibSynths[eax*4]
        or      esi, esi
        jnz     short VADLIBD_D2_Valid_Synth

        Trace_Out "    (NONE)"
        jmp     VADLIBD_D2_Exit


VADLIBD_D2_Valid_Synth:

        Dump_Struc_Head
        Dump_Struc esi, wAdLibBasePort
        Dump_Struc esi, wAdLibFlags
        Dump_Struc esi, dwAdLibOwner
        Dump_Struc esi, dwAdLibHandler


VADLIBD_D2_Exit:

        Trace_Out "Press any key to next synth..."
        VMMcall In_Debug_Chr

        popad
        ret

EndProc VADLIBD_Dump2

;---------------------------------------------------------------------------;
;              E N D:  D E B U G G I N G   A N N E X
;---------------------------------------------------------------------------;
endif


VxD_CODE_ENDS

        end
