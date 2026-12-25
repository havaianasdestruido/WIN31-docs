;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1991
;
;   Title:	dsupmode.asm - Code needed to determine if setup in standard
;                              mode is possible.
;
;   Version:	1.00
;
;   Date:	05-FEB-1991
;
;   Author:	MC
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   05-FEB-1991 MC  Initial coding.
;
;------------------------------------------------------------------------------
;
; This module contains source code to:
;
; BOOL FAR StdModeRunTest(void);
;
; This function is called from C module dsudtect.c function
; CanWeSetupInStdMode(void);
;
;*****************************************************************************

memM = 1              ; Medium memory model.
?WIN = 0              ; No windows prolog/epilog code needed.
?PLM = 1              ; Pascal calling convention.

include cmacros.inc
include smartdrv.inc

; Do the equates we need.

TRUE  = 0FFh
FALSE = 00h

W286PMODE_MIN  = 192d   ; Win286 Pmode requires 192 k ext memory.
MEM_CONV_286   = 16384d ; Minimum amount conventional memory
                        ; for 286 pmode (in paragraphs)
;
; Some needed structure declarations.
;

externNP XmsCall
externFP _fnGetProcessor
    
sBegin DATA

include ioctl.inc       ; IOCTL read data structures live here.

sEnd   DATA

sBegin CODE
    assumes CS,CODE
    assumes SS,DATA
    assumes DS,DATA

;****************************************************************************
;
; BOOL FAR PACSAL StdModeRunTest(void);
;
; This function will make all the necessary checks required for starting
; pmode win286.
;
; ENTRY: None.
;
; EXIT: BOOL - Returns TRUE if machine can support booting windows in
;              Standard mode. FALSE otherwise.
;
; GLOBALS:
;
;**************************************************************************** 

cProc StdModeRunTest, <FAR,PUBLIC>,<si,di>
cBegin

       clc
       mov     ah,1             ; XMS call, Request HMA.
       mov     dx,0ffffh        ; Ask for entire HMA.
       cCall   XmsCall          ; call driver.
       jc      no_go_286        ; Carry set indicated no Himem.

       or      ax,ax            ; AX = 1 if we got the HMA.
       jz      HMA_Error
       ;
       ; Here, we have the HMA, release it and add 64k EXT Memory available.
       ;
       mov     ah,2             ; XMS release HMA
       cCall   XmsCall     
       mov     cx,64            ; We have 64 kb available.
       jmp     short Look_More  ; Now, keep looking for memory.

HMA_Error:
       xor     cx,cx            ; CX = 0, because no HMA for us.

Look_More:
       mov     ah,08h           ; Get XMS Memory Free
       push    cx               ; Save CX around the XMS call.
       cCall   XmsCall          ; call XMS driver, Total memory in DX
       pop     cx               ; restore CX after XMS call.
       add     dx,cx            ; Sum possible HMA with available XMS.
       cmp     dx,W286PMODE_MIN ; is it enough ?
       jae     XMS_ok
       call    mem_from_SD      ; can we get ext mem from smartdrv ?
       jc      no_go_286
       add     ax,dx            ; Otherwise add up available (AX + DX)
       cmp     ax,W286PMODE_MIN ; is it enough ?
       jb      no_go_286
       ;
       ; Here we have found that we seem to have the required amount of XMS
       ; memory for running Std mode one last determination we need to make
       ; is whether or not we have LIM driver in the system and if we do,
       ; will he allow 286pmode to disable him.
       ;
XMS_ok:
       call    pmode_emm_present
       jc      chk_friendly
       jmp     short w286p_ok
       ;
       ; Here, we have found 386 limulator. Now lets see if its our friend
       ; or foe.
       ;
chk_friendly:

       call    friendly_emm_guy ; See if EMM driver allows handle import.
       jc      no_go_286
       ;
       ; For 286 pmode only, we need to find out if we have any active EMM
       ; handles because if we do, we cannot start 286 pmode.
       ;
       call    Check_For_EMM_Handles
       jc      no_go_286          ; If carry clear, were golden to run 386p.
                                  ; If carry set, no go for 386p mode.
w286p_ok:
       mov     ax,TRUE
       jmp     short finished

no_go_286:
       xor     ax,ax

finished:

cEnd StdModeRunTest

;****************************************************************************
;
; friendly_emm_guy(void);
;
; This function will determine if the EMM driver that is installed will allow
; Win386 to import it's handles. If yes, function will return carry clear.
; If not function will return carry set.
;
; ENTRY: None.
;
; EXIT: Boolean - Carry set   = EMM does not support handle import.
;                 Carry clear = EMM will support handle import.
;
;****************************************************************************

friendly_emm_guy       PROC  NEAR

        mov   dx,dataOFFSET EMM_Name
        mov   ax,3D00h
        int   21h
        jc    Not_Importable_EMM

Got_EMM_Open:
        mov   bx,ax
        mov   ax,4400h
        int   21h
        jc    Not_Importable_EMM_Close
        test  dx,0080h
        jz    Not_Importable_EMM_Close
        test  dx,4000h
        jz    Not_Importable_EMM_Close
        mov   dx,dataOFFSET EMMIoctlBuf
        mov   cx,SIZE EMM_Import_IOCTL_Data
        mov   ax,4402h
        int   21h
        jc    Not_Importable_EMM_Close
        cmp   ax,cx
        jne   Not_Importable_EMM_Close
        mov   si,dx
        mov   ax,word ptr [si.EMM_Import_API_Version_Maj]
        xchg  ah,al
        cmp   ax,EMM_IMPORT_MIN_VER
        jb    Not_Importable_EMM_Close
 	cmp   ax,EMM_IMPORT_MAX_VER
        ja    Not_Importable_EMM_Close

        mov   ax,3E00h
        int   21h
        clc
        jmp   short Not_Importable_EMM

Not_Importable_EMM_Close:
        mov   ax,3E00h
        int   21h
        stc

Not_Importable_EMM:
        ret

friendly_emm_guy   ENDP

;******************************************************************************
;
;  pmode_emm_present
;
;  Function will check to see if a pmode liulator is present. To do this we
;  do the following: 
;
;  1.) Aloocate a page of expanded memory. ( Assures lim device is active.)
;  2.) Check to see if were in V86 mode of 80386 processor.
;
;  ENTRY: None.
;
;  EXIT: Carry set indicates 386 lim driver present.
;        Carry clear indicates 386 lim driver not present.
;
;******************************************************************************

pmode_emm_present      PROC   NEAR

        push  dx                  ; Preserve these guys.

        cCall  _fnGetProcessor    ; !!!! DANGER this is a cProc call !!!!!

        cmp   ax,386h             ; Assure were running on a 386
        jne   no_386lim_present
        call  emm_present         ; First, assure EMM is available.
        jc    no_386lim_present
        ;
        ; Now, lets allocate an EM page to assure lim device is active.
        ;
        mov   ah,43h              ; Allocate handle and pages.
        mov   bx,1                ; Ask for one page (16 kb).
        int   67h                 ; Call EMM.
        ;
        ; I'm not really concerned with success or failure of this function.
        ; I'm only going to assume that if a Vmode LIM device is present
        ; it will now be active. I'll also release the handle I just
        ; allocated.
        ;
        ; Now, let's see if were in Virtul mode.
        ;
.386P                             ; Allow me to assemble smsw please.
        smsw  ax                  ; Get machine status word.
.8086                             ; Back to 8086 code.
        and   ax,1                ; bit zero indicates real or virtual mode.
        pushf                     ; Save flags.
        ;
        ; Now, release EMM handle.
        ;
        mov   ah,45h              ; Release handle. (handle still in DX)
        int   67h                 ; Call EMM.
        ;
        ; Now check flags from Vmode check.
        ;
        popf
        jz    no_386lim_present
        stc
        jmp   short done_lim_check

no_386lim_present:
        clc

done_lim_check:
        pop   dx
        ret

pmode_emm_present      ENDP

;******************************************************************************
;
;   Check_For_EMM_Handles
;
;       Are there any open EMM handles
;
;       ENTRY:
;           None
;
;       EXIT:
;           Carry Set
;               There are open handles
;           Carry Clear
;               There are no open handles
;
;       USES: AX,BX,CX,FLAGS
;
;******************************************************************************

Check_For_EMM_Handles  PROC  NEAR

        mov     ax,4600h             ; Get EMM version number.
        int     67h
        cmp     ah,EMM_OK
        jne     HaveHandles
        mov     cx,ax                ; save EMM version in CX
        mov     ax,4B00h             ; Get active handle count.
        int     67h
        cmp     ah,EMM_OK
        jne     HaveHandles
        cmp     cl,40h               ; EMM version 4.0 ?
        jb      short Check_Cnt
        or      bx,bx                ; Don't dec through 0!!!
        jz      short Check_Cnt
        dec     bx                   ; Do not include handle 0 on 4.0 drivers

Check_Cnt:
        cmp     bx,0
        stc
        jne     short HaveHandles
        clc

HaveHandles:
        ret

Check_For_EMM_Handles   ENDP


;****************************************************************************
;
; unsigned mem_from_SD(void);
;
; This function will check to see if smartdrv is installed. If it is found
; that SD is installed we will check to see how much if any extended memory
; we can steal from it's cache. Since Win386 and 286pmode can and will steal
; memory from smartdrv we will take this into consideration in making the
; decision on which mode of windows to bring up.
;
; ENTRY: None.
;
; EXIT : Returns carry set if SD is either not installed or we are unable
;        to steal memory. Return carry clear if SD installed and AX will
;        contain the amount of memory avaliable for theft.
;
; Thanks AAR.
;
;****************************************************************************

mem_from_SD      PROC NEAR

        push bx                           ; Save BX.
        push dx                           ; Save DX.

        mov  dx,dataOFFSET SMRTDRVName    ; DS:DX pointer to smartdrv name
        mov  ax,3D02h                     ; Q:func is smartdrv installed ?
        int  21h                          ;   Y: continue.
        jc   short NoSmartShrink          ;   N: No memory steal possible.
        mov  bx,ax                        ; move SD handle to BX for next call

        mov  ax,4400h                     ; IOCTL get device information.
        int  21h                      
        jc   short NoSmartShrinkCls       ; Carry indicates call unsuccesful
        test dx,0080h                     ; Test if clock device.
        jz   short NoSmartShrinkCls       ; if not, we can't steal memory.
        test dx,4000h                     ; Are IOCTL's 02h and 03h supported
        jz   short NoSmartShrinkCls       ; if not we cannot steal memory.
        mov  dx,dataOFFSET SMRTDRVInfo    ; Now, make call to get SD info.
        mov  cx,SIZE SD_IOCTL_Read
        mov  ax,4402h                     ; Read control data from SD.
        int  21h
        jc   short NoSmartShrinkCls       ; Carry indicates call unsuccesful
        cmp  ax,cx                        ; If ax != cx we did not get the
        jne  short NoSmartShrinkCls       ; number of bytes we requested !
        mov  si,dx                        ; si = index into SD_IR struc.
        mov  al,[si.SD_IR_Driver_Type]    ; Type 1 (XMS cache) 2 = (EMS cache)
        cmp  al,1                         ; If an EMS cache, can't shrink !
        jne  NoSmartShrinkCls
        mov  ax,[si.SD_IR_Current_Size]   ; Ok, we have an XMS cache !
        sub  ax,[si.SD_IR_Min_Cache_Size] ; Curr_size-Min_Siz = Amt to steal
        jbe  short NoSmartShrinkCls       ; if none to steal, sadly return.
        mov  cl,4                         ; Ok to steal !! convert 16kb pages
        shl  ax,cl                        ; to Amt in Kb. (multiply by 16d)
        push ax                           ; Save AX.
        mov  ax,3E00h                     ; Close device, handle in BX.
        int  21h                          ; Call DOS
        pop  ax                           ; restore AX.
        jmp  short ok_to_steal            ; Ax contains Amt avail to steal.

NoSmartShrinkCls:
        mov  ax,3E00h                     ; Close device, handle in BX.
        int  21h                          ; Call DOS

NoSmartShrink:
        xor  ax,ax                        ; return AX = 0.
        stc                               ; Set carry to indicate no success.


ok_to_steal:
        pop  dx                           ; restore DX.
        pop  bx                           ; restore BX.
        ret                               ; return to caller.

mem_from_SD     ENDP

;****************************************************************************
;
; emm_present(void);
;
; Function returns presence or lack of presence of an EMM driver.
;
; ENTRY: None.
;
; EXIT : Carry set indicates No EMM driver present.
;        Carry Clear indicates EMM driver present.
;
;****************************************************************************

emm_present     PROC NEAR

        push bx                           ; Save BX.
        push dx                           ; Save DX.

        mov  dx,dataOFFSET EMM_Name       ; DS:DX pointer to emm driver name
        mov  ax,3D00h                     ; Q:func is emm driver installed ?
        int  21h                          ;   Y: continue.
        jc   NoEmm_No_close               ;   N: No emm driver possible.
        mov  bx,ax                        ; EMM handle to BX for next call

        mov  ax,4400h                     ; IOCTL get device information.
        int  21h                      
        jc   short NoEmm                  ; Carry indicates call unsuccesful
        and  dx,80h                       ; Test if char device.
        jz   NoEmm                        ; if not, were done.

        mov  ax,4407h                     ; Read output status.
        int  21h
        jc   NoEmm                        ; Carry indicates call unsuccesful
                                 
        or   al,al                        ; test device status.
        jz   NoEmm                        ; if AL = 0 EMM not available.
        mov  ax,3E00h                     ; We have EMM services.
        int  21h                          ; Close handle.
        jmp  short NoEmm_No_close         ; return to caller.

NoEmm:
        mov  ax,3E00h                     ; Close device, handle in BX.
        int  21h                          ; Call DOS
        stc                               ; Indicate No EMM.

NoEmm_No_close:
        
        pop  dx                           ; restore DX.
        pop  bx                           ; restore BX.
        ret                               ; return to caller.

emm_present     ENDP


sEnd CODE
END

