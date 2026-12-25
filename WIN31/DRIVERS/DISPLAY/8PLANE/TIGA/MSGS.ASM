;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: MSGS.ASM                                                        ;
;                                                                        ;
;  Messages displayed by the driver are isolated here:                   ;
;                                                                        ;
;  Updated: 11/02/91 - J.G.Littleton                                     ;
;------------------------------------------------------------------------;
 
.286c
.xlist
include       cmacros.inc
.list
 
sBegin   Data
public  error_cd, error_rev, error_rlm, error_psize, wait_dos, wait_continue
error_cd      db 7,"Windows cannot access your TIGA display adapter.",10,13
              db "The TIGACD program is not loaded, or is out of date.",10,13
              db "Windows requires TIGACD version 2.05 or higher.",10,13
              db "Please install your latest TIGA software, or use Windows",10,13
              db "Setup to select VGA or another display type.",10,13,10,13,'$'
 
error_rev     db 7,"Warning!  Windows requires TIGACD version 2.05 or higher",10,13
              db "to run on TIGA display adapters.  You may encounter problems",10,13
              db "with your current version.  Please contact your video adapter",10,13
              db "manufacturer for updated software, or use Windows Setup",10,13
              db "to select VGA or another display type.",10,13,10,13,'$'
 
error_rlm     db 7,"Windows cannot access your TIGA display adapter.",10,13
              db "TIGAWIN.RLM is missing from the Windows SYSTEM subdirectory.",10,13
              db "Please run Windows Setup to reinstall the TIGA display driver.",10,13,10,13,'$'

error_psize   db 7,"Error!  This display driver supports monochrome, 16 color, and",10,13
              db "256 color display modes.  Your TIGA display adapter is currently",10,13
              db "not in a compatible mode.  Run TIGAMODE to select a compatible",10,13
              db "display mode.",10,13,10,13,'$'

wait_dos      db "Press Enter to return to DOS.",10,13,'$'
wait_continue db "Press Enter to continue.",'$'
sEnd            Data
end
 
 
 
