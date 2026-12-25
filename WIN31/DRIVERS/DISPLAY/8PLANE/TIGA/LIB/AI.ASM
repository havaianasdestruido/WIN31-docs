;--------------------------------------------------------------------------;
;                                   TIGA                                   ;
;                Copyright (c) 1988,89,90 Texas Instruments Inc.           ;
;--------------------------------------------------------------------------;
; TIGA - Applications Interface                                            ;
;                                                                          ;
; Windows 3.0 Version for Bi-Modal TiGA                                    ;
;                                                                          ;
; This module contains hooks to the TSR Exec's entry points.  It should be ;
; linked to the Windows 3.0  TIGA display driver.                          ;
;--------------------------------------------------------------------------;
; 10/20/89  Converted from TiGA 1.1 to Rational Compatible   Michael Denio ;
; 03/05/89  Converted from RAI to WinAI 3.0 Compatible              JGL    ;
; 02/15/91  Modified for Windows 3.1/3.0 compatibility              JGL    ;
; 02/17/91  Cleanup, free'd temp selector for address 0             JGL    ;
; 04/10/91  int_level made public for vdd/grab use                  JGL    ;
; 04/15/91  tiga rev level saved in eTigaRev                        JGL    ;
; 05/21/91  added IRQ support for IntCom Tiga                       MAD    ;
; 07/08/91  New video mode switch                                   MAD    ;
; 07/25/91  AIAlias made global dor driver use                      JGL    ;
; 11/14/91  Added support for hook_set_pal                          MAD    ;
; 01/09/92  Removed redundant oem_rwmem_init call in set_videomode  WSE    ;
;--------------------------------------------------------------------------;

; Tell Windows we prefer 'C' calling convention 
; But remember not to clean stack after calling any Windows funcs.

?PLM = 0

    include defs.inc
    include cmacros.inc
    include ai.inc

sBegin  Data

public eTigaRev
eTigaRev        dw      0
public int_level
int_level       dw      0
int_off         dw      0
int_seg         dw      0
segment_table   dw      0               ; Offset to Segment Table

CD_segtbl_init  dw      0               ; Initialization Flag
TigaCDCodeSel   dw      0               ; Code selector
TigaCDAlias     dw      0               ; Code alias selector
TigaCDDataSel   dw      0               ; Data selector
TigaCDOemSel    dw      0               ; OEM  selector
TigaCDOemSel2   dw      0               ; OEM  selector2
public AIAlias
AIAlias         dw      0               ; OUR Alias Selector

_dummy  dd      (TOTAL_BYTES/4) dup(0)

isr_installed   db      0

sEnd    Data

        public  _reserved
        public  _cd_is_alive, _cp_alt, _cp_alt_a, _cp_cmd, _cp_cmd_a, _cp_ret
        public  _cp_ret_a, _create_alm, _create_esym, _dm_cmd, _dm_palt
        public  _dm_pcmd, _dm_pget, _dm_poly, _dm_pret, _dm_psnd, _dm_pstr
        public  _dm_ptrx, _dm_ret, _field_extract, _field_insert
        public  _flush_esym, _get_modeinfo, _gm_is_alive
        public  _gsp_execute, _gsp2host, _gsp2hostxy, _handshake, _host2gsp
        public  _host2gspxy, _install_alm, _install_primitives, _install_rlm
        public  _install_usererror, _loadcoff, _makename, _set_config
        public  _set_curs_shape, _set_curs_xy, _set_timeout, _set_videomode
        public  _synchronize, _oem_init
        public  _get_memseg, _get_msg, _get_vector, _get_xstate
        public  _rstr_commstate, _save_commstate, _set_memseg, _set_msg, 
        public  _set_vector, _set_xstate
        public  _read_hstctl,  _write_hstctl,  _read_hstadrl, _write_hstadrl          
        public  _read_hstadrh, _write_hstadrh, _read_hstaddr, _write_hstaddr          
        public  _read_hstdata, _write_hstdata, _dm_ipoly, _aux_command
        public  _set_videomode, _cd_is_alive
        public  _install_hostcom,_hook_init_pal,_hook_get_near
        public  _hook_get_pal,_hook_set_pal,_hook_get_pal_e
        public  _hook_set_pal_e,_set_ai_rev

        extrn   AllocCSToDSAlias:far
        extrn   AllocSelector:far
        extrn   SetSelectorBase:far
        extrn   SetSelectorLimit:far
        extrn   PrestoChangoSelector:far
        extrn   DOS3Call:far
        extrn   GetDOSEnvironment:far
        extrn   FreeSelector:far

sBegin  Code
        assumes  cs, Code
        assumes  ds, Data

externNP _get_envop
externNP _stoi

jump_table      dd      _dummy          ; Far Pointer to Jump Table

_reserved  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][RESERVED]
_reserved  endp

_dm_cmd  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMCMD]
_dm_cmd  endp

_dm_psnd  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPSND]
_dm_psnd  endp

_dm_pget  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPGET]
_dm_pget  endp

_dm_pstr  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPSTR]
_dm_pstr  endp

_dm_palt  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPALT]
_dm_palt  endp

_dm_ptrx  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPTRX]
_dm_ptrx  endp

_dm_poly proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPOLY]
_dm_poly endp

_cp_cmd proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CPCMD]
_cp_cmd endp

_cp_ret proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CPRET]
_cp_ret endp

_cp_alt proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CPALT]
_cp_alt endp

_cp_cmd_a proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CPCMD_A]
_cp_cmd_a endp

_cp_ret_a proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CPRET_A]
_cp_ret_a endp

_cp_alt_a proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CPALT_A]
_cp_alt_a endp

_host2gsp proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][H2G]
_host2gsp endp

_gsp2host proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][G2H]
_gsp2host endp

_host2gspxy proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][H2GXY]
_host2gspxy endp

_gsp2hostxy proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][G2HXY]
_gsp2hostxy endp

_field_insert proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][FIELD_INSERT]
_field_insert endp

_field_extract proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][FIELD_EXTRACT]
_field_extract endp

_synchronize proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SYNCH]
_synchronize endp

_install_usererror proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][INSTALL_USER]
_install_usererror endp

_set_timeout proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETTIMEOUT]
_set_timeout endp

_dm_ret proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMRET]
_dm_ret endp

_set_curs_xy  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETCURSXY]
_set_curs_xy  endp

_dm_pcmd  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPCMD]
_dm_pcmd  endp

_dm_pret  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMPRET]
_dm_pret  endp

_handshake proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][HANDSHAKE]
_handshake endp

_install_stderror proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][INSTALLSTDERROR]
_install_stderror endp

_oem_set_videomode proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETVIDEOMODE]
_oem_set_videomode endp

_oem_get_videomode proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GETVIDEOMODE]
_oem_get_videomode endp

_set_config proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETCONFIG]
_set_config endp

_get_modeinfo proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GETMODEINFO]
_get_modeinfo endp

_gm_is_alive proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GMALIVE]
_gm_is_alive endp

_gsp_execute proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GSPEXECUTE]
_gsp_execute endp

_install_primitives proc far                    
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][INSTALL_PRIMS]
_install_primitives endp                        

_create_alm proc far                            
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CREATE_ALM]   
_create_alm endp                                

_install_rlm proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][INSTALL_RLM]  
_install_rlm endp                               

_create_esym proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][CREATE_ESYM]  
_create_esym endp                               

_flush_esym proc far                            
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][FLUSH_ESYM]   
_flush_esym endp                                

_install_alm proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][INSTALL_ALM]  
_install_alm endp                               

_loadcoff proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][LOAD_COFF]  
_loadcoff endp                               

_set_curs_shape proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETCURSSHAPE]
_set_curs_shape endp

_makename proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][MAKENAME]
_makename endp

_get_memseg proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GETMEMSEG]
_get_memseg endp

_get_msg proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GETMSG]
_get_msg endp

_get_vector proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GETVECTOR]
_get_vector endp

_get_xstate proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GETXSTATE]
_get_xstate endp

_rstr_commstate proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][RSTRCOMMSTATE]
_rstr_commstate endp

_save_commstate proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SAVECOMMSTATE]
_save_commstate endp

_set_memseg proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETMEMSEG]
_set_memseg endp

_set_msg proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETMSG]
_set_msg endp

_set_vector proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETVECTOR]
_set_vector endp

_set_xstate proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETXSTATE]
_set_xstate endp

_oem_init proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][OEMINIT]
_oem_init endp

_read_hstctl proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][READHSTCTL]
_read_hstctl endp

_write_hstctl proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][WRITEHSTCTL]
_write_hstctl endp

_read_hstadrl proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][READHSTADRL]
_read_hstadrl endp

_write_hstadrl proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][WRITEHSTADRL]
_write_hstadrl endp

_read_hstadrh proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][READHSTADRH]
_read_hstadrh endp

_write_hstadrh proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][WRITEHSTADRH]
_write_hstadrh endp

_read_hstaddr proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][READHSTADDR]
_read_hstaddr endp

_write_hstaddr proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][WRITEHSTADDR]
_write_hstaddr endp

_read_hstdata proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][READHSTDATA]
_read_hstdata endp

_write_hstdata proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][WRITEHSTDATA]
_write_hstdata endp

_dm_ipoly proc far                           
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][DMIPOLY]
_dm_ipoly endp

_get_segtable proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][GET_SEGTABLE]
_get_segtable endp

_aux_command proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][AUX_COMMAND]
_aux_command endp

_oem_rwmem_init proc far
        les     bx,cs:jump_table                
        jmp     dword ptr es:[bx][OEMRWMEMINIT]
_oem_rwmem_init endp

_get_isr proc far
        les     bx,cs:jump_table                
        jmp     dword ptr es:[bx][GET_ISR]
_get_isr endp

_install_hostcom proc far
        les     bx,cs:jump_table                
        jmp     dword ptr es:[bx][INSTALLHOSTCOM]
_install_hostcom endp

_hook_init_pal  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][HOOKINITPAL]
_hook_init_pal  endp

_hook_get_near  proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][HOOKGETNEAR]
_hook_get_near  endp

_hook_get_pal   proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][HOOKGETPAL]
_hook_get_pal   endp

_hook_set_pal   proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][HOOKSETPAL]
_hook_set_pal   endp

_hook_get_pal_e proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][HOOKGETPALE]
_hook_get_pal_e endp

_hook_set_pal_e proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][HOOKSETPALE]
_hook_set_pal_e endp

_set_ai_rev     proc far
        les     bx,cs:jump_table
        jmp     dword ptr es:[bx][SETAIREV]
_set_ai_rev     endp


;-------------------------------------------------------------------------;
;    name           cd_is_alive()                                         ;
;                                                                         ; 
;    description    This function sets up the interrupt level and isr     ;
;                   address which TIGA's communication driver uses to     ;
;                   get info from the appl.  It also gets the function    ;
;                   jump table from the communication driver.             ;
;                                                                         ;
;           It is intended to be bi-modal - ie. all the calls it          ;
;           makes for selector manipulation should return valid           ;
;           results in real and protected modes                           ;
;-------------------------------------------------------------------------;
cProc   _cd_is_alive,<FAR,PUBLIC>,<es,si,di>
cBegin
        cmp     CD_segtbl_init,0        ;q: tigacd segments already init?
        jz      not_init                ;n: initialize them now
        jmp     init_already            ;y: skip re-init
not_init:
;-------------------------------------------------------------------------;
;  Get a data alias selector for our codeseg so we can write to it        ;
;-------------------------------------------------------------------------;
        mov     ax,CodeBASE             ;get our codesegment
        push    ax                      ;push as parameter
        cCall   AllocCSToDSAlias,<>,<0> ;Get data alias selector
        mov     AIAlias,ax              ;Save it off
;-------------------------------------------------------------------------;
;  Search TIGA environment variable for the -i option, which is the int   ;
;  vector TIGA is installed at. If no match found, use the default level  ;
;-------------------------------------------------------------------------;
        mov     ax,INTLEVEL_OP          ;request val of -i option
        cCall   _get_envop,<ax>         ;get value of -i option
        mov     cx,dx                   ;q: is -i set?
        or      cx,ax
        jz      set_default             ;n: use default...
        cCall   _stoi,<ax,dx>           ;y: convert string to integer in ax
        or      ax,ax                   ;q: reasonable int level?
        jnz     store_int_data          ;y: use it
set_default:
        mov     ax,DEFAULT_LEVEL        ;set default tiga int level
;-------------------------------------------------------------------------;
;  Store interrupt level and address of Interrupt service routine         ;
;-------------------------------------------------------------------------;
store_int_data:
        mov     int_level,ax            ;save TIGA int number
        push    ds
        mov     bx,DATA_ACCESS
        xor     ax,ax                   ;create selector for address 0h 
        cCall   create_sel,<ax,bx>                            
        mov     bx,int_level
        xor     bh,bh
        shl     bx,1
        shl     bx,1
        mov     ds,ax
        mov     si,ax                   ;save so we can delete later
        mov     ax,[bx]
        mov     bx,[bx+2]
        pop     ds
        mov     int_off,ax
        mov     int_seg,bx
        or      ax,bx
        jz      error_exit              ; If vector installed, check it
;------------------------------------------------------------------------;
;  Selector we allocated to read the TIGA interrupt vector is no longer  ;
;  needed. Free it now.                                                  ;
;------------------------------------------------------------------------;
        push    si
        cCall   FreeSelector            
;-------------------------------------------------------------------------;
; Check interrupt service routine is a TIGA ISR                           ;
; Now convert int_seg to a CS selector and store it in TigaCDCodeSel      ;
; and int_seg                                                             ;
;-------------------------------------------------------------------------;
check_it:
        mov     ax,CODE_ACCESS
        cCall   create_sel,<int_seg,ax>
        test    ax,ax
        jz      error_exit
        mov     TigaCDCodeSel,ax
        mov     int_seg,ax
; Make a Data Alias for TIGA CD Code Selector
        push    ax
        cCall   AllocCSToDSAlias,<>,<0>
        mov     TigaCDAlias,ax
; Call TIGA ISR to get address of CD's jump table
        mov     ah,1
        xor     bx,bx
        stc                             ; set the carry flag
                                        ; the valid ISR should clear it
        pushf                           ; push the flags register
        cli                             ;
        call    DWORD PTR int_off       ; call interrupt service routine
        jc      error_exit              ; If error getting jump table, exit
;  Save TIGACD revision level in global variable
        cmp     bx,1234h                ;q: is this tiga 1.1?
        jz      its_tiga2               ;n: 
        mov     eTigaRev,0110h          ;y: indicate 1.1
        jmp     short rev_saved         
its_tiga2:
        mov     eTigaRev,cx             ;save 2.0 or greater rev
rev_saved:
;-------------------------------------------------------------------------;
;  Jump table address is returned in dx:ax, store it                      ;
;-------------------------------------------------------------------------;
        mov     bx,AIAlias
        mov     es,bx                   ; Load Data Alias
        mov     word ptr es:jump_table,ax
        mov     word ptr es:jump_table+2,dx
        call    init_CD_jmp_tbl
        test    ax,ax
        jz      error_exit
        mov     CD_segtbl_init,1
init_already:
        mov     ax,word ptr cs:jump_table
        mov     dx,word ptr cs:jump_table+2
        jmp     short exit
;-------------------------------------------------------------------------;
;  If no interrupt TIGA interrupt installed, return 0                     ;
;-------------------------------------------------------------------------;
error_exit:
        xor     ax,ax
        mov     dx,ax
exit:
cEnd

;-------------------------------------------------------------------------;
;    name           set_videomode                                         ;
;                                                                         ;
;    synopsis       s = set_videomode(mode,style,proc_mode)               ;
;                   short s;        status 0=OK, Otherwise, OK            ;
;                   short mode;     Desired mode of operation             ;
;                   short style;    Style flag.                           ;
;                   short proc_mode; CPU mode flag 0 = real, 1 = prot.    ;
;                                                                         ;
;    description    This function initializes communications with the     ;
;                   TIGA communications driver and sets up the TIGA       ;
;                   device to a known state.  It should be the first      ;
;                   function called in a TIGA application.                ;
;                                                                         ;
;                   Mode specifies the desired mode of the board.  The    ;
;                   only mode currently supported is TIGA.                ;
;                                                                         ;
;                   The style indicates the way in which the mode will be ;
;                   initialized.                                          ;
;                                                                         ;
;           The proc_mode indicates if Windows 3.0 is running in          ;
;           real or protected mode. This was added so that it is          ;
;           not assumed that we should call set_protected_mode.           ;
;-------------------------------------------------------------------------;
cProc   set_videomode,<FAR,PUBLIC>
    parmW   mode
    parmW   style
    parmW   proc_mode
cBegin
;-------------------------------------------------------------------------;
;   First make sure Communication Driver is active                        ;
;-------------------------------------------------------------------------;
        cCall   _cd_is_alive        ;Initialize communication driver i/o
        cmp     ax,dx               ;Check return value in dx:ax
        jne     init_ok             ;If not 0
        or      ax,ax               ;then cd_is_alive() OK
        jne     init_ok             ;
        jmp     svm_exit            ;Otherwise, exit with error code
init_ok:
        cmp     proc_mode,0         ;real or protected mode ?
        jne     set_protect
        cCall   set_real_mode
        jmp     short correct_mode_set
set_protect:
        cCall   set_protected_mode  ;Set up protected mode
        cmp     isr_installed,1
        jz      correct_mode_set
;-------------------------------------------------------------------------;
;   Check if interrrupt installation required  (NOP for real mode)        ;
;-------------------------------------------------------------------------;
        call    _get_isr                ; Get ptr to CD ISR in DX:AX
        mov     bx,ax
        or      bx,dx                   ; If no ISR returned
        jz      end_isrcheck            ;    then skip this section
        push    es                      ; Else save ES:DI
        push    di
        mov     di,ax
        mov     es,dx                   ; Set ES:DI = ISR Pointer
        call    install_isr
        mov     isr_installed,1
        pop     di
        pop     es
end_isrcheck:
;-------------------------------------------------------------------------;
;   Call board-specific setvideomode                                      ;
;-------------------------------------------------------------------------;
correct_mode_set:
        mov     ax,mode
        push    ax
        cmp     ax,-2
        jnz     no_special
        mov     mode,0
no_special:
        cCall   _oem_set_videomode,<mode,style>
        pop     cx
        cmp     cx,-2               ;q: 'Special' Mode?
        jz      svm_exit            ;y: we're done
        cmp     mode,-1             ;q: is mode TiGA...
        jz      svm_exit            ;y: we're done
        push    ax
        push    dx                  ;Save return values
        cCall   set_real_mode       ;Else, set up for real mode
        cmp     isr_installed,1
        jnz     end_isrcheck2
        call    uninstall_isr
        mov     isr_installed,0
end_isrcheck2:
        pop     dx
        pop     ax                  ;Get return values
svm_exit:
cEnd

;-------------------------------------------------------------------------;
; init_CD_jmp_tbl : Initialize our copy of TIGA CD's jump table           ;
;-------------------------------------------------------------------------;
cProc   init_CD_jmp_tbl,<NEAR,PUBLIC>,<es,si>
cBegin
;
; We need to initialize TigaCDDataSel and TigaCDOemSel, and download and 
; translate the jump table

; get address of TIGA CD's seg table
        les     bx,cs:jump_table
        mov     ax,word ptr es:[bx][GET_SEGTABLE]
        mov     word ptr _dummy,ax
        mov     ax,TigaCDCodeSel
        mov     word ptr _dummy+2,ax
        call    dword ptr [_dummy]
        mov     si,ax
        mov     dx,TigaCDAlias
        mov     es,dx

; create selector for the oems segment
        mov     ax,es:[si.segment_oems]         ; Get OEM segment
        test    ax,ax                           ; Does OEM have a segment ?
        jz      oemset
        mov     bx,DATA_ACCESS
        cCall   create_sel,<ax,bx>
        test    ax,ax
        jz      exit3
oemset:
        mov     TigaCDOemSel,ax

; create selector for the oems segment2
        mov     ax,es:[si.segment_oems2]        ; Get OEM segment
        test    ax,ax                           ; Does OEM have a segment ?
        jz      oemset2
        mov     bx,DATA_ACCESS
        cCall   create_sel,<ax,bx>
        test    ax,ax
        jz      exit3
oemset2:
        mov     TigaCDOemSel2,ax

; create selector for TIGA CD's data segment
        mov     ax,es:[si.segment_datas]    ;Get DATA segment
        mov     bx,DATA_ACCESS
        cCall   create_sel,<ax,bx>
        test    ax,ax
        jz      exit3
        mov     TigaCDDataSel,ax

; Now download and translate jumptable
        mov     ax,DataBASE
        mov     es,ax
        mov     di,DataOFFSET _dummy    ; ES:DI --> dummy table
        push    ds
        lds     si,cs:jump_table        ; DS:SI --> TiGA jump table
        mov     cx,TOTAL_BYTES/2        ; CX = words to move
        cld
        rep     movsw                   ; Download table
        pop     ds
        mov     di,DataOFFSET _dummy    ; ES:DI --> dummy table
        mov     cx,es
        mov     bx,AIAlias
        mov     es,bx                   ; Load DATA alias
        mov     word ptr es:jump_table,di
        mov     word ptr es:jump_table+2,cx
        mov     es,cx
        mov     cx,TOTAL_BYTES/4        ; CX = number of commands to patch
        mov     ax,TigaCDCodeSel
translate_table:
        add     di,2
        stosw                           ; Write in CS selector value
        loop    translate_table
exit3:
cEnd


;-------------------------------------------------------------------------;
;    name           set_real_mode                                         ;
;                                                                         ;
;    description    This function puts the TiGA CD into real-mode code    ;
;                   support mode.  This is done by setting all the        ;
;                   "current" segment values to their default values      ;
;                   initialized by the CD at execution time.              ;
;-------------------------------------------------------------------------;

cProc   set_real_mode,<NEAR,PUBLIC>,<es,si>

cBegin

; Set up the TiGA selector environment

        call    _get_segtable
        mov     dx,TigaCDAlias            ; We need an alias code selector
        mov     si,ax
        mov     es,dx
        mov     ax,es:[si.segment_oems]   ; Get OEM segment
        mov     es:[si.current_oems],ax   ; Save current OEM
        mov     ax,es:[si.segment_oems2]  ; Get OEM2 segment
        mov     es:[si.current_oems2],ax  ; Save current OEM2
        mov     ax,es:[si.segment_datas]  ; Get DATA segment
        mov     es:[si.current_datas],ax  ; Save current DATA
        mov     ax,es:[si.segment_alias]  ; Save Alias segment
        mov     es:[si.current_alias],ax  ; Save current Alias
        mov     es:[si.processor_mode],0
cEnd

;-------------------------------------------------------------------------;
;    name           set_protected_mode                                    ;
;                                                                         ;
;    description    This function puts the TiGA CD into protected code    ;
;                   support mode.  This is done by setting all the        ;
;                   "current" segment values to their corresponding       ;
;                   selector values.                                      ;
;-------------------------------------------------------------------------;

cProc   set_protected_mode,<NEAR,PUBLIC>,<es,si>

cBegin
        call    _get_segtable
        mov     dx,TigaCDAlias            ; We need and alias code selector
        mov     si,ax
        mov     es,dx
        mov     bx,TigaCDOemSel           ; Load selector
        mov     es:[si.selector_oems],bx  ; Save OEM selector
        mov     es:[si.current_oems],bx   ; Save current OEM
        mov     bx,TigaCDOemSel2          ; Load selector
        mov     es:[si.selector_oems2],bx ; Save OEM selector
        mov     es:[si.current_oems2],bx  ; Save current OEM
        mov     bx,TigaCDDataSel                ; Load selector
        mov     es:[si.selector_datas],bx ; Save DATA selector
        mov     es:[si.current_datas],bx  ; Save current DATA
        mov     bx,TigaCDAlias
        mov     es:[si.selector_alias],bx ; Save Alias selector
        mov     es:[si.current_alias],bx  ; Save current Alias
        cCall   GetDOSEnvironment,<>,<0>
        mov     word ptr es:[si].env_selector+2,dx   ; Set it
        mov     word ptr es:[si].env_selector,ax
        mov     es:[si.processor_mode],PROT_FLAG
cEnd

;------------------------------------------------------------------------;
;  short create_sel( real_seg, access_type)                              ;
;      short real_seg;     real mode code segment                        ;
;      short access_type;  data or code access                           ;
;                                                                        ;
;  Allocate and initialize protected mode compatible selector for        ;
;  specified real mode segment.                                          ;
;------------------------------------------------------------------------;
cProc   create_sel,<NEAR,PUBLIC>,<es>
    parmW   real_seg
    parmW   access_type
    localW  tempSel
cBegin
;------------------------------------------------------------------------;
;  call kernel and get an uninitialized selector                         ;
;------------------------------------------------------------------------;
        xor     ax,ax
        push    ax
        cCall   AllocSelector,<>,<0>
        mov     dx,ax
;------------------------------------------------------------------------;
;  We make a reverse alias of our code or data seg, to be changed to the ;
;  desired physical address indicated by real_seg. We do this to make    ;
;  sure the requested selector has the same access rights as our code or ;
;  data. We also don't know how to do it manually.                       ;
;------------------------------------------------------------------------;
        mov     ax,DataBASE             ;assume code access
        cmp     access_type,CODE_ACCESS ;q: were we right?
        je      init_sel                ;y:
do_data:
        mov     ax,CodeBASE             ;n: 
init_sel:
; make copy,changes code to data or vice-versa
        push    ax
        push    dx
        cCall   PrestoChangoSelector,<>,<0> 
        mov     tempSel,ax
; Now calculate a base for new selector equal to passed real_seg
        xor     dx,dx
        mov     bx,real_seg
        mov     dl,bh
        mov     cl,4
        shl     bx,cl
        shr     dx,cl
; Set selector base to new value. This call used to always return the
; selector in Windows 3.0, but in 3.1 it returns 7 in protected mode,
; we have a patch here until MS fixes the bug.
        push    ax
        push    dx
        push    bx
        cCall   SetSelectorBase,<>,<0>
        cmp     ax,7                    ;q: is return value 7?
        jnz     should_be_ok            ;n: should be ok
        mov     ax,tempSel              ;y: use saved sel instead
should_be_ok:
        mov     tempSel,ax
; set the limit of our new segment
        push    ax
        xor     dx,dx
        push    dx
        mov     dx,-1
        push    dx
        cCall   SetSelectorLimit,<>,<0>
        mov     ax,tempSel  
exit4:
cEnd

;-------------------------------------------------------------------------;
;  Interrupt handler variables                                            ;
;-------------------------------------------------------------------------;
old_int_vect    Dd      ?
cd_int_handler  Dd      ?
cd_irq_level    Db      ?
cd_int_number   Db      ?
old_imr         Db      ?

;-------------------------------------------------------------------------;
;    name           AI_Int_Handler                                        ;
;                                                                         ;
;    description    This routine is a real-mode ISR for when interrupt    ;
;                   communication is used between the GM and the CD       ;
;                   This routine passes control to the CD interrupt       ;
;                   handler which checks to see if the interrupt was for  ;
;                   it. This is returned in ax. If it was this routine    ;
;                   sends an EOI to the respective interrupt controllor   ;
;                   and returns to the interrupted routine. If not, it    ;
;                   passes control to the ISR further down the chain.     ;
;-------------------------------------------------------------------------;
AI_Int_Handler  proc    Far             ; TIGA communication interrupt handler 
        push    ax
        push    bx
        push    cx
        push    dx
        push    ds
        push    es
        call    cs:[cd_int_handler]
        cli                             ; Disable interrupts
        mov     al,EOI
        mov     cl,cs:cd_irq_level      ; Get interrupt level
        cmp     cl,8                    ; check for interrupts in controller 2
        jb      eoi_1  
        out     OCR_2,al                ; Issue a non-specific EOI to IC 2
eoi_1:
        out     OCR_1,al                ; Issue a non-specific EOI to IC 1
        sti                             ; Disable interrupts
        pop     es
        pop     ds
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        iret                            ; Pass control to next ISR in the chain
AI_Int_Handler  endp

;-------------------------------------------------------------------------;
;    name           install_isr                                           ;
;                                                                         ;
;    Entry:                                                               ;
;       ES:DI       Pointer to CD ISR routine                             ;
;                                                                         ;
;    description    This routine installs a real-mode ISR routine based   ;
;                   on the information passed in the ISR_Table which      ;
;                   specifies the interrupt level required. This routine  ;
;                   installs the AI_Int_Handler (above) into the required ;
;                   interrupt vector and unmasks the interrupt.           ;
;                   It also saves the required data (old interrupt vector ;
;                   old interrupt mask) so that the interrupt can be      ;
;                   uninstalled later.                                    ;
;-------------------------------------------------------------------------;
public install_isr
install_isr     proc near
        push    ds                      ; Save DS
        mov     bx,AIAlias              ; Get selector
        mov     ds,bx                   ; DS = Code Selector Alias
Assume  ds:nothing

; Step 1 -- Get Interrupt Number for our IRQ Level
        mov     ax,WORD PTR es:[di.CD_ISR]       ; Get CD ISR function ptr
        mov     WORD PTR ds:cd_int_handler,ax    ; and save it
        mov     ax,WORD PTR es:[di.CD_ISR+2]
        mov     WORD PTR ds:cd_int_handler+2,ax
        mov     ax,es:[di.CD_ISR_Level] ; Get the actual IRQ number
        mov     ds:cd_irq_level,al      ; and save it
        mov     bx,8                    ; IRQ0 --> INT8
        cmp     ax,8
        jl      IntLevelSet
        mov     bx,70h                  ; IRQ8 --> INT70
IntLevelSet:
        add     ax,bx                   ; Get Int Vect
        mov     ds:cd_int_number,al     ; Save it

; Step 2 -- Save old Int Vector at this number
        mov     bl,al                   ; CL = interrupt vector level
        mov     ax,0204h
        int     31h                     ; Get pmode int vect (CX:DX)
        mov     WORD PTR ds:old_int_vect,cx
        mov     WORD PTR ds:old_int_vect+2,dx

; Step 3 -- Install our routine at this number
        mov     dx,OFFSET AI_Int_Handler; Get pointer to interrupt handler
        mov     cx,cs                   ; CX:DX = Int vector
        mov     bl,ds:cd_int_number     ; BL = interrupt vector level
        mov     ax,0205h
        int     31h                     ; Set protected mode int vect

; Step 4 -- Enable our IRQ line in the Interrupt Controller
        mov     cl,ds:cd_irq_level
        cli                             ; disable all interrupts
        mov     dx,INT0_MASK            ; get mask for interrupt level 0
        rol     dx,cl                   ; shift to generate interrupt mask
        cmp     cl,7                    ; check for interrupts in controller 2
        ja      Mask_2
Mask_1:
        in      al,IMR_1                ; Read interrupt mask register
        mov     ds:old_imr,al
;       IO_Wait 1
        and     al,dl                   ; Mask off interrupt level
        out     IMR_1,al                ; Write new interrupt mask
        mov     al,SPECIFIC_EOI_OP
        or      al,cl                   ; Make specific EOI for interrupt
;       IO_Wait 1
        out     OCR_1,al                ; Issue specific EOI
        jmp     short Init_Exit
Mask_2:    
        in      al,IMR_2                ; Read interrupt mask register
        mov     ds:old_imr,al
;       IO_Wait 1
        and     al,dh                   ; Mask of interrupt level
        out     IMR_2,al                ; Write new interrupt mask
        mov     al,SPECIFIC_EOI_OP
        or      al,cl                   ; Make specific EOI for interrupt
        and     al,0F7h                 ; Mask off the MSB of the int number
;       IO_Wait 1
        out     OCR_2,al                ; Issue specific EOI
Init_Exit:
;
        pop     ds                      ; Restore our data seg
        sti                             ; re-enable interrupts
        ret
install_isr     endp

;-------------------------------------------------------------------------;
;    name           uninstall_isr                                         ;
;                                                                         ;
;    description    This routine uninstalls a real-mode ISR routine       ;
;                   which was previously restored by the install_isr      ;
;                   routine. This routine uses the Old interrupt vector   ;
;                   and old interrupt mask to restore the environment     ;
;                   prior to the interrupt routine being installed.       ;
;                   It also flushes any pending interrupts.               ;
;-------------------------------------------------------------------------;
uninstall_isr   proc near
assumes  ds, Data
        push    ds                      ; Save DS
        mov     bx,AIAlias              ; Get selector
        mov     ds,bx                   ; DS = Code Selector Alias
Assume  ds:nothing

; Step 1 -- Restore the Interrupt Controller
        cli                             ; disable all interrupts
        mov     cl,ds:cd_irq_level      ; Get interrupt vector level
        cmp     cl,7                    ; check for interrupts in controller 2
        ja      ReMask_2
ReMask_1:
        mov     al,ds:old_imr
        out     IMR_1,al                ; Restore interrupt mask register
;       IO_Wait 1
        mov     al,SPECIFIC_EOI_OP
        or      al,cl                   ; Make specific EOI for interrupt
;       IO_Wait 1
        out     OCR_1,al                ; Issue specific EOI
        jmp     short RemaskDone
ReMask_2:    
        mov     al,ds:old_imr
        out     IMR_2,al                ; Restore interrupt mask register
        mov     al,SPECIFIC_EOI_OP
        or      al,cl                   ; Make specific EOI for interrupt
        and     al,0F7h                 ; Mask off the MSB of the int number
;       IO_Wait 1
        out     OCR_2,al                ; Issue specific EOI
RemaskDone:

; Step 2 -- Restore Old Interrupt Pointer
        mov     cx,WORD PTR ds:old_int_vect
        mov     dx,WORD PTR ds:old_int_vect+2
        mov     ax,0205h
        int     31h                     ; Set protected mode int vect
Unin_Exit:
        pop     ds
        ret
uninstall_isr   endp

sEnd
end

