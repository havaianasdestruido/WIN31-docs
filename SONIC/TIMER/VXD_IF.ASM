PAGE 58,132
;******************************************************************************
TITLE vxd_if.asm -
;******************************************************************************
;
;   Copyright (C) MICROSOFT Corp., . All rights reserved.1989
;
;   Title:      vxd_if.asm - part of the "timer DLL"
;
;               This module contains assembler routines used
;               to interface with the WIN386 VTDAPI device
;
;   Version:    2.00
;
;   Date:       09-Aug-1989
;
;   Author:     RJW (robwi)
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE     REV            DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   04-Aug-1989 RJW original
;   08-Jan-1990 RJW modified for level 1 
;
;==============================================================================

?PLM=1
?WIN=0
?DF=1
PMODE=1

.xlist
include cmacros.inc
include windows.inc
include mmddk.inc
include mmsystem.inc
include vtdapi.inc
include timer.inc
.list

; constants needed to find VxD

MultiMedia_OEM_ID   EQU 0440h                   ; MS Reserved OEM # 34
VTDAPI_Device_ID    EQU MultiMedia_OEM_ID + 2   ; VTD API Device

sBegin Data

VTD_API_Entry       dd    ?         ; the api entry point is stored here

sEnd Data

sBegin  CodeInit
        assumes cs,CodeInit
        assumes ds,Data
        assumes es,nothing

;******************************************************************************
;
;  @doc     INTERNAL    TIMER
;
;  @api     DWORD | GetVxDApiEntryPt |  This function uses the
;           WIN386 INT 2F API to determine the API entry point of an
;           installed VxD given the virtual device ID of the VxD
;
;  @parm    WORD  | wDeviceID
;
;           Device ID's are a combination of OEM # and device # in the form:
;
;               xOOOOOOOOOODDDDD
;
;           The high bit of the device ID is reserved for future use.  The 
;           next 10 bits are the OEM # which is assigned by Microsoft.  
;           The last 5 bits are the device #.  This allows each OEM to 
;           create 32 unique devices.  If an OEM is creating a replacement 
;           for a standard device, then it should re-use the standard ID 
;           listed in VMM.INC.  Microsoft reserves the first 16 OEM #'s 
;           (0 thru 0Fh)
;
;  @rdesc   Returns far ptr to device API entry point in dx:ax
;
;==============================================================================

cProc GetVxDApiEntryPt,<NEAR, PUBLIC>,<di>

ParmW wDeviceID

cBegin
        xor     di,di
        mov     es,di
        mov     ax,1684h                 ; Get Device API Entry Point
        mov     bx,wDeviceID             ; Virtual Device ID
        int     2Fh                      ; call WIN/386 INT 2F API
        mov     dx,es                    ; return farptr
        mov     ax,di
cEnd

;******************************************************************************
;
;  @doc     INTERNAL    TIMER
;
;  @api     DWORD | VTDAPI_GetEntryPt | This function uses the WIN386 INT 2F
;           API to determine the API entry point of the VTD API VxD. The
;           returned far ptr is stored in the global variables; VTD_API_Seg
;           and VTD_API_Offset.
;           
;           It is called at DLL load time by the libinit function
;
;  @rdesc   Far ptr to VTD API entry point in dx:ax. If this is 0 then
;           the VxD is not present.
;
;==============================================================================

cProc VTDAPI_GetEntryPt,<NEAR,PUBLIC>,<>

cBegin
        cCall   GetVxDApiEntryPt, <VTDAPI_Device_ID>
        mov     VTD_API_Entry.lo,ax
        mov     VTD_API_Entry.hi,dx
cEnd

sEnd

sBegin  Code386
        assumes cs,Code386
        assumes ds,Data
        assumes es,nothing

;******************************************************************************
;
; @doc      INTERNAL    TIMER
;
; @api      WORD | vtdSetTimerEvent | Program a timer delay event
;
; @parm     DWORD | pTimerEvent | pointer to timer event structure
;
; @rdesc    Returns a ID code which identifies the timer event, or NULL if 
;           the requested event is invalid.
;
; @comm     This function causes a (possibly periodic) delay event to
;           be placed in the system timer event queue.    It will be processed
;           once the requested delay has been accomplished.  The accuracy of
;           the time event is specified by the resolution parameter.
;           All time values are to be given in terms of milliseconds.
;
; @xref     vtdKillTimerEvent
;
;==============================================================================

cProc vtdSetTimerEvent <PUBLIC,FAR> <>
        parmD   pTIMEREVENT
cBegin
        mov     ax, VTD_API_Timer_Start
        les     bx, pTIMEREVENT
        call    [VTD_API_Entry]
        cwd
cEnd

;******************************************************************************
;
; @doc      INTERNAL    TIMER
;
; @api      WORD | vtdGetDevCaps | Fill in TIMECAPS structure
;
; @parm     DWORD | pTimeCaps | far ptr to TIMECAPS structure
; 
; @parm     WORD | wSize | size of timecaps structure
;
; @rdesc    Fills in structure and returns 0 if ok
;==============================================================================

cProc vtdGetDevCaps <PUBLIC,FAR> <>
        parmD   pTIMECAPS
        parmW   wSize
        localV  VerCaps, 12
cBegin
        mov     ax, TIMERR_NOCANDO
        cmp     wSize, SIZE TIMECAPS
        jb      VtdCaps_Exit

        push    ss
        pop     es
        lea     bx, VerCaps
        mov     ax, VTD_API_Get_Version

        call    [VTD_API_Entry]

        mov     ax, VerCaps[4]          ; get min period
        mov     dx, VerCaps[8]          ; get max period

        les     bx, pTIMECAPS           ; timer event structure
        mov     es:[bx].tc_wPeriodMin,ax
        mov     es:[bx].tc_wPeriodMax,dx

        xor     ax, ax
VtdCaps_Exit:
        cwd
cEnd

;******************************************************************************
;
; @doc        INTERNAL    TIMER
;
; @api        WORD | vtdEndMinPeriod | Clears a previously set minimum 
;             interrupt period.  
;
; @parm       WORD | wPeriod | A period between 1 and 54
;
; @xref       vtdBeginMinPeriod
;
;==============================================================================

cProc vtdEndMinPeriod <PUBLIC,FAR> <>
;       parmW wPeriod
cBegin  nogen

        mov     ax, VTD_API_End_Min_Int_Period
        jmp     short vtdWordApi

cEnd    nogen

;******************************************************************************
;
; @doc        INTERNAL    TIMER
;
; @api        WORD | vtdBeginMinPeriod | Sets a minimum interrupt period.  
;
; @parm       WORD | wPeriod | A period between 1 and 54
;
; @xref       vtdEndMinPeriod
;
;==============================================================================

cProc vtdBeginMinPeriod <PUBLIC,FAR> <>
;       parmW wPeriod
cBegin  nogen

        mov     ax, VTD_API_Begin_Min_Int_Period
        jmp     short vtdWordApi

cEnd    nogen

;******************************************************************************
;
; @doc        INTERNAL    TIMER
;
; @api        WORD | vtdKillTimerEvent | Destroy a timer delay event
;
; @parm       WORD | wID | The ID value returned by the SetTimerEvent function
;             which identifies the event to destroy.
;
; @rdesc      Returns 0 if timer event destroyed, or an error number otherwise
;             
; @comm       This function causes a (possibly periodic) delay event to
;             be destroyed.  If the event was periodic, this is the only way to
;             discontinue operation.  Otherwise, this may be used to remove an
;             unwanted one shot event
;
; @xref       vtdSetTimerEvent
;
;==============================================================================

cProc vtdKillTimerEvent <PUBLIC,FAR> <>
;       parmW   wID
cBegin  nogen

        mov     ax, VTD_API_Timer_Stop
        errn$   vtdWordApi

cEnd    nogen


;******************************************************************************
;
; @doc        INTERNAL    TIMER
;
; @api        WORD | vtdWordApi | calls VTDAPI with a single WORD API
;
; @reg        AX   | the VTDAPI number
; @parm       WORD | wParam | the word
;
; @comm       always returns zero, ie success
;
;==============================================================================

cProc vtdWordApi <PUBLIC,FAR> <>
        parmW   wParam
cBegin
        push    ss
        pop     es
        lea     bx, wParam
        call    [VTD_API_Entry]
        xor     ax, ax
        cwd
cEnd

;******************************************************************************
;
; @doc        INTERNAL    TIMER
;
; @api        WORD | vtdGetSystemTime | Returns a system time (in ms).
;
; @rdesc    Returns 32bit value in dx:ax representing the number of
;            milliseconds since the timer driver was started.
;
;==============================================================================

cProc vtdGetSystemTime <PUBLIC,FAR> <>

cBegin
        mov     ax, VTD_API_Get_Sys_Time
        xor     bx, bx
        mov     es, bx
        call    [VTD_API_Entry]
cEnd

sEnd    Code386

    end
