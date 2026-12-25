;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: DIBHDLR.INC                                                     ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/89                                                               ;
;------------------------------------------------------------------------;
        localW  ColorsUsed
        localW  SizeHeader
        localV  DIBSrcVars,%(SIZE DIBStkVars)
        localV  DIBDestVars,%(SIZE DIBStkVars)
        localW  AllowedScans
        localW  firsttime
        localW  DIBflags
        localW  Xorg
        localW  Yorg
        localW  Xext
        localW  Yext
        localW  num_scans_this_pass
        localW  num_scans_this_call
        localW  transfer_type
        localD  GSPDIBAddr
        localD  GSPTempAddr
        localD  HostDIBAddr
        localW  scans_copied
        localW  num_scans_this_seg
        localD  byte_count
        localW  straddle_amount
        localW  OurColorFormat
        localW  OurSetGet
        localW  MapScanOffset
        localW  SizeConvInfo
        localD  SizeDIB
