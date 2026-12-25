;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: EXTERNS.INC                                                     ;
;                                                                        ;
;  External references                                                   ;
;                                                                        ;
;------------------------------------------------------------------------;
; Updated: 08/15/91 - JGL                                                ;
;------------------------------------------------------------------------;
;
externFP _dm_cmd
externFP _dm_ret
externFP _dm_pret
externFP _dm_pget
externFP _dm_pcmd
externFP _cp_cmd_a
externFP _host2gsp
externFP _gsp2host
externFP _host2gspxy
externFP _gsp2hostxy
externFP _synchronize
externFP _hook_set_pal
externFP _hook_set_pal_e

;
sBegin   Data
externW  OffScreenAddr
externW  OffScreenSize
externW  eHRes
externW  eVRes
externB  ePSize
externW  eFontSize
externB  eBigFont
externW  eLastOp            
externW  AIAlias
externW  GLogpal
externB  Palette
externD  TIGAPalette
externB  PaletteModified
externW  NumberOfColors
externD  GspPatternBuff
sEnd     Data
