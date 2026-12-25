;*****************************************************************************
;*                                                                           *
;*  Copyright (c) 1990,1991                                                  *
;*  by DIGITAL Equipment Corporation, Maynard, Mass.  All Rights Reserved.   *
;*                                                                           *
;*  This software is furnished under a license and may be used and  copied   *
;*  only  in  accordance  with  the  terms  of  such  license and with the   *
;*  inclusion of the above copyright notice.  This software or  any  other   *
;*  copies  thereof may not be provided or otherwise made available to any   *
;*  other person.  No title to and ownership of  the  software  is  hereby   *
;*  transferred.                                                             *
;*                                                                           *
;*  The information in this software is subject to change  without  notice   *
;*  and  should  not  be  construed  as  a commitment by DIGITAL Equipment   *
;*  Corporation.                                                             *
;*                                                                           *
;*  DIGITAL assumes no responsibility for the use or  reliability  of  its   *
;*  software on equipment which is not supplied by DIGITAL.                  *
;*                                                                           *
;*  This software module is a derivative of a module from Microsoft          *
;*  Corporation's VNETBIOS sources.                                          *
;*****************************************************************************
;===============================================================================
;               File    LAD.INC
;===============================================================================

DECNET              EQU 06EH            ; DNP Interrupt Entry Point - for network process
GETSYSVARS          EQU 052H            ; Undocumented Get Sysvars Function
GETDOSVERSION       EQU 030H            ; Get DOS Version Number
DOS                 EQU 021H            ; DOS interrupt
MACHINE             EQU 015H            ; MACHINE check interrupt
DNP                 EQU 0DEH            ; DECnet Network Process - 'DNP'
GETVEC              EQU 035H            ; Get interrupt vector function
ENETUNREACH         EQU 51              ; errno.h error value equivalent
IOCB_REQ            EQU  1              ; iocb function request
IOCTL               EQU 13h             ; IOCTL interrupt

SET_ASSIGN_MODE     EQU 5F01h           ; Set assign mode
PAUSE_REDIR         EQU 0004h           ; Pause the disk redirection
CONTINUE_REDIR      EQU 0104h           ; Continue the disk redirection

LAD_SET_CLICK       EQU 0D5h            ; IOCTL Functions for LAD drives
LAD_CONNECT         EQU 0D6h
LAD_DISCONNECT      EQU 0D7h
LAD_READ_BLOCK      EQU 0D8h
LAD_WRITE_BLOCK     EQU 0D9h
LAD_GET_STATS       EQU 0DAh
LAD_GET_SRV_DATA    EQU 0DBh
LAD_INS_CHECK       EQU 0DCh
LAD_CONN_CHECK      EQU 0DDh
LAD_SET_XACTION     EQU 0DEh
LAD_ZERO_COUNTERS   EQU 0DFh
;
; LAD return codes (ROMBIOS emulator)
;
LAD_ER_NOERR        EQU 0E0h
LAD_ER_WRITEFAIL    EQU 0CCh
LAD_ER_UNDEF        EQU 0BBh
LAD_ER_DNR          EQU 0AAh
LAD_ER_SRVFAIL      EQU  80h
LAD_ER_BNDS         EQU  40h
LAD_ER_ETHERFAIL    EQU  20h
LAD_ER_REQOOB       EQU  09h
LAD_ER_INIT_FAIL    EQU  07h
LAD_ER_RESET_FAIL   EQU  05h
LAD_ER_INVCMD       EQU  01h

CDS_DIR_LEN         EQU 64+3            ; length of dir string in cds
CDS_IS_NET          EQU 8000h           ; if this drive is redirected
CDS_IS_INUSE        EQU 4000h           ; if this drive is inuse
CDS_IS_SPLICED      EQU 2000h           ; if this drive is joined
CDS_IS_LOCAL        EQU 1000h           ; if this drive is substituted

; LAD SRB Structure
;
;    Server Request Block (SRB)
;
;    This data block is used to initiate connects, get session statistics
;    and return service information
;
SrbStructure            struc
    srb_cmd                     db 0            ; DAD command
    srb_drive_id                db 0            ; Drive identifier
    srb_status                  dw 0            ; status word (errors or status)
    srb_node_name               db 16 dup (0)   ; the node name
    srb_n_len                   db 0            ; Node name length
    srb_service_name            db 32 dup (0)   ; Service name
    srb_svc_len                 db 0            ; Service name length
    srb_password                db 32 dup (0)   ; the user password
    srb_pw_len                  db 0            ; Password length
    srb_fast_mode               db 0            ; NET USE with /F specified
    srb_write_enb               db 0            ; NET USE without /RO specified
    srb_start_unit              db 0            ; First LAD drive ascii i.e. "E"
    srb_units                   db 0            ; Total units default is 4
    srb_buffer                  dd 0            ; far ptr to LSB or SDB
    srb_maj_ver                 db 0            ; Major Version Number
    srb_min_ver                 db 0            ; Minor Version Number
SrbStructure            ends
;
; LAD Session Block (LSB)
;
; Note that this is the data block used by lad management programs
; to communicate with the lad software.  These may be n (determined
; by the number of lad disks configured) instances of this structure
;
LsbStructure            struc
    lsb_session_id              dw 0            ; 2 byte session id
    lsb_status                  dw 0            ; Status word
    lsb_drive_id                db 0            ; 1 byte drive id
    lsb_addr                    db 6 dup (0)    ; 6 byte ethernet address
    lsb_name                    db 16 dup (0)   ; 16 byte node name
    lsb_n_len                   db 0            ; Node name length
    lsb_service_name            db 32 dup (0)   ; 32 byte service name
    lsb_svc_len                 db 0            ; Service name length
    lsb_fast_mode               db 0            ; if FALSE FAST_MODE inuse
    lsb_write_enb               db 0            ; if TRUE Write access in use
    lsb_disk_size               dd 0            ; Disk size in blocks
    lsb_blk_size                dw 0            ; Block size in bytes
    lsb_rating                  dw 0            ; 1 word service rating
    lsb_reads                   dd 0            ; Total reads on this service
    lsb_writes                  dd 0            ; Total writes on this service
    lsb_timeouts                dd 0            ; Total timeouts
    lsb_errors                  dd 0            ; errs (timeout+protocol+bad mess)
    lsb_read_bytes              dd 0            ; number of bytes read
    lsb_write_bytes             dd 0            ; number of bytes written
    lsb_heads                   dw 0            ; Drive geometry: # heads
    lsb_sectors_per_track       dw 0            ; Drive geometry: sectors/track
LsbStructure            ends

SysVarsStructure        struc
    sv_pdpb                     dd 0            ; pointer to DPB chain
    sv_psft                     dd 0            ; pointer to SFT chain
    sv_pclock                   dd 0            ; pointer to CLOCK device
    sv_pcon                     dd 0            ; pointer to CON device
    sv_max_sec                  dw 0            ; size of largest physical sector
    sv_pbuf                     dd 0            ; pointer to buffer cache
    sv_pcds                     dd 0            ; pointer to CDS list
    sv_fcb                      dd 0            ; pointer to FCB table
    sv_keep                     dw 0            ; number of unrecyclable FCBs
    sv_drive_count              db 0            ; maximum number of drives
    sv_cds_count                db 0            ; maximum number of CDS entries
    sv_pdev                     dd 0            ; pointer to device list
    sv_nul_attr                 dw 0            ; attributes of NUL device
    sv_nul_strategy             dw 0            ; entry point of NUL strategy
    sv_nul_interrupt            dw 0            ; entry point of NUL interrupt
    sv_nul_name                 db 8 dup (0)    ; name of NUL device
    sv_splice_flag              db 0            ; true if splices allowed
;DOS 4.0 exclusive information
    sv_dos_size                 dw 0            ; DOS size in paragraphs
    sv_ifs_doscall              dd 0            ; IFS DOS service routine entry
    sv_ifs                      dd 0            ; IFS header chain
    sv_buffers_m                dw 0            ; buffers=(m,n) value m
    sv_buffers_n                dw 0            ; buffers=(m,n) value n
    sv_boot_drive               db 0            ; boot drive (A=1, B=2,...)
    sv_dwmove                   db 0            ; 1 if a 386 machine
    sv_ext_mem                  dw 0            ; extended memory size in K
SysVarsStructure        ends

CDSStructure            struc
    cds_name                    db 67 dup (0)   ; the drive name (logical) (length CDS_DIR_LEN)
    cds_flags                   dw 0            ; drive characteristics flag
    cds_pdpb                    dd 0            ; pointer to drive dpb
    cds_id                      dd 0            ; cluster of curr dir (or net id)
    cds_user_word               dw 0            ;
    cds_end                     dw 0            ; end of assignment
;DOS 4.0 exclusive information
    cds_type                    db 0            ; IFS drive (2=ifs, 4=net)
    cds_ifs_hdr                 dd 0            ; ptr to file system header
    cds_fsda                    dw 0            ; file system dependent data area
CDSStructure            ends

