PAGE 58,132
;******************************************************************************
TITLE vtdapi.ASM - Windows/386 Virtual Timer API Device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1987, 1988, 1989
;
;   Title: VTDAPI.ASM - Provides some useful APIs to the Windows/386 Virtual 
;                        Timer Device
;
;   Version:    2.00
;
;   Date:       07-Feb-1990
;
;   Author:     RJW
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE     REV            DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   22-Feb-1989 RAL Cleaned up old 1.xx code and added new services
;   09-Aug-1989 RJW Added PM APIs
;   16-Aug-1989 RJW Split off from VTD
;   02-Feb-1990 RJW Changed APIs to work with new Timer DLL
;   11-Oct-1990 RJW Ignore "Extra"milliseconds.
;   
;==============================================================================

        .386p


;******************************************************************************
;                I N C L U D E S
;******************************************************************************

    INCLUDE VMM.INC
    INCLUDE DEBUG.INC
    INCLUDE VPICD.INC
    INCLUDE VTD.INC
    INCLUDE SYSINFO.INC

MultiMedia_OEM_ID	    EQU 0440h		       ; MS Reserved OEM # 34
VTDAPI_Device_ID	    EQU MultiMedia_OEM_ID + 2  ; VTD API Device

;******************************************************************************
;         V I R T U A L     D E V I C E   D E C L A R A T I O N
;******************************************************************************

DECLARE_VIRTUAL_DEVICE  VTDAPI, 3, 0, VTD_API_CONTROL, VTDAPI_DEVICE_ID, UNDEFINED_INIT_ORDER, ,VTD_API_PM_API_HANDLER


;******************************************************************************
;                   E Q U A T E S
;******************************************************************************
                

; Timer structure for APIs

VTD_API_Timer_Node  STRUC

VTD_API_TN_Period           dd  ?
VTD_API_TN_Resolution       dd  ?
VTD_API_TN_Inst             dd  ?
VTD_API_TN_Time_Out         dd  ?
VTD_API_TN_Event            dd  ?
VTD_API_TN_VM               dd  ?
VTD_API_TN_Call_Back_IP     dd  ?
VTD_API_TN_Call_Back_CS     dw  ?
VTD_API_TN_Flags            dw  ?
VTD_API_TN_Handle           dw  ?
VTD_API_TN_To_Go            dd  ?
VTD_API_Timer_Node  ENDS


if 0
SQUIRT                      EQU 1
endif

Max_Timer_Count             EQU  8
MASKFILTER                  equ  0007h	; Mask to filter counter in IDs
MASKINCREMENT               equ  0008h  ; Increment for counter ID mask
TIME_ONESHOT	            equ  0   ; program timer for single event
TIME_PERIODIC	            equ  1   ; program for continuous periodic event

TIME_CALLBACK	            equ  0   ; call specified function back to signal event
TIME_SYSCB                  equ  2   ; use windows timer events
TIME_INPROGRESS             equ  16 
TIME_STOPPING               equ  32

TIMERR_BASE             equ  96

TIMERR_NOERROR   equ  0                ; no error
TIMERR_NOCANDO   equ  (TIMERR_BASE+1)  ; the requested operation wasn't executed
TIMERR_STRUCT    equ  (TIMERR_BASE+33) ; time struct size


;******************************************************************************
;                L O C A L    D A T A
;******************************************************************************


;==============================================================================

VxD_DATA_SEG

;	This structure is used to keep track of the timer slots in use, and to
;	be able to quickly allocate a unique timer ID.
EventSlots	dw	?

VTD_API_Timer_List          dd  0           ; list of timer callbacks 
VTD_API_Timer_Mask          dw  0           ; ever incrementing timer ID mask
VTD_API_ALIVE               dd  1           ; flag is set if the Vxd has had a fatal error


VTD_Min_TimeOut             dd  0
VTD_Max_TimeOut             dd  0

; API table

VTD_API_PM_API_Table LABEL DWORD

    dd    offset32 VTD_API_Get_Version
    dd    offset32 VTD_API_Begin_Min_Int_Period
    dd    offset32 VTD_API_End_Min_Int_Period
    dd    offset32 VTD_API_Get_Int_Period
    dd    offset32 VTD_API_Get_Sys_Time
    dd    offset32 VTD_API_Timer_Start
    dd    offset32 VTD_API_Timer_Stop

VTD_API_PM_API_MAX          EQU ($-VTD_API_PM_API_Table)/4


VxD_DATA_ENDS


max MACRO 
    sub     eax, ecx
    cdq
    not     edx
    and     eax, edx
    add     eax, ecx
    ENDM



min MACRO 
    sub     eax, ecx
    cdq
    and     eax, edx
    add     eax, ecx
    ENDM

Simulate_DWORD_Push macro                          ; push eax
    ror     eax,16
    VMMcall Simulate_Push                          ; HIWORD(inst. data)
    ror     eax,16
    VMMcall Simulate_Push                          ; LOWORD(inst. data)
    ENDM

;******************************************************************************
;                C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI
;
; @asm      VTD_API_Init_Complete | This function is called at the 
;           Init_Complete phase of WIN386 initialization. It allocates and 
;           initializes the VTD_API structures.
;            
; @reg      EBX | System VM Handle
;
; @rdesc    Register values at return:
;
; @reg      FLAGS | Flags defined at return:
;
; @flag     NC | Succeeded in initializing VxD
;
; @flag     CY | Failed to initializing VxD
;
; @uses     FLAGS 
;
; @xref     VTD_API_Control
;
;******************************************************************************


BeginProc VTD_API_Init_Complete

    pushad

    VxDCall VTD_Get_Version
    or      eax, eax
    jz      SHORT VTD_API_Create_Exit

    mov     [VTD_Min_TimeOut], ebx
    mov     [VTD_Max_TimeOut], ecx

; Initialize timer slots
    mov     EventSlots, 00ffh
    .errnz  Max_Timer_Count-8

; Create a list on which we will store information about clients that
; we have to call back.

    mov     eax, LF_ALLOC_ERROR                    
    mov     ecx, SIZE VTD_API_Timer_Node        ; ECX = Size of each node
    VMMcall List_Create                         ; Create the timer list
                                        
                                                ; Q: Was the list created?
    jc      SHORT VTD_API_List_Create_Error     ;  N: Fatal error
    mov     VTD_API_Timer_List,esi              ;  Y: Save the list handle

VTD_API_Create_Exit:

    popad
    ret

VTD_API_List_Create_Error:

    xor     eax, eax
    mov     [VTD_API_ALIVE], eax
    jmp     VTD_API_Create_Exit

EndProc VTD_API_Init_Complete

VxD_ICODE_ENDS


VxD_CODE_SEG


;******************************************************************************
;
; @doc      INTERNAL      VTDAPI
;
; @asm      VTD_API_PM_API_Handler | This is the single entry point for VMs
;           executing in protect-mode.
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      CLIENT_AX | VTD API Index. 
;  
; @reg      CLIENT_ES:CLIENT_(E)BX | API specific parameters or NULL
;
; @rdesc    Refer to specific APIs for client register values at return.
;           Normally, the return value will be contained in Client_AX. A
;           return value of 0 indicates that the API failed or
;           was called incorrectly.
;
; @uses     FLAGS 
;
;******************************************************************************

BeginProc VTD_API_PM_API_Handler
 
    mov     eax, [VTD_API_ALIVE]               
    or      eax,eax                             ; Q: Fatal flag set?
    jz      SHORT VTD_API_Handler_Error         ;  Y: Fail call.
    movzx   eax, [ebp.Client_AX]                ;  N: Get API index

    cmp     eax, VTD_API_PM_API_MAX             ; Q: index in range?
    jae     SHORT VTD_API_Handler_Error         ;  N: Fail call.

    mov     [ebp.Client_AX], 1
    mov     cx,[ebp.Client_ES]                  ; Q: Null Parameters?
    or      cx,[ebp.Client_ES]                  ;  Y: Don't call map_flat
    jz      SHORT VTD_API_Handler_Null_Parms


    Client_Ptr_Flat edi, es, bx                 ;  N: EDI -> parameter struc.

VTD_API_Handler_Null_Parms:

    call    VTD_API_PM_API_Table[eax*4]         ; Call appropriate API
    ret

VTD_API_Handler_Error:

    xor     eax, eax                            ; EAX is not always 0 here
    mov     [ebp.Client_AX], ax
    ret

EndProc VTD_API_PM_API_Handler

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI    API 
;
; @asm      VTD_API_Get_Version | This function returns the version
;           number of the device, the shortest interrupt period supported by
;           the device and the longest interrupt period supported by the 
;           device.
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      EDI | Points to Client Allocated Request of the form:
;   
;           Request Struc
;               VTD_API_Version     dd
;               VTD_API_Min_Period  dd
;               VTD_API_Max_Period  dd
;           Request Ends  
;
; @reg      CLIENT_AX | VTD API Index. 
;       
; @rdesc    Request Structure is modified.
;
; @uses     FLAGS 
;
; @xref     VTD_API_PM_API_Handler
;
;******************************************************************************

VTD_API_Get_Version_Parameters STRUC
VTD_API_Version     dd  ?
VTD_API_Min_Period  dd  ?
VTD_API_Max_Period  dd  ?
VTD_API_Get_Version_Parameters ENDS

BeginProc VTD_API_Get_Version

    VxDcall VTD_Get_Version
    mov     [edi.VTD_API_Version],  eax
    mov     [edi.VTD_API_Min_Period], ebx
    mov     ecx, 0FFFFh
    mov     [edi.VTD_API_Max_Period], ecx
    mov     [ebp.Client_AX], 1                  ; return non-zero on success           
    ret

EndProc VTD_API_Get_Version

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI    API
;
; @asm      VTD_API_Begin_Min_Int_Period | This function provides an 
;           API for VMs to set the minimum interrupt period being used 
;           by WINDOWS 386
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      CLIENT_AX | VTD API Index. 
;
; @reg      EDI | Points to dword Interrupt Period in mS
;       
; @rdesc    Request structure is not modified. Client Registers at return:
;   
; @reg      CLIENT_AX | 0 if period not set.  
;
; @uses     FLAGS 
;
; @xref     VTD_API_PM_API_Handler, VTD_API_End_Min_Int_Period
;
; @comm     When this service is called, if the interrupt period specified
;           is lower than the current timer interrupt frequency, the 
;           interrupt period will be set to the new frequency.
;
;           Until a matching "End_Min_Int_Period" call is made, the timer
;           interrupt frequency is guaranteed to never be slower than the 
;           value specified.
;
;           A VM should call this API only once before calling 
;           "End_Min_Int_Period".
;
;           WARNING!  Fast timer interrupt Periods can be very, very 
;           expensive in terms of total system performance.  For example, 
;           on some machines a timer interrupt of 1ms will degrade total 
;           machine throughput by 10% and disk I/O by up to 50%.
;
;******************************************************************************

BeginProc VTD_API_Begin_Min_Int_Period

    movzx   eax, [edi]                          ; DO some bounds checks
    mov     ecx, [VTD_Min_TimeOut]
    max                 
    mov     ecx, [VTD_Max_TimeOut]
    min     

    VxDcall VTD_Begin_Min_Int_Period            ; Q: Rate set?
    jnc     SHORT BMIP_Exit                     ;  Y: leave CLIENT_AX set
    xor     eax, eax

BMIP_Exit:

    mov     [ebp.Client_ax], ax                 ;  N: clear CLIENT_AX on error
    ret

EndProc VTD_API_Begin_Min_Int_Period

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI       API
;
; @asm      VTD_API_End_Min_Int_Period | This function provides an 
;           API for VMs to clear the minimum interrupt period being used 
;           by WINDOWS 386 which was previously set by a call to 
;           Begin_Min_Int_Period
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      CLIENT_AX | VTD API Index.
;       
; @reg      EDI | Points to dword Interrupt Period in mS
;
; @rdesc    Request Structure is not modified. Client Registers at return. 
;   
; @reg      CLIENT_AX | 0 if new period not set. (normally means this is an
;           unmatched request), period set otherwise.
;
; @uses     FLAGS 
;
; @xref     VTD_API_PM_API_Handler, VTD_API_Begin_Min_Int_Period
;
;******************************************************************************

BeginProc VTD_API_End_Min_Int_Period

    movzx   eax, [edi]                          
    mov     ecx, [VTD_Min_TimeOut]
    max                             
    mov     ecx, [VTD_Max_TimeOut]
    min     

    VxDcall VTD_End_Min_Int_Period              ; Q: Rate cleared ok?
    jnc     SHORT EMIP_Exit                     ;  Y: leave CLIENT_AX set
    xor     eax, eax

EMIP_Exit:

    mov     [ebp.Client_ax], ax                 ;  N: clear CLIENT_AX 
    ret

EndProc VTD_API_End_Min_Int_Period

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI      API
;
; @asm      VTD_API_Get_Int_Period | This function provides an 
;           API for VMs to query the current minimum interrupt period
;           being used by WINDOWS 386.
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      EDI | Ignored
;   
; @reg      CLIENT_AX | VTD API Index.
;       
; @rdesc    Client Registers at return. 
;   
; @reg      CLIENT_DX:CLIENT_AX | Current period
;
; @uses     FLAGS 
;
; @xref     VTD_API_PM_API_Handler
;
;******************************************************************************

BeginProc VTD_API_Get_Int_Period

    xor     eax, eax
    VxDcall VTD_Get_Interrupt_Period
    mov     edx,eax
    shr     edx,16
    mov     WORD PTR [ebp.Client_dx],dx
    mov     WORD PTR [ebp.Client_ax],ax
    ret

EndProc VTD_API_Get_Int_Period

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI        API
;
; @asm      VTD_API_Get_Sys_Time | This function provides an 
;           API for VMs to query the current WINDOWS 386 system time 
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      EDI | Ignored
;   
; @reg      CLIENT_AX | VTD API Index.
;       
; @rdesc    Client Registers at return. 
;   
; @reg      CLIENT_DX:CLIENT_AX | Current system time
;
; @uses     FLAGS 
;
; @xref     VTD_API_PM_API_Handler
;
;******************************************************************************

BeginProc VTD_API_Get_Sys_Time

    xor     eax, eax
    VMMcall Get_System_Time
    mov     edx,eax
    shr     edx,16
    mov     WORD PTR [ebp.Client_dx],dx
    mov     WORD PTR [ebp.Client_ax],ax
    ret

EndProc VTD_API_Get_Sys_Time

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI        API
;
; @asm      VTD_API_Timer_Async | This function allows VMs to 
;           register a timer callback which will be called once after
;           a given number of ms.
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      EDI | Points to Client Allocated Request of the form:
;   
;           Request Struc                      
;               VTD_API_Timer_Period        dd  ms until call back
;               VTD_API_Timer_Resolution    dd  accuracy of delay in ms
;               VTD_API_Timer_Inst          dd  instance data for call back
;               VTD_API_Timer_IP            dd  address of call back
;               VTD_API_Timer_CS            dw
;           Request Ends  
;
; @reg      CLIENT_AX | VTD API Index. 
;       
; @rdesc    Client Registers at return:
;
; @reg      CLIENT_AX | Handle to timer so that it can be stopped
;
; @uses     FLAGS EAX ECX EDX ESI
;
; @xref     VTD_API_PM_API_Handler, VTD_API_Timer_Stop
;
;******************************************************************************

; for now this function takes a rather ugly structure that only works well
; with use16 VMs. This is for compatibility with the '286 code and should
; be changed sometime

;VTD_API_Timer_Parameters STRUC
;VTD_API_Timer_Period       dd  ?
;VTD_API_Timer_Resolution   dd  ?
;VTD_API_Timer_Inst         dd  ?
;VTD_API_Timer_IP           dd  ?
;VTD_API_Timer_CS           dw  ?
;VTD_API_Timer_Parameters ENDS

VTD_API_Timer_Parameters STRUC
VTD_API_Timer_Period       dw  ?
VTD_API_Timer_Resolution   dw  ?
VTD_API_Timer_IPCS         dd  ?
VTD_API_Timer_Inst         dd  ?
VTD_API_Timer_Flags        dw  ?
VTD_API_Timer_Parameters ENDS

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI        API
;
; @asm      VTD_API_Timer_Start | This function allows VMs to 
;           register a timer callback which will be called at periodic
;           intervals.      
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      EDI | Points to Client Allocated Request of the form:
;   
;           Request Struc                      
;               VTD_API_Timer_Period        dd  ms between call backs
;               VTD_API_Timer_Resolution    dd  accuracy of delay in ms
;               VTD_API_Timer_Inst          dd  instance data for call back
;               VTD_API_Timer_IP            dd  address of call back
;               VTD_API_Timer_CS            dw
;           Request Ends  
;
; @reg      CLIENT_AX | VTD API Index. 
;       
; @rdesc    Client Registers at return:
;
; @reg      CLIENT_AX | Handle to timer so that it can be stopped
;
; @uses     FLAGS EAX ECX EDX ESI
;
; @xref     VTD_API_PM_API_Handler, VTD_API_Timer_Stop
;
;******************************************************************************


BeginProc VTD_API_Timer_Start

IFDEF SQUIRT
    trace_out "start"
ENDIF

    bsf     dx, EventSlots			; Look for free slot
    jz      VTD_API_Timer_Abort			;   N: Exit w/error

@@:
    add     VTD_API_Timer_Mask, MASKINCREMENT	; Create a non-zero ID mask
    jz      @b
    .errnz  Max_Timer_Count-8
    or      dx, VTD_API_Timer_Mask		; Put ID and mask together

    mov     esi,VTD_API_Timer_List              ; allocate a new timer node
    VMMcall List_Allocate                       ; Q: Allocated?
    jc      VTD_API_Timer_Abort                 ;    N: Exit w/error
    VMMcall List_Attach_Tail                    ; attach to timer list
    mov     [eax.VTD_API_TN_Handle], dx		; assign allocated timer ID
    mov     edx,eax                             ; edx = new timer node

; ----------------------------------------------------
; callback fn, instance data, calling vm and flags

    mov     ax, word ptr [edi.VTD_API_Timer_IPCS+2]
    mov     [edx.VTD_API_TN_Call_Back_CS], ax

    movzx   eax, word ptr [edi.VTD_API_Timer_IPCS]
    mov     [edx.VTD_API_TN_Call_Back_IP], eax

    mov     eax, [edi.VTD_API_Timer_Inst]
    mov     [edx.VTD_API_TN_Inst], eax

    mov     [edx.VTD_API_TN_VM], ebx
    mov     ax, word ptr [edi.VTD_API_Timer_Flags]
    and     ax, NOT (TIME_INPROGRESS OR TIME_STOPPING)
    mov     [edx.VTD_API_TN_Flags], ax
    xor     eax, eax
    mov     [edx.VTD_API_TN_Event], eax         ; clear VM event handle

;------------------------------
; Check to see if the period is within bounds

    movzx   eax, [edi.VTD_API_Timer_Period]
    mov     ecx, [VTD_Min_TimeOut]
    cmp     eax, ecx                            ; Q: period >= than minimum?
    jb      VTD_API_Timer_Not_Set               ;  N: Fail call
    mov     [edx.VTD_API_TN_Period], eax

;-----------------------------
; resolution 

    movzx   eax, [edi.VTD_API_Timer_Resolution]
    push    edx
    or      eax, eax
    jnz     SHORT VTD_API_Start_Check_Max
    movzx   eax, [edi.VTD_API_Timer_Period]

VTD_API_Start_Check_Max:

    movzx   ecx, [edi.VTD_API_Timer_Period]
    min
    mov     ecx, [VTD_Max_TimeOut]
    min     
    pop     edx
    mov     [edx.VTD_API_TN_Resolution], eax
    VxDcall VTD_Begin_Min_Int_Period            ; Q: requested resolution set?
    jc      SHORT VTD_API_Timer_Not_Set         ;  N: Fail call

;------------------------------------------------------
; time-out - we may need lots of time-outs for a period
;            since the max timeout is currently 55 ms.
   
    movzx   eax, [edi.VTD_API_Timer_Period]
    push    eax                                ; period
    push    edx                                ; node
    mov     ecx, [VTD_Max_TimeOut]
    min                                        ; min (period, max timeout)
    pop     edx
    pop     ecx                                ; ecx = total period
    sub     ecx, eax
    mov     [edx.VTD_API_TN_To_Go], ecx        ; period - timeouts so far
    mov     esi, OFFSET32 VTD_API_Global_Time_Out_Call_Back
    VMMcall Set_Global_Time_Out
    mov     [edx.VTD_API_TN_Time_Out], esi     
    or      esi, esi                           ; Q: Time Out created?
    jz      SHORT VTD_API_Time_Out_Not_Set     ;  N: Fail call

;----------------------------------------------------
; Return the id so that the client can stop the timer.

    movzx   ecx, [edx.VTD_API_TN_Handle]
    mov     WORD PTR [ebp.Client_AX], cx
    and     ecx, MASKFILTER			; Reset bit for slot used
    .errnz  Max_Timer_Count-8
    xor     edx, edx
    inc     edx
    shl     dx, cl
    not     edx
    and     EventSlots, dx			; Reset specific slot bit
    clc
    ret

VTD_API_Time_Out_Not_Set:

    mov     eax, [edx.VTD_API_TN_Resolution]
IFDEF SQUIRT
    trace_out   "time_out not set"
ENDIF

    VxDcall VTD_End_Min_Int_Period

VTD_API_Timer_Not_Set:

    mov     esi, VTD_API_Timer_List
    mov     eax, edx
    VMMcall List_Remove
    VMMcall List_Deallocate

VTD_API_Timer_Abort:

    xor     eax, eax
    mov     [ebp.Client_AX], ax                 ; return NULL
    ret
    
EndProc VTD_API_Timer_Start


BeginProc VTDAPI_Remove_Timer

IFDEF SQUIRT
    trace_out   "VTDAPI_Remove_Timer"
ENDIF

    push    eax
    mov     eax,[eax.VTD_API_TN_Resolution]     ; EAX = period to cancel
    VxDcall VTD_End_Min_Int_Period
    pop     eax
    movzx   ecx, [eax.VTD_API_TN_Handle]	; Save timer ID first
    mov     esi, VTD_API_Timer_List
    VMMCall List_Remove
    VMMCall List_Deallocate
    and     ecx, MASKFILTER			; Retrieve index slot used
    xor     eax, eax				; Set specific slot bit
    inc     eax
    shl     ax, cl
    or      EventSlots, ax
    ret
 
EndProc VTDAPI_Remove_Timer


;******************************************************************************
;
; @doc      INTERNAL      VTDAPI        API
;
; @asm      VTD_API_Timer_Stop | This function allows VMs to      
;           stop a previously registered periodic or asynchronous timer. 
;           The timer handle is invalid after this call and must not be 
;           reused
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      CLIENT_AX | VTD API Index. 
;
; @reg      EDI | pts to word containing timer handle
;       
; @rdesc    Client Registers at return:
;
; @reg      CLIENT_AX | -1 if timer not stopped
;
; @uses     FLAGS  EAX EDX ESI ECX
;
; @xref     VTD_API_PM_API_Handler, VTD_API_Timer_Start, VTD_API_Timer_Async
;
;******************************************************************************

BeginProc VTD_API_Timer_Stop

IFDEF SQUIRT
    trace_out "stop"
ENDIF

    mov     cx, word ptr [edi]                 ; ECX = handle of timer node
    
    mov     esi, VTD_API_Timer_List            
    VMMCall List_Get_First
    jz      SHORT Invalid_Timer_Handle

; -------------------------------------------
; find the node in the list with the given id.

Scan_Timer_List:

    cmp     cx, [eax.VTD_API_TN_Handle]
    je      SHORT Timer_List_Got_It

    VMMCall List_Get_Next
    jnz     Scan_Timer_List

Invalid_Timer_Handle:

IFDEF SQUIRT
    trace_out "stop - handle not valid"
ENDIF

    xor     eax, eax
    mov     ax,TIMERR_NOCANDO
    mov     [ebp.Client_AX], ax
    ret
    
Timer_List_Got_It:

IFDEF SQUIRT
    trace_out "cancelling in stop"
ENDIF

;-------------------------------------------
; get rid of outstanding global event

    xor     esi, esi
    xchg    esi, [eax.VTD_API_TN_Time_Out]
    VMMCall Cancel_Time_Out

;-------------------------------------------
; get rid of outstanding vm event

    xor     esi, esi
    xchg    esi, [eax.VTD_API_TN_Event]
    VMMCall Cancel_Priority_VM_Event


;-------------------------------------------
; set the stop flag

    or      [eax.VTD_API_TN_Flags], TIME_STOPPING

    movzx   esi, [eax.VTD_API_TN_Flags]
    test    esi, TIME_INPROGRESS
    jnz     SHORT Timer_Stop_Done

; -------------------------------------------
; remove node from list

IFDEF SQUIRT
    trace_out "removing in stop"
ENDIF

    call    VTDAPI_Remove_Timer

Timer_Stop_Done:

    xor     eax, eax
    mov     [ebp.Client_AX], ax
    ret

EndProc VTD_API_Timer_Stop

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI
;
; @asm      VTD_API_Global_Time_Out_Call_Back | This function is called by
;           the VMM when a time out scheduled on behalf of a timer has 
;           occurred
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      ECX | Number of extra milliseconds that have elapsed
;       
; @reg      EDX | Reference Data (points to timer node)
;   
; @xref     VTD_API_Timer_Event
;
;******************************************************************************
BeginProc VTD_API_Global_Time_Out_Call_Back

    xor     edi, edi

;----------------------------------------------------------
; if the amount of time left to go at this time-out is greater
; than zero then schedule next timeout. Otherwise set another
; time-out if it is a periodic timer and call the user back

    xor     eax, eax
    mov     [edx.VTD_API_TN_Time_Out], eax      ; ESI = handle to timeout 

VTD_TO_Handle:

    mov     eax, [edx.VTD_API_TN_To_Go]         ; Q: time to call VM?
    or      eax, eax                            ; EAX = to go
    jle     SHORT Add_Period                          

; If this period is greater than the maximum timeout then subtract the 
; extra milliseconds so that the cumulative error is not going to mess 
; us up. Don't bother if the period has completed because we don't try
; to track cumulative error across periods since it doesn't work for
; short interrupts very well.

    push    edx
    push    eax
    mov     eax, [edx.VTD_API_TN_Resolution]    ; cumulative error greater  
    min                                         ; than this is probably 
    mov     ecx, eax                            ; junk.
    pop     eax
    pop     edx
    sub     eax, ecx
    jmp     SHORT Skip_Adjust                   ;  N: schedule another timeout

;----------------------------------------------------------
; the period has completed - prepare for next period if the  
; timer is periodic                                                 

Add_Period:

    test    [edx.VTD_API_TN_Flags], TIME_PERIODIC
    jz      SHORT VTD_API_Schedule_VM_Event     

;----------------------------------------------------------
; periodic timers only from here until Schedule_VM_Event

    mov     eax, [edx.VTD_API_TN_Period]        ; EAX = period - amount we missed by
    inc     edi       
    
Skip_Adjust:

    push    edi
    push    eax                                 ; time to go until end of next period
    push    edx
    mov     ecx, [VTD_Max_TimeOut]
    min                                         ; eax = min(maxperiod, togo)
    mov     ecx, [VTD_Min_TimeOut]
    max                                         ; eax = max(timeout, mintimeout)

    pop     edx                                 
    pop     ecx                                 ; ecx = togo
    sub     ecx, eax                            ; ecx = togo - timeout
    mov     [edx.VTD_API_TN_To_Go], ecx
   
    mov     esi, OFFSET32 VTD_API_Global_Time_Out_Call_Back
    VMMcall Set_Global_Time_Out
    mov     [edx.VTD_API_TN_Time_Out], esi      ; should check this is okay
    pop     edi                       
    or      edi, edi                                  
    jz      SHORT VTD_Skip_Event                      

VTD_API_Schedule_VM_Event:

;----------------------------------------------
; if a previously scheduled callback has not yet 
; occurred or is in progress then discard this one.

    movzx   esi, [edx.VTD_API_TN_Flags]
    test    esi, TIME_INPROGRESS
    jnz     SHORT VTD_Skip_Event 
    mov     esi, [edx.VTD_API_TN_Event]
    or      esi, esi
    jnz     SHORT VTD_Skip_Event 

    or      [edx.VTD_API_TN_Flags], TIME_INPROGRESS

;-----------------------------------------------
; schedule a high priority event which will enter
; the VM when interrupts are enabled

IFDEF SQUIRT
    trace_out "scheduling"
ENDIF
    mov     esi, OFFSET32 VTD_API_Timer_Event   ; call the relevant VM
    mov     ebx, [edx.VTD_API_TN_VM]
    mov     eax, Time_Critical_Boost
    mov     ecx, PEF_Wait_For_STI 
    VMMCall Call_Priority_VM_Event
    mov     [edx.VTD_API_TN_Event], esi         ; will be 0 if already called

VTD_Skip_Event:

    ret

EndProc VTD_API_Global_Time_Out_Call_Back

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI
;
; @asm      VTD_API_Timer_Event | This function is called by
;           the VMM when a time out scheduled on behalf of a VM timer has 
;           occurred and the VM is about to be reentered
;
; @reg      EBX | Current VM Handle
; 
; @reg      EBP | Pointer to Client Register Structure. 
;
; @reg      EDX | Reference Data (points to timer node)
;   
; @xref     VTD_API_Timer_Event_Done
;
;******************************************************************************

BeginProc VTD_API_Timer_Event

IFDEF SQUIRT0
    trace_out "event"
ENDIF

    Assert_VM_Handle    EBX

    xor     eax, eax
    mov     [edx.VTD_API_TN_Event], eax      

    Push_Client_State

    VMMCall Begin_Nest_Exec
    
    and    [ebp.Client_EFLAGS], NOT (TF_Mask+DF_Mask); Clear trace bit
                                                     ; and also the direction

    xor    eax, eax
    mov    [ebp.Client_EBP], eax	             ; Turn off Windows BP chain chasing

    test   [edx.VTD_API_TN_Flags], TIME_SYSCB
    jnz    VTD_Timer_Sys

;------------------------------
; check the callback address
    lar    ax,[edx.VTD_API_TN_Call_Back_CS]
    jnz    SHORT @f
    test   ax,0800H                    ; test for code/data selector
    jnz    SHORT Valid_Timer_Callback
@@:
    mov    eax,edx
    test   [eax.VTD_API_TN_Flags], TIME_PERIODIC
    jz     Clean_Up_Oneshot

; get rid of outstanding global event

    xor    esi, esi
    xchg   esi, [eax.VTD_API_TN_Time_Out]
    VMMCall Cancel_Time_Out

; get rid of outstanding vm event

    xor    esi, esi
    xchg   esi, [eax.VTD_API_TN_Event]
    VMMCall Cancel_Priority_VM_Event
    jmp    SHORT Event_Ready

Valid_Timer_Callback:
;------------------------------
; call a user supplied function

; push the timer id

    movzx   eax, [edx.VTD_API_TN_Handle]
    VMMcall Simulate_Push                          ; idTimer = HIWORD(timer id)

    xor     eax,eax
    VMMcall Simulate_Push                          ; msg = 0

; push the instance data

    mov     eax, [edx.VTD_API_TN_Inst]
    Simulate_DWORD_Push                            ; dwUser

    xor     eax, eax
    Simulate_DWORD_Push                            ; dw1
    Simulate_DWORD_Push                            ; dw2

    jmp     SHORT Timer_Do_It

;--------------------------------
; call system timer

VTD_Timer_Sys:

; put handle in ax
IFDEF SQUIRT
    trace_out "system timer"
ENDIF

    mov     ax, [edx.VTD_API_TN_Handle]
    mov     [ebp.Client_AX], ax

;--------------------------------
; ok, go for it


Timer_Do_It:

     mov     eax, edx
     mov     cx, [eax.VTD_API_TN_Call_Back_CS]
     movzx   edx, word ptr [eax.VTD_API_TN_Call_Back_IP]
     VMMCall Simulate_Far_Call
     test    [eax.VTD_API_TN_Flags], TIME_PERIODIC
     jnz     SHORT Event_Ready

Clean_Up_Oneshot:
; ----------------
; clean up oneshot 

IFDEF SQUIRT
    trace_out "event cancelled it"
ENDIF
    call    VTDAPI_Remove_Timer
    xor     eax, eax

Event_Ready:

    VMMCall Resume_Exec
    VMMCall End_Nest_Exec
    Pop_Client_State
    
    or      eax, eax                            ; periodic if eax
    jz      SHORT Event_Outa

IFDEF SQUIRT
    trace_out "clearing"
ENDIF

    and     [eax.VTD_API_TN_Flags], NOT TIME_INPROGRESS   ; allow next event

    test    [eax.VTD_API_TN_Flags], TIME_STOPPING
    jz      SHORT Event_Outa
    
IFDEF SQUIRT
    trace_out "removing in event"
ENDIF

    call    VTDAPI_Remove_Timer

Event_Outa:
    
    ret

EndProc VTD_API_Timer_Event

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI
;
; @asm      VTD_API_Control | This is the dispatch point for VM state change
;           messages to the device
;   
; @xref     VTD_API_Init_Complete VTD_API_Debug_Query
;
;******************************************************************************

BeginProc VTD_API_Control

    Control_Dispatch Init_Complete, VTD_API_Init_Complete

IFDEF DEBUG
    
    Control_Dispatch Debug_Query, VTD_API_Debug_Query

ENDIF

    clc
    ret

EndProc VTD_API_Control

;******************************************************************************
;            D E B U G G I N G   C O D E
;******************************************************************************

IFDEF DEBUG

Dump_Var MACRO Var_Name
IF SIZE Var_Name EQ 4
    mov         edx, [Var_Name]
ELSE
    movzx       edx, [Var_Name]
ENDIF
    Trace_Out   "#EDX   &Var_Name"
    ENDM

;******************************************************************************
;
; @doc      INTERNAL      VTDAPI
;
; @asm      VTD_API_Debug_Query | Device specific debug routine.
;   
;******************************************************************************

BeginProc VTD_API_Debug_Query

    push    edx
    Dump_Var VTD_API_Timer_List
    or      edx, edx
    jz      DQ_No_Timer_List
    Trace_Out "---------"
    mov     esi, edx
    VMMcall List_Get_First
    jz      DQ_No_Timer_List

DQ_Timer_List_Loop:
    
    mov     edx, [eax.VTD_API_TN_Period]
    Trace_Out "#EDX   period"
    mov     edx,[ eax.VTD_API_TN_Resolution]
    Trace_Out "#EDX   resolution"
    mov     edx,[eax.VTD_API_TN_Inst]
    Trace_Out "#EDX   instance data"
    mov     edx, [eax.VTD_API_TN_Time_Out]
    Trace_Out "#EDX   time out handle"
    mov     edx, [eax.VTD_API_TN_VM]
    Trace_Out "#EDX   vm handle"
    mov     edx, [eax.VTD_API_TN_Call_Back_IP]
    Trace_Out "#EDX   callback IP"
    movzx   edx, [eax.VTD_API_TN_Call_Back_CS]
    Trace_Out "#DX   callback CS"
    movzx   edx, [eax.VTD_API_TN_Flags]
    Trace_Out "#DX   Flags"
    movzx   edx, [eax.VTD_API_TN_Handle]
    Trace_Out "#DX   Handle"
    mov     edx, [eax.VTD_API_TN_Event]
    Trace_Out "#EDX   callback event"
    Trace_Out "---------"

    VMMcall List_Get_Next
    jnz     DQ_Timer_List_Loop

DQ_No_Timer_List:
    
    pop     edx
    ret

EndProc VTD_API_Debug_Query

ENDIF

VxD_CODE_ENDS


        end
