;****************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1991
;
;   Title:     dsufastd.asm - Detection code entry point for WDCtrl drive
;                              validation
;
;   Version:   1.00
;
;   Date:      05-FEB-1991
;
;   Author:    MC
;
;----------------------------------------------------------------------------
;
;   Change log:
;
;      DATE     REV             DESCRIPTION
;   ----------- --- ---------------------------------------------------------
;   05-FEB-1991 MC  Initial coding.
;   19-MAR-1991 DD  Changed OkForFastDisk() to GetHardDiskType().
;
;----------------------------------------------------------------------------
;
;   This module contains the source code for the GetHardDiskType() call.
;   GetHardDiskType() is designed to be called from a C module.  It returns
;   an integer representing the system's hard disk flavors.
;
;   This module calls wdrminit.asm, which includes wddetect.inc, which is
;   written and maintained by RalphL.  In fact, RalphL is the only one who
;   can touch the code in wddetect.inc.  Do not attempt to fix anything in
;   wddetect.inc unless you are RalphL!
;
;****************************************************************************
memM = 1     ; Medium model.
?WIN = 0     ; No windows prolog / epilog code needed.
?PLM = 0     ; C calling convention.

include cmacros.inc
include hw_asm_c.inc

RF_Drive_80h_Ours	EQU	00000001b
RF_Drive_81h_Ours	EQU	00000010b

;----------------------------------------------------------------------------

createSeg FASTDISK, FASTDISK, WORD, PUBLIC, CODE

EXTRN WDCtrl_Real_Mode_Init:NEAR



sBegin FASTDISK

assumes CS, FASTDISK
assumes DS, DATA
assumes ES, DATA
assumes SS, DATA

;*****************************************************************************
;
;   INT FAR GetHardDiskType(void);
;
;   ENTRY: None.
;
;   EXIT:  int - Hard disk type, as enumerated in hw_asm_c.inc.
;
;*****************************************************************************

cProc GetHardDiskType, <PUBLIC, FAR>, <es, ss, ds, si, di>
parmW pbNeedDBS
cBegin

         ; Set up for WDCtrl_Real_Mode_Init() call.
         mov   ax, cs
         push  ds         ; WE will need this later on
         mov   ds, ax
         mov   es, ax

         call  WDCtrl_Real_Mode_Init

         pop   ds         ; restore ds for accessing pbNeedDBS

         ;
         ; The possible return values from WDCtrl_Real_Mode_Init() in DX are
         ; 0, 1, and 3.
         ;
         ; 0       ==> not ok to install FastDisk
         ; 1, 2, 3 ==> ok to install FastDisk
         ;

         ; Set up FALSE return value.
         mov   ax, HD_OTHER

         ; Check WDCtrl_Real_Mode_Init() return value.
         cmp   dx, 0
         je    Ok_Exit

         ; If we get to here it is OK to install FastDisk

         xor   cx, cx

         test  dx, RF_Drive_80h_Ours
         jz    TestOtherBit
         inc   cx

TestOtherBit:
         test  dx, RF_Drive_81h_Ours
         jz    DetermineNumInt13Drives
         inc   cx

DetermineNumInt13Drives:

         push  cx
         mov   ah, 8
         mov   dl, 80h
         int   13h                  ; DL = # of int13 drives.
         pop   cx
         cmp   cl, dl
         jb    Ok_NDB_WD            ; Need Double buffer switch on SD4.
                                    ; gbNeedDoubleBuffer should be 
                                    ; initialized to TRUE.

         mov   bx, pbNeedDBS
         mov   word ptr [bx],0h     ; Don't Need Double buffer switch

OK_NDB_WD:
         ; Set up TRUE return value.
         mov   ax, HD_WDCTRL

Ok_Exit:

cEnd

sEnd FASTDISK

End
