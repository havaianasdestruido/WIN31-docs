;****************************************************************************
;
;   WIN.ASM     - Exec windows kernel or dosx or Win386
;
;   This program will either EXEC Real mode windows or Win386
;
;   WIN /r      - Exec Real mode windows.
;   WIN /p      - Exec Protect mode windows (286 if on a 286 else 386)
;   WIN /2      - Exec Protect mode windows/286
;   WIN /3      - Exec Protect mode windows/286
;   WIN         - Exec default mode, ie PMODE if enough memory Real if not
;
;   Toddla      04/12/89    Wrote it
;
;   Mikecole    07/03/89    Added path search to qualify filename. win.ini.
;
;   Mikecole    07/15/89    Added mondo code to implement the three loaders
;                           in one concept. Also code to make the somewhat
;                           intellegent decision on which mode of windows to
;                           bring up. See the psuedo code below to understand
;                           the three loaders in one concept, and the 
;                           "intellegent loader concept".
;
;   Mikecole    08/21/89    Added more cmd line parsing code to handle the
;                           EMS usage modification switches.
;
;   Mikecole    10/25/89    Added code to check for shrinkable smartdrv.
;   Mikecole    10/31/89    Added code to check for required file handles.
;
;   Sandeeps    04/10/91    Added code to run the switcher and exit code
;                           handling.  
;
;----------------------------------------------------------------------------
;
;  Pseudo code for the "Intellegent 3 in 1 loader"
;
;
;  if argv[0] == win386 {
;     if win386.exe exists && himem present && 386 box {
;        exec win386.exe
;     }
;     else {
;        error "appropriate error message"
;     }
;  }
;  else if argv[0] == win286 {
;    if ext mem >= 286 pmode req && dosx.exe aval && himem aval && 286 box {
;         exec dosx.exe
;     }
;     else if kernel.exe exists {
;        exec kernel.exe
;     }
;     else {
;        error "appropiate error message"
;     }
;  }
;  else if argv[0] == win.com {
;     switch(argv[1]) {
;        case /p:
;           if win386.exe exists && himem present && 386 box {            
;              exec win386.exe
;           }
;           else if win286.exe exists && himem present && 286 Box {
;              exec dosx.exe
;           }
;           else {
;              error "appropiate error message"
;           }
;        case /3:
;           if win386.exe exists && himem present && 386 box {
;              exec win386.exe
;           }
;           else {
;              error "appropiate error message"
;           }
;        case /2:
;           if ext mem >= 286 pmode req && dosx.exe && himem && 286 Box {
;              exec dosx.exe
;           }
;           else if kernel.exe exists {
;              exec kernel.exe
;           }
;           else {
;              error "appropiate error message"
;           }
;        case no switches:
;           if win386 exists && ext mem >= 386 req && Himem && 386 box {
;              exec win386.exe
;           }
;           else if ext mem >= 286 pmode req && dosx.exe && himem && 386 Box {  
;              exec dosx.exe
;           }
;           else if kernel.exe exists {
;              exec kernel.exe
;           }
;           else {
;              error "appropiate error message"
;           }
;     }
;  }
;
;
;       Modification:
;
;       replace exec kernel.exe/ exec dosx.exe by
;
;       if dosswap.exe is aval {
;               initialize the switch_info struct with first entry 
;               pointing to kernel.exe/dosx.exe.
;               exec dosswap.exe
;       }
;       else
;        exec kernel.exe/dosx.exe
;
;
;   This code assumes es,cs,ds = PSP  !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
;
;****************************************************************************

;        .286   !!!!!!!!!!!!! May not be cool. !!!!!!!!!!!!!!!!

IFDEF DEBUG

PUBLIC err_286_m          ,code_start   ,not_2            ,ver_ok
PUBLIC pmode_done         ,entry        ,NoSmartShrinkCls ,xc_exit
PUBLIC err_386_m          ,restart      ,NoSmartShrink    ,seek_end_argv0
PUBLIC w386_done          ,no_restore   ,ok_to_steal      ,keep_looking
PUBLIC aRetF              ,NoEmm            ,continue_move
PUBLIC exename            ,NoEmm_No_close   ,finished_move
PUBLIC real_done          ,stack_top    ,fe_ok            ,cpu_exit
PUBLIC no_himem           ,blowaway     ,find_end         ,Restore
PUBLIC ext_mem_fnd        ,LogoCopy     ,slash            ,Logo
PUBLIC wrong_ver          ,Version_OK   ,copy             ,lgo1
PUBLIC himem_done         ,cmd_loop     ,Next_CWD_char    ,LogoSignature
PUBLIC HMA_Error          ,cont         ,None_needed      ,init
PUBLIC Look_More          ,switch       ,Next_exe_char    ,Check_DosVer
PUBLIC XMS_ok             ,check_e      ,pre_error        ,Identify_Argv0
PUBLIC chk_friendly       ,e_specified  ,NextDigit        ,NumField
PUBLIC no_go_286          ,nFlg         ,TestDigit        ,set_pmode286
PUBLIC w286p_ok           ,check_r      ,GotNum           ,set_win386
PUBLIC HMA_Error2         ,check_s      ,RetNum           ,mem_win386
PUBLIC Look_More2         ,check_2      ,nofile           ,mem_pmode286
PUBLIC XMS_ok2		  ,check_3	,envline1	  ;,set_real
PUBLIC chk_friendly2      ,parse_done   ,end_string       ,Mov_Argv0_To_Env
PUBLIC no_go_386          ,next_chk     ,path_found       ,cpu_type
PUBLIC w386_ok            ,win_comf     ,look_next_seg    ,himem_test
PUBLIC Got_EMM_Open       ,win286_p     ,find_next_seg    ,find_exe
PUBLIC Not_Importable_EMM ,win386_p     ,last_try         ,XmsCall
PUBLIC no_386lim_present  ,no_switches  ,cat_execname     ,mem_from_SD
PUBLIC done_lim_check     ,win286_e     ,cat_str          ,pmode_emm_present
PUBLIC Check_Cnt          ,prt_err      ,no_success       ,friendly_emm_guy
PUBLIC HaveHandles        ,force_real   ,qualify_success  ,Check_For_EMM_Handles
PUBLIC init_ok            ,nextline     ,emm_present      ,ver_failed
PUBLIC continue           ,path_sep     ,look_CWD         ,look_path
PUBLIC init_filleb        ,win386_com   ,existance_test   ,win286_com
PUBLIC no_logo_code       ,init_exit    ,finished_ID      ,Not_Importable_EMM
PUBLIC look1              ,seek_end     ,try_exe
;PUBLIC dup_error          ,handle_error ,handles_ok
PUBLIC fhandles           ,new_psp      ,Old_PSP_hptr     ,Old_PSP_hCnt

ENDIF


    TRUE  = 0FFh
    FALSE = 00h

IFDEF ROM
include ..\..\inc\rom.inc
ENDIF

EMSF1_ADVANCED_OFF = 02h        ; User said don't use advanced EMS (/N)
    
STACKSIZE          = 256d       ; need some stack space.

ER_APP_SWAP_IN          equ     14
ER_EXEC_FAILS           equ     16
ER_INCORRECT_SWAPPER    equ     81

INSTALLCHECK    equ     160ah
ENHANCEDMODE    equ     3
STANDARDMODE    equ     2
REALMODE        equ     1
VERSION31       equ     030ah
WIN386CHECK	equ	1600h
WIN386GETVMID	equ	1683h


WriteAux    macro   dstr
	local   WriteAuxStr,WriteAuxStrLen

;;;ifdef        DEBUG

	jmp     @F

WriteAuxStr     db  dstr,10,13
WriteAuxStrLen  equ $-WriteAuxStr

@@:
	push    ax
	push    bx
	push    cx
	push    dx
	push    ds

	mov     ax,cs                   ;Get segment of string into ds
	mov     ds,ax
	lea     dx,WriteAuxStr
	mov     cx,WriteAuxStrLen
	mov     bx,0003h                ;standard aux device
	mov     ah,040h                 ;Write String
	int     21h

	pop     ds
	pop     dx
	pop     cx
	pop     bx
	pop     ax
;;;endif
	endm

;   These are the minimum extended memory values under which this loader
;   will start win386 and win286 pmode.
;

    MS_HIMEM_VER   = 228h        ; Himem version.
    W386_MIN       = 1024d       ; Win386 requires 1 meg extended memory.
    W286PMODE_MIN  = 192d        ; Win286 Pmode requires 192 k ext memory.
    MEM_CONV_REAL  = 24063d      ; Minimum amount conventional memory in PARAGRAPHS!
    MEM_CONV	   = 17000d	 ; Minimum amount conventional memory in PARAGRAPHS!
				 ; for 286 rmode (in paragraphs) (272,000 Kb).

    WF_CPU086088   = 0000h
    WF_CPU186      = 0001h
    WF_CPU286      = 0002h
    WF_CPU386      = 0004h
    WF_CPU486ORABV = 0008h

    MEM_CONV_REAL_KB    = 178h
    MEM_CONV_KB         = 100h

    MIN_FH         = 20d         ; Minimum number of free file handles.
;
;   Magic return codes from windows...
;
    WEC_RESTART    = 42h           ; restart windows
    WEC_EX_RESTART = 44h	   ; exec and restart
    W386_RESTART_CMD = 4b20h
IFDEF MINOLDAP
    WEC_MINOLDAP    = 50h           ; exec dos ap and then restart windows
ENDIF

;   Definitions for video bios area.

    BIOS_ROWS      = 84h           ; Video BIOS data location for num rows.
    Video_Bios_Seg = 40h           ; Video BIOS Seg.

SUPPRESS = 'y'

include smartdrv.inc

IFDEF MINOLDAP
include pdb.inc
ENDIF

;
; Some needed structure declarations.
;
    
FARPTR      STRUC
	off     dw      ?
	sel     dw      ?
FARPTR      ENDS

SLOADPARAMS  STRUC
	env         dw      0    ; Segment of environment
	cmd         dd      0    ; Far pointer to Command line
	fcb0        dd      0    ; Far pointer to First default FCB
	fcb1        dd      0    ; Far Pointer to Second default FCB
SLOADPARAMS   ENDS


_TEXT   SEGMENT word public     'CODE'  
	ASSUME  cs:_TEXT, ds:_TEXT, ss:_TEXT

	org     0100h

code_start:

	jmp     entry      ; Leap like a frog over the David W. data.

StartFlag       db      'X'      ; 102h patched to 'Y' by setup for single app
		db      'W'      ; 103h  

;;EMSFlags        db       0       ; 104h Locations of flags.
;;LineOffset      dw       0       ; 105h Offset to apply to EMS line.
;;LargeFrameSize  dw       0       ; 107h Min size of large frame allowed.
CmdLineLen      dw       0       ; Command line lenght will be saved here.
ExecSwap        db       0       ; Whether dosswap was execd.
oldint2fHandler dd       0       ; address of old int2f handler.
CmdOffset       dw       0       ; offset into exename of (dosswap/winswap)
LenExeName	dw	 0	 ; length of exe to invoke...
SMRTDRVDelta    SD_IOCTL_WR_GrwShrk <,0>        ; Struc to IOCTL write SMARTDRV
SMRTDRVName     db      'SMARTAAR',0            ; Name for smart drive opens
NewHandles      dw      0       ;# handles to be added
NewTableSize    dw      0       ;the size of the sft table to be added.
LastTableAddr   dd      0       ;address of the last table
LastTableDouble dd      0       ;entry in the last table.
num_count	db	0
include	user1.inc
IFDEF MINOLDAP
Actual_int21	dd	?
idt_save	dw	0
arenah_save	dw	0
romw_psp	dw	0
romw_env	dw	0
tsr_active	db	0
ENDIF

IFDEF ROM

	; let's try to leave this the last thing before entry so its
	; easy to find by OEM's that want to patch this address.
	; didn't want to put it at the beginning because that stuff
	; semi looks position dependant???

	if1
	%OUT	Hardcoded ROM address!	Fix me, fix me, fix me!
	endif

parROMTOC	dw	09000h
ENDIF


entry:
	;
	;   call init code, will fill out execblock and put file to exec
	;   in exename.  ax will contain amount of memory past blowawy to
	;   save (note this will be the logo restore code)
	;


;        WriteAux '!!!!!!! Entry point to win.com !!!!!!!'

	call    init
	
	mov     bx, offset stack_top
	mov     sp, bx                  ; move stack down

	mov     bx, offset blowaway
	add     bx, ax                  ; logorestore code size+ others

	;   The size in ax should be the size of global buffer size + code of
	;   switcher stub in standard and real mode. In enhanced mode, 
	;   ax should be ONLY size of logorestore code.

	add     bx, 15                  ; round up
	mov     cl, 4
	shr     bx, cl                  ; length of win.com
	mov     ah, 4Ah                 ; shrink PSP + CODE + STACK

;        WriteAux '!!!!!!!! Win.com is shrinking its self !!!!!!!!'

	int     21h
	mov     bx,NewTableSize
	or      bx,bx
	jz      restart
	mov     ah,48h                  ;get memory for sft block
	int     21h
	jc      restart                 ;couldn't get it
	les     bx,LastTableAddr        ;
	mov     word ptr es:[bx],0
	mov     word ptr es:[bx][2],ax
	mov     es,ax
	mov     word ptr es:[0],-1      ;eoc
	mov     word ptr es:[2],0       ;
	lea     si,iinfo                ;for enhanced mode, this is useless.
	mov     word ptr [si],0
	mov     word ptr [si][2],ax
	mov     ax,NewHandles
	mov     es:[sftCount],ax        ;save count
	mov     di,sftFile
	mov     cx,NewTableSize
	shl     cx,1                    ;words.
	shl     cx,1
	shl     cx,1
	sub     cx,3
	xor     ax,ax
	rep     stosw   
restart:

	mov     ax,cs
	mov     ds,ax
	mov     es,ax

IFDEF MINOLDAP
	cmp	Execswap, 1		
	jz	@f	
	jmp	enh_exec
@@:
; ROM Windows doesn't get EXEC'd, but it does need a PSP.  Allocate
; memory for a PSP and fill in the termination address and cmd line.

	mov	ah,48h			; allocate a block for the PSP
	mov	bx,10h
	int	21h
	jnc	@f
no_mem_err:
	mov	dx,offset msg_nomem	; should be plenty of memory, but...
	mov	ah,9h
	int	21h
	mov	ax, 4cffh
	int	21h			; return to dos with error ff
	; bye
@@:
	mov	dx,ax			; duplicate our PSP into new block
	mov	romw_psp, ax
	mov	si,10h
	mov	ah,55h
	int	21h

	; dosx looks beyond its env blk for argc(word=1) and argv
	; to figure out the system dir (basically windir)
	; Our argc/argv was trashed when windir was added
	; to our env. So we hand create an env seg for dosx

	mov	ah,48h			; allocate a block for the env
	mov	bx, slenenv		; slenenv is sz in paras
	int	21h			
	jc	no_mem_err

	push	ds
	mov	romw_env, ax
	cld
	mov	ds, cs:swindir.sel
	mov	es, ax			; new env seg
	xor	di, di
	xor	si, si
nextl:
	lodsb
	stosb
	or      al,al                   ; each environment string is single
	jnz     nextl   	        ; null terminated.
	lodsb
	stosb
	or      al,al                   ; Now look for end of environment
	jnz     nextl	                ; block.
	mov	al, 1
	stosb	
	mov	al, 0
	stosb	
	mov	si, cs:swindir.off
@@:	
	lodsb
	stosb
	or	al, al
	jnz	@b
	dec	di
	mov	al, '\'
	stosb
	mov	si, offset cs:szdosx
	pop	ds
@@:
	lodsb
	stosb
	or	al, al
	jnz	@b
	mov	ax, es


	mov	es,dx			; set exit address so we get control
	mov	es:[2ch], ax		; hand-crafted env seg
	mov	word ptr es:[PDB_exit],offset RetFromWin
	mov	word ptr es:[PDB_exit+2],cs

	cld				; copy the cmd parameters to the
	xor	cx,cx			;   command tail location in the
					;   new PSP.
	mov	si, 80h
	mov	cl,byte ptr ds:[si]
	mov	di,80h
	inc	cx			; for the count and
	inc	cx			;   trailing CR
	rep movsb

	mov	ax,parROMTOC
	mov	ds,ax
	assume ds:nothing

	push	word ptr ds:[DOSX_CSIP][2]
	push	word ptr ds:[DOSX_CSIP][0]

	push	es
	pop	ds

	retf				; enter ROM code with DS=ES=PSP

	assume ds:_TEXT

enh_exec:
ENDIF
	mov	ah,48h			; works around an arena walking/
	mov	bx,-1			; PSP tracking bug in NOVELL.
	int	21h			; coalesce free arenas.

	inc	num_count		; one more pass
	mov     bx, offset execblock    ; es:bx == pointer to param block
	mov     dx, offset exename      ; ds:dx == file to exec

;;        WriteAux '!!!!!!!! Win.com is now going to exec windows !!!!!!!'

	mov     ax, 4B00h               ; EXEC !!!!!
	int     21h

	push	cs
	pop	ds			; address data...
	jnc	@f			; now that we care for
	mov	ah,9h			; robustness
	mov	si,dx
	add	si,LenExeName		; point to proper...
	mov	byte ptr [si], '$'	; way of inserting that '$'
	int	21h
	mov	byte ptr [si], 0	; put null back.
	mov	dx,offset msg_execfailed	
	mov	ah,9h
	int	21h
	lea     di,gresswitchinfo
	mov	ax,-1
	mov     [di].Exit_Code,ax
	jmp	SHORT skip_gexitcode	; exit code = -1
@@:
;
;       We have returned from windows,
;       check for magic EXIT code and restart windows?
;       restore the video mode (call copied logo restore)
;
RetFromWin:
	mov     ah,4dh
	int     21h			;get exit code.
skip_gexitcode:
	cmp     ExecSwap,1              ;Did we execute Dosswap ?
	jnz     @F                      ;switcher unhook not required.
	jmp     Swapper_Cleanup         ;we can toast this code in /3 option.
Ex_Restart:
	call	RestoreScreenState
	mov	ax,cs
	mov	ds,ax
	mov	es,ax
	lea	dx,DosCmd		; exec doscmd
	lea	bx,DCexecblock
	mov	ax,4b00h
	int	21h
	push	cs
	pop	ds			; restore ds
	ret
Fix_Params:
	mov	word ptr ds:[80h],0d00h	; set cmd line len to 0.
restart_near:
	call	RestoreScreenState	; restore the screen state...
	jmp	restart
@@:
	cmp     al, WEC_RESTART         ;special hack for setup
	jz	Fix_Params		;Not setup, get out.

	cmp	al, WEC_EX_RESTART	;special hack for likes of commdlg 
	jnz	NEx_Restart		; no, get out
	call	Ex_Restart		; exec dos command
	jmp	SHORT Fix_Params	; restart
NEx_Restart:
	cmp     al,0
	jne     no_restore              ;some error, don't call restore.

;
;   NOTE: Logo code assumes DS == CS
;

old_restore:

	call	RestoreScreenState
	xor     al,al                   ;no error.

no_restore:

	push    ax
	push    cs
	pop     ds
IFNDEF	ROM
	cmp	ExecSwap,1
	je	SHORT SkipResetInt2f
ENDIF
	mov     dx, word ptr oldint2fHandler
	mov     ds, word ptr oldint2fHandler + 2
	mov     ax,252fh
	int     21h
SkipResetInt2f:
	pop	ax

	push    ax
	push    cs
	pop     ds
	assume  ds:_TEXT

; Restore SmartDrv cache size if it was shrunk

	cmp     SMRTDRVDelta.SD_I_W_GS_Size,0
	je      short NoSmartReset

	mov     dx,offset SMRTDRVName
	mov     ax,3D02h
	int     21h
	jc      short NoSmartReset

	mov     bx,ax
	mov     SMRTDRVDelta.SD_I_W_FuncGS,SD_IOCTL_WR_Grow_Cache
	mov     dx,offset SMRTDRVDelta
	mov     cx,SIZE SD_IOCTL_WR_GrwShrk
	mov     ax,4403h
	int     21h
	mov     ax,3E00H
	int     21h

NoSmartReset:

	cmp     NewTableSize,0
	jz      NoSFTShrink
	les     bx,LastTableAddr
	mov     ax,word ptr LastTableDouble     ;shove back the dword.
	mov     word ptr es:[bx],ax
	mov     ax,word ptr LastTableDouble+2
	mov     word ptr es:[bx][2],ax

NoSFTShrink:

	pop     ax
	mov     ah, 4Ch         ; Bye!
	int     21h

aRetF:
	retf

RestoreScreenState proc near
	mov     ax,LogoRestore.sel		; selector for logorestore
	mov     ds,ax
	call    DWORD PTR cs:[LogoRestore]	; restore
	ret
RestoreScreenState endp

int2fEnhancedHook:

IFDEF ROM
	cmp	ax, ROMINSTALLCHECK
	jnz	@F
	int	3
	xor	ax, ax
	mov	bx, CS:parROMTOC
	iret
@@:
	cmp	WhichMode, ENHANCEDMODE
	jz	@F
	jmp	dword ptr cs:oldint2fhandler
@@:
ENDIF

	cmp     ax,INSTALLCHECK         ;is this installation check ? 
	jz      SHORT iCheck
	cmp	ax,W386_Restart_Cmd	;special hack for commdialog etc.
	jz	SHORT Do_RC
	jmp     dword ptr cs:oldint2fHandler    
Do_RC:
	;
	; We have to return the address of dos cmd.
	;
	xor	ax,ax			; success!
	push	cs
	pop	dx			; dx:cx => dos cmd
	mov	cx,offset cs:DosCmd	; the offset
	iret
iCheck:
	xor     ax,ax
	mov     bx,VERSION31
	mov     cx,ENHANCEDMODE
	iret

LogoRestore     FARPTR        <>     ; Declare far pointer to restore code.
execblock       SLOADPARAMS   <>     ; Declare struc to hold load prams.
DCexecBlock	SLOADPARAMS   <>     ; declare struc to hold dos exec params
DosCmd		db 128 DUP (0)	     ; dos cmd line
DosParams	db 128 DUP (0)	     ; command tail for dos exec
extrn		IsMsDOS:NEAR
extrn		Restore:NEAR
extrn		Logo:NEAR
extrn		Logosignature:NEAR
exename:                             ; Use up some stack space here.
	even
stack   db      STACKSIZE dup(?)
stack_top:

ALIGN 16
blowaway:
;
;   This is where we will copy the logo restore code, so we can shrink
;   our code as small as posible
;

LogoCopy:
	db 128 dup(?)


; ***********  everything past here is toast in enhanced mode ****************

whichmode       dw      0
IFDEF MINOLDAP
WoaPath			db	80 dup (?) 	;file to execute
WoaParams		db	130 dup (?) 	;parameters to it
WoaFcb1			db	32 dup (?) 	;first FCB
WoaFcb2			db	32 dup (?) 	;second FCB
WoaParamBlock		dw	7  dup (?) 	;parameters for EXEC
swindir			FARPTR	<>
slenenv			dw	0
szdosx			db	'dosx.exe',0
	assume  ds:nothing
include switch.asm
dgresswitchinfo		db SIZE Switch_Info DUP(?)

ENDIF

;-----------------------------------------------------------------------;
;
; Swapper_Cleanup:
;                                                                       ;
; Assumes:      DS=CS                                                   ;
;-----------------------------------------------------------------------;

Swapper_Cleanup:

	assume  ds:_TEXT

IFNDEF MINOLDAP
	mov     word ptr ds:[80h],2002h ;we have to make sure that dosswap.exe
	mov     word ptr ds:[82h],0d08h ;gets its magic parameters.
ENDIF
	lea     di,gresswitchinfo

	mov     bl,[di].Num_Programs
	sub     bl,[di].Num_Wpgms
IFNDEF MINOLDAP	
	; in case of MINOLDAP we rely on ax got form int 21 (ah = 4d) call
	mov     ax,[di].Exit_Code
ENDIF
	mov     cx,[di].ExitCodeOwner   ;exit code belongs to this app (cl).

	inc     bl

	cmp     bl,1                    ;any entries ?
	jb      No_More_Entries         ;No more entries.
	jz      just_one_app            ;only one entry.

; more than one app. Is there an error ?

	or      ax,ax
	jnz     Gt1Error		
	jmp	go_to_restart           ;> 1 apps, no error

Gt1Error:

IFDEF MINOLDAP
	cmp	al, WEC_MINOLDAP
	jnz	@f		
	jmp	minold_hndl
@@:
ENDIF

; error!! If the error is because of windows then we have to get out. 
	
	cmp     cl,MAX_NUM_PROGRAMS - 1 ; is this the last entry ? 
	jz      irrecover_error         ; yes, last entry is always shell.
	mov     bl,0
	call    Get_Ith_List_Program_Entry
	mov     ax,[si].Window_Handle
	mov     [di].ExitCodeOwner,ax   ;the error is because of this.
	mov     bl,[di].Num_programs
@@:
	call    _TOTOP_ITH_LIST_PROGRAM_ENTRY
	test    es:[si].Program_Flags,F_SHELL
	jnz     go_to_restart
	jmp     short @B

just_one_app:

	or	cx,cx			;Is this Dos task switcher ?
	jnz	NotDosTaskSwitcher
	mov	[di].Exit_Code,-1
	jmp	short No_More_Entries

NotDosTaskSwitcher:

	cmp     al,WEC_RESTART          ;do we have to fake setup ?
	jz      fake_setup
	cmp	al,WEC_EX_RESTART	; funny stuff
	jne	SHORT no_fakes
	call	Ex_Restart		; do exec stuff
	jmp	SHORT fake_setup	; continue
no_fakes:
	cmp     ah,ER_INCORRECT_SWAPPER
	jz      No_More_Entries
	cmp     ah,ER_EXEC_FAILS        ;failed exec.err_message is on screen
	jz      No_More_Entries         ;get out.
	or      ah,ah                   ;is there an error ?
	jnz     irrecover_error         ;yes, get out.
	jmp     short go_to_restart     ;no error, restart.     

fake_setup:
	mov     bl,0
	mov	num_count,bl		; first exec
	call    Get_Ith_List_Program_Entry      ;ds:si -> entry.
	mov     [si].Program_Id,0
	mov     [si].Id_Serial,0                ;fake first execution.
	mov     [si].Exit_Code,0                ;make exit code 0.
	mov	word ptr [di].Parameters,0D00h	;cmd line truncated to 0.
	jmp     short go_to_restart             ;restart

No_More_Entries:

	call    Switcher_Unhook                 ;unhook the switcher    
	mov     ax,cs:gresswitchinfo.Exit_Code
	or      ah,ah
	jz      @F
	jmp     no_restore
@@:
	jmp     old_restore

; must be some error, get out.
irrecover_error:
	push    ax
	mov     ax,3
	int     10h                             ;set to text mode.
	pop     ax
	mov     dx,offset err_cant_start
		
	cmp     num_count,1			;how many times exec'ed
	jz     @F				;only once.
	mov     dx, offset err_wnd_swap
@@:     
	mov     ah,09h
	int     21h
	jmp     No_More_Entries


go_to_restart:

	lea     si, exename
	add     si, CmdOffset
	push    si
IFDEF ROM
	mov     byte ptr [si], 'r'
ELSE
	mov     byte ptr [si], 'w'
ENDIF
	mov     bl,0
	call    Get_Ith_List_Program_Entry
	cmp	[di].Exit_code,0		; error ?
	jnz	SHORT ExitCodeOwnerFixed	; yes,exit code has been fixed
	mov	ax,[si].Program_Id
	mov	[di].ExitCodeOwner,ax
ExitCodeOwnerFixed:
	test    [si].Program_Flags,F_WINDOWS_TASK
	pop     si
	jnz     @F
	mov     byte ptr [si], 'd'
@@:
	jmp     restart_near			; This restores screen and goes

IFDEF MINOLDAP
minold_hndl:
	;ds:di -> SwitchInfo Struc

	test	byte ptr [di].cmdcom, 1			; newutils sets this is
	jz	@f				; if ap is command.com
	mov	byte ptr [di].cmdcom, 0
	mov	dx,offset msg_cmdcom		; type exit to get back to romw	
	mov	ah,9h
	int	21h
@@:
	; copy program name to WoaPath (expect null-term)
	push	di
	lea	si, [di].Program_Name
	mov	di, offset WoaPath
@@:
	mov	al, [si]
	mov	[di], al
	inc	si
	inc	di
	or	al, al			; null term
	jnz	@b
	pop	di

	; copy params
	push	ds
	pop	es
	lea	si, [di].Parameters
	mov	di, offset WoaParams
	xor	ch, ch
	mov	cl, byte ptr [si]
	inc	cx			;for count
	inc	cx			; for trailing 0d
	cld
	rep	movsb

	; fill in woafcb from params
	mov	si, offset WoaParams+1
	mov	di, offset Woafcb1
	mov	ax, 2901h
	int	21h

find_next_arg_1:
	lodsb				;get the next byte
	cmp	al,0dh			;end of command line?
	je	no_more_args		;there is no second argument
	cmp	al,' '			;space ?
	jz	find_next_arg_1
	cmp	al,'='
	jz	find_next_arg_1
	cmp	al,','			;comma ?
	jz	find_next_arg_1
	cmp	al,';'			;semicolon ?
	jz	find_next_arg_1
	cmp	al,09H			;tab
	jz	find_next_arg_1
	cmp	al,0AH			; Line Feed
	jz	find_next_arg_1		;yes, skip over it
	dec	si			;point to this char
	xor	al,al		        ; set zero flag
	jmp	short find_next_arg_ret
no_more_args:
	dec	si
	or	al,al			;If end then AL is non zero
find_next_arg_ret:
	jnz	@f			; no second arg
	mov	di, offset Woafcb2
	mov	ax, 2901h
	int	21h
@@:
	pushf				; save flags (IF)
	cli				; not sure if this is really reqd
	; save IDT for TSR handling
	mov	ah, 48h			; alloc mem
	mov	bx, 64			; 256*4 for IDT 
	int	21h
	jnc	@f
	jmp	tsr_prep_fail
@@:
	push	es
	push	ds
	mov	es, ax
	mov	idt_save, ax		; to restore idt after dos app
	xor	si, si
	assume	ds: nothing
	mov	ds, si			; IDT at 0:0
	mov	di, si
	mov	cx, 256*4/2
	cld
	rep	movsw

	; save chain of arena hdrs after us. 
	assume ds:_TEXT
	pop	ds
	xor	cx, cx			; count of arena hdrs (for dyn alloc)
	mov	bx, ds			; this is PSP seg
	dec	bx			; arena
next_arena:
	mov	es, bx			; point to arena
	inc	cx			; count this arena header
	cmp	byte ptr es:[0], 5ah	; last one?
	jz	@f
	mov	ax, es:[3]		; size in paras
	add	ax, 1			; for the arena hdr
	add	bx, ax
	jmp	next_arena
@@:
	; cx has # of headers to be saved, alloc (cx * 16) bytes
	inc	cx			; possible extra arena hdr this alloc
	mov	ah, 48h			; is gonna cause
	mov	bx, cx
	int	21h
	jnc	@f
	jmp	tsr_prep_fail
@@:
	mov	es, ax
	mov	arenah_save, ax		; to restore arena chain after dosapp
	assume	ds: nothing
	push	ds
	; now save the arena hdrs
	xor	di, di			; es:di -> arenah_save start
	mov	bx, ds			; this is PSP seg
	dec	bx			; arena
next_ah:
	mov	ds, bx			; point to arena hdr
	xor	si, si
	mov	cx, 8			; arena hdr is 1 para( 8w)
	rep	movsw			; save it
	cmp	byte ptr ds:[0], 5ah	; last one?
	jz	@f
	mov	ax, ds:[3]		; size in paras
	add	ax, 1			; for the arena hdr
	add	bx, ax
	jmp	next_ah
@@:
	assume ds:_TEXT
	pop	ds
	pop	es
	popf				; restore flags (IF)

	; hook int21 to note tsr calls by dos app
	push	es
	mov	ax, 3521h
	int	21h
	mov	word ptr [Actual_int21+2], es
	mov	word ptr [Actual_int21], bx
	mov	ax, 2521h
	mov	dx, offset min_int21_isr
	int	21h
	pop	es
	mov	byte ptr cs:[tsr_active], 0		; reset tsr_active flag

	; prepare param blk for exec
	mov	ax, ds
	mov	[WoaParamBlock+4],ax	;segment for parameter block
	mov	[WoaParamBlock+8],ax	;segment for first FCB
	mov	[WoaParamBlock+12],ax	;segment for the second FCB

; now load the 3 offsets

	mov	ax,offset WoaParams
	mov	[WoaParamBlock+2],ax	;osffet for parameters
	mov	ax,offset WoaFcb1
	mov	[WoaParamBlock+6],ax	;offset for first fcb
	mov	ax,offset WoaFcb2
	mov	[WoaParamBlock+10],ax	;offset for second fcb

	;setup es:bx to point to paramblock and,
	; ds:dx point to file to execute
	mov	bx, offset WoaParamBlock
	mov	ax, ds:[2ch]	; pass our env 
	mov	es:[bx], ax
	mov	dx, offset WoaPath

	; exec the ap
	mov	ax, 4b00h
	int	21h

	cmp	byte ptr cs:[tsr_active], 1
	jnz	@f
	call	ProcessTsr
@@:
	; restore idt & arena chain to pre-dos app state.
	pushf					; save IF
	cli					; play safe (and slow?)
	push	es
	push	ds
	xor	si, si
	mov	es, si
	mov	di, si
	mov	ds, idt_save
	assume ds:nothing
	mov	cx, 256*4/2
	cld
	rep	movsw
	pop	ds
	assume	ds:_TEXT
	; restore arena chain
	pop	es

	push	es
	push	ds
	mov	bx, es
	dec	bx				; point to our arena hdr
	xor	si, si
	mov	ds, arenah_save
	assume	ds:nothing
@@:
	mov	es, bx
	xor	di, di
	mov	cx, 8				; 8w is the arena hdr
	rep	movsw
	cmp	byte ptr es:[0], 5ah
	jz	short ah_restored
	mov	ax, es:[3]			; get size of this arena
	add	ax, 1				; for the hdr
	add	bx, ax
	jmp	@b
ah_restored:
	pop	ds
	pop	es
	popf					;restore IF
	assume	ds:_TEXT
	push	es
	mov	ah, 49h				; free mem
	mov	es, idt_save
	int	21h
	mov	es, arenah_save
	int	21h
	pop	es

tsr_prep_fail:
	; ap has exited, delete it from ss
	; we delete by restoring ss from dgresswitchinfo
	lea	si, dgresswitchinfo		; copy of ss at first init
	lea     di,gresswitchinfo		; this is easier than
	mov	cx, SIZE Switch_Info		; getting all that code here
	cld
	rep	movsb

	push	es			; free env,PSP allocated for romw
	mov	es, romw_psp
	mov	ah, 49h
	int	21h
	mov	es, romw_env
	mov	ah, 49h
	int	21h
	pop	es
	; restart windows
	jmp	restart

min_int21_isr proc near
	cli
	cmp	ah, 31h
	jnz	@f
	mov	byte ptr cs:[tsr_active], 1
@@:
	jmp	cs:[Actual_Int21]
min_int21_isr endp

include woatsr.asm
ENDIF
include	user2.inc
;---------------------------------------------------------------------------

	assume  ds:nothing
IFNDEF MINOLDAP
include switch.asm
ENDIF
No_Global_Memory:

include alloc.asm

blow_before_alloc:

;
; ***********   every thing past here is toast in std and real mode **********
;
; Everything that is put after this line is put here for a reason. We want
; to keep the resident portion of win.com (the stub) as small as possible !
;
sftsize         dw      0
GlobalNetHeapSize       dw      0        ; size of global heap= 80 paras.
ret_addr dw     0
systemlen     = 7        ; length of "system\"
pkernellen    = 8        ; length of "krnl286 "
pathlen       = 4        ; length of "path"
path          db 'PATH'
szKernel      db 'system\kernel.exe',0
szWin386      db 'system\win386.exe',0
szWin286      db 'system\dosx.exe',0    ;system\dosx.exe
IFDEF ROM
szDosswap     db 'system\rswap.exe',0
ELSE
szPKernel     db 'krnl286 ',0                   ;krnl286
szDosswap     db 'system\wswap.exe',0 ;system\wswap.exe
szWinSwap     db 'system\dswap.exe',0   ;system\dswap.exe
ENDIF
tempexe       db  80 DUP(0)
sys_handle      dw      0
cputypesw     dw        0
SavedExeName    db      80      dup     (0)     ;;save exename here

szWindir      db 'windir=',0        ; Name of new environment var.
env_var_len   = 7                   ; Length of environment var, minus the =.

fhandles      dw MIN_FH   dup(?)    ; Room for MIN_FH number of file handles.
new_psp       db MIN_FH+12 dup(0ffh) ; New PSP area for > 15 handles.
Old_PSP_hptr  FARPTR        <>      ; Storage for old PSP handle pointer.
Old_PSP_hCnt  dw  ?                 ; Storage for old PSP handle count.
com1          db 'com1',0           ; this is what I'm going to open in
				    ; the min handle test code.
include win.inc                     ; Translatable text lives here.
include ioctl.inc                   ; Structure of the data returned on the
				    ; SMARTDRV and EMM IOCTL read calls lives
				    ; here.

CWDbuffer     db  64 dup(?)         ; Needed for int21h/47h GetCWD call.

fpEnvironment FARPTR     <>         ; declare far pointer to environment.
fpArgv0       FARPTR     <>         ; declare far pointer to argv0.
xms           FARPTR     <>         ; declare far pointer to XMS call.

switch_r      db FALSE
switch_2      db FALSE
switch_3      db FALSE

win286        db FALSE
wincom        db FALSE
win386        db FALSE
bDo_Logo      db TRUE
sign          db   0
DosVersion      dw      0
CheckDos	db	0

include misc.asm
include userpro.asm

;****************************************************************************
;
;  init
;
;  do all the init stuff, parse command line, determine what exe to run,
;  run the logo code. These are the command line prams we parse.
;
;  /2          - Force 286 pmode.
;  /3          - Force win386.
;  /s          - Standard Mode (286 pmode).
;  /r          - Force real mode.
;  /n          - Look for the NO EMS flag (/n)
;  /l[+/-NNNN] - or for the /l (+-) below line offset
;  /e[NNNN]    - or for the /e minimum large frame size allowed
;
;  ENTRY:  es,cs,ds = PSP
;  EXIT:   exename contains file name to execute
;
;
;****************************************************************************


init    PROC NEAR

	mov     LogoRestore.sel,0
	mov     LogoRestore.off,0
	mov	si,LogoRestore.sel
	call    Check_DosVer          ; First, check for correct DOS ver.
	jnc     Version_OK            ; Carry set, version check failed.
	jmp     prt_err

Version_OK:

	push    cs
	pop     es
	call    check_real            ; make sure we have enough conventional memory
	jnc     enough_real_mem
	jmp     prt_err

enough_real_mem:

	call	Identify_Argv0	      ; First identify the name of the exe.


	; parse cmd line looking for /2 /3 /r /s /n /l[+/-NNNN] /e[NNNN] /a
	; (ROM version currently has no parameters)(6/91 accepts /2/3/s

	cld
	xor     cx,cx                 ; initilize cmd tail len.
	xor     ax,ax
	mov     si,80h                ; PSP:0080h = command args (tail).
	lodsb
	mov     cl,al
	cmp     cl,0
	jne     cmd_loop
	jmp     parse_done            ; if cx = 0 then no need to parse.

cmd_loop:
	lodsb                         ; Get a byte from the cmd tail.
	dec     cx                    ; Decrement tail len.
	jnz     cont
	jmp     parse_done            ; If count = 0, no need to look further.

cont:        
	cmp     al,' '                ; get past the space to the switch char.
	jz      cmd_loop
	cmp     al,9                  ; get past a tab to the switch char.
	jz      cmd_loop

	cmp     al,'-'                ; Look for a switch char.
	je      switch
	cmp     al,'/'                ; Look for a switch char.
	je      switch
	jmp     parse_done            ; Yea !! were done parsing.

switch:                               ; Switch char found.
	lodsb                         ; Load switch char into AL.
				      

	or      al,20H                ; Convert char to lower case.

	cmp	al,'n'			; blow off n
	jne	check_l
	mov	ds:[si-2],2020h
	jmp	SHORT cmd_loop
check_l:
	cmp	al,'l'			; blow of 'l' option
	jne	check_e
	mov	ds:[si-2],2020h
	jmp	SHORT cmd_loop
check_e:
	cmp	al,'e'			; blow off 'e' option...
	jne	check_r
	mov	ds:[si-2],2020h
	jmp	SHORT cmd_loop
check_r:
	cmp     al,'r'                      ; Force real mode ?
	jne     check_s
	mov	ax, offset no_r_message
	jmp	prt_err

check_s:
	cmp     al,'s'
	jne     check_2
	mov     switch_2,TRUE
	mov     ds:[si-2],2020h             ; Remove the switches by padding.
	jmp     cmd_loop

check_2:
	dec     si                          ; point back to switch char.
	lodsb                               ; grab switch char again.
	cmp     al,'2'
	jne     check_3
	mov     switch_2,TRUE
	mov     ds:[si-2],2020h
	jmp     cmd_loop

check_3:
	cmp     al,'3'
	jne     check_quest
	mov     switch_3,TRUE
	mov     ds:[si-2],2020h
	jmp     cmd_loop
if 0
check_suppress:
	cmp	al,SUPPRESS
	jne	check_quest
	mov	CheckDos,0
	mov	ds:[si-2],2020h
	jmp	cmd_loop
endif
check_quest:
	cmp	al,'?'
	jne	parse_done
	call	test_another_instance
	or	dx,dx			; are we running inside a VM?
	jnz	WontStartWin
	mov	errorcode,4c03h
	call	mem_win386		; check mem for win386.
	jc	TryStdMode
	call	set_win386		; try setting it
	jnc	NoPatchReq		; OK
TryStdMode:
	call	mem_pmode286
	jc	TryForce
	call	set_pmode286
	jnc	PatchReq
TryForce:
	call	set_pmode286	 ; if no carry, will run dosx
	jnc	PatchReq
	call	set_win386	 ; if no carry, will run win386
	jnc	NoPatchReq
WontStartWin:
	mov	di,offset patch_info_message1
	mov	byte ptr [di],'$'
	mov	errorcode,4c05h
	jmp	SHORT NoPatchReq
PatchReq:
	mov	si,offset standard_mode
	mov	di,offset patch_info_message2
	mov	cx,4
	cld
	rep	movsw			; patch
	mov	errorcode,4c02h		; will exec standard mode 
NoPatchReq:
	mov	ax,offset info_message
	jmp	prt_err

;
; Cmd tail parsing is complete, now exec the correct version of windows !
;        
	
parse_done:
	call    test_another_instance	; dx, if != 0 has the message offset
	or	dx,dx
	jz	force_exec
	mov     ah,09h
	int	21h
	cmp	dx, OFFSET msdpmi
	je	SHORT Skip_Common_Message
	lea	dx,CommonMessage
	mov	ah,09h
	int	21h
Skip_Common_Message:
	mov     ax,4c00h
	int     21h

force_exec:
	cmp     win386,TRUE      ; Q:   Was it win286.com ?
	jne     short next_chk   ;   N: Make the next check.
	jmp     short win386_p   ;

next_chk:
	cmp     win286,TRUE
	jne     win_comf
	jmp     short win286_e   ; force win286 (e)ither mode.

win_comf:
	cmp     switch_2,TRUE    ; Q:   /2 for 286 pmode ?
	jne     not_2            ;   N: Not /2, do the next check.

win286_p:
	call    set_pmode286     ; No carry, good run pmode win286.
	jnc     init_ok          ; If no carry we have made the grade.
	jmp     short prt_err    ; Print error message and exit.

	; Was not a /2 switch. Test for /3 switch.
	;
not_2:
	cmp     switch_3,TRUE    ; Q:   /3 for win386 ?
	jne     no_switches      ;   N: Not /3, do the next chech.

win386_p:
	call    set_win386       ;   Y: Go and try to exec win386.
	jc      prt_err          ; Carry set indicates error.
	jmp     short init_ok    ; All set to run logo and exec.

	; If we have made it here. No switches were given.
	;
no_switches:
	call    mem_win386       ; First we test memory_req for win386
	jc      win286_e         ; If carry, no dice for win386.
	call    set_win386       ; If no carry, try to setup for win386 exec.
	jnc     init_ok          ; No carry means we made the grade.

win286_e:
	call    mem_pmode286     ; check memory req for 286 pmode.
	jc	real_no_supp
	call    set_pmode286     ; No carry, good run pmode win286.
	jnc     init_ok          ; If no carry we have made the grade.
	; At this point, there are not enough files.
	mov	ax, offset msg_nofiles
	jmp	short prt_err

real_no_supp:
	; at this point, we try to set_win386 if this succeds
	; we will launch win386. else we will try set_pmode286
	; If that fails too, then we will get out with the bad message
	
	call	set_pmode286	 ; if no carry, try dosx
	jnc	init_ok
	cmp	ax, offset msg_nodosx
	jne	SHORT prt_err	 ; all other errors are same for win386 exec
	call	set_win386	 ; if no carry, try to setup win386 exec.
	jnc	init_ok

prt_err:
	push    ax
	mov     ax, LogoRestore.Sel
	or      ax, LogoRestore.Off
	jz      @F                      ;we haven't copied logo code yet.
	push    ds
	mov     ax, LogoRestore.Sel
	mov     ds,ax
	call    DWORD PTR cs:[LogoRestore]
	pop     ds
@@:     
	pop     ax
	mov     dx,ax            ; load dx with offset of error message.
	mov     ah,9h            ; Dos int 21/09 display string.
	int     21h              ; print string.
	mov     ax,errorcode     ; Dos int 21/4c terminate with return code.
	int     21h              ; return to dos. error code FFh. Bye.

errorcode	dw	4cffh

init_ok:

;
;	Now shrink
;
	call	blowaway		; shrink

;       We need to verify that we have the minimum number of required file
;       handles before we start windows.
;
	mov     ax, DosVersion
	cmp     al,10
	jae     OS2NoCheckHandles
	push    cs
	pop     ds
	push    bx
	cmp	bx,offset szWin386	;enhanced mode
	je	@F
	call    zap_entries
@@:
if      0
	call    check_handles
endif
	push    es
	call    GrowSFTToMax            ;get params for SFT growth.
	pop     es
	pop     bx

OS2NoCheckHandles:

	mov	si, offset logocopy
	cmp	byte ptr [si],0c3h
	pushf
	pop	ax
	mov	byte ptr [si+2],al
;
;       Now, check to see if we want to put up the logo screen.
;       Only draw the logo if the command line is empty

	mov     si,81h
look1:
	lodsb
	cmp     al,' '
	jz      look1
	cmp     al,9
	jz      look1
	cmp     al,0dh            ; are we at the end of the command line?
	jz      continue          ; Yes, do it
	mov     bDo_Logo,FALSE

continue:
;
;       If we are EXECing the 286 dos extender prepend a KRNL286
;       to the command tail. Any parameters given when this exe was
;       started will need to follow the "pkernel". This means we need
;       to move the parameters so that we can insert the "pkernel".
;
;       Note we are going to use this exe's PSP for execing windows.
;       NOTE: BX has offset to exe name

	mov     WhichMode, ENHANCEDMODE
	cmp     bx,offset szWin386
	jz      Init_filleb          ; we are execing win386.                   
if 0
	; as we don't have real mode....
	mov     WhichMode, REALMODE
	cmp     bx,offset szWin286   ; If were not execing dosx we don't
	jnz     init_filleb          ; have to do this.
endif
	mov     WhichMode, STANDARDMODE

IFNDEF ROM
	pushf                        ; save state of direction
	std                          ; set direction flag high to low
	xor     ch,ch                ; setup count.
	mov     cl,byte ptr ds:[80h] ; get length of args
	inc     cx                   ; add one to length.
	mov     si,cx                ; set source index to length.
	add     si,80h               ; make source index point to end of args
	mov     di,si                ; set dest index to where args will
	add     di,pkernellen        ; be placed.
	rep     movsb                ; Move args out to make room for pkernel.
	popf                         ; restore direction;

	mov     si,offset szPKernel  ; Now point src index to pkernel.
	mov     di,81h               ; dest index to PSP tail location.
	mov     cx,pkernellen        ; count = length of pkernel.
	rep     movsb

	mov     di,80h               ; Now, update length of tail in PSP.

	add     byte ptr ds:[di],pkernellen

	; save length of Command line.
	;

	mov     CmdLineLen,pkernellen   ; Save length of cmd line.
ENDIF

;
;       Fill out the execblock structure.
;       

init_filleb:
	mov     ax, ds
	mov     execblock.fcb0.sel,   ax   ; set up exec junk
	mov     execblock.fcb1.sel,   ax
	mov	DCexecblock.fcb0.sel, ax
	mov	DCexecblock.fcb1.sel, ax

	mov     execblock.cmd.sel,    ax
	mov	DCexecblock.cmd.sel, ax
	mov     execblock.fcb0.off,   5ch
	mov     DCexecblock.fcb0.off,   5ch
	mov     execblock.fcb1.off,   6ch
	mov     DCexecblock.fcb1.off,   6ch
	mov     execblock.cmd.off,    80h
	mov     DCexecblock.cmd.off, offset DosParams
	mov     ax, ds:[2Ch]                    ; Environment
	mov     word ptr execblock.env, ax
	mov	word ptr DCexecblock.env, ax	; environ for wec_ex_restart
	mov     word ptr ds:[0feh],'WY'         ; Kernel needs this so he
						; can tell who's his parent.

;
;       display logo screen and return from init code
;
;       on return ax contains length of logo code that needs to be saved!
;       we will copy this code to blowaway: so it will be saved when we
;       shrink our code!
;

;       cmp     bDo_Logo,FALSE              ; Do we put up the logo ?
;       jz      no_logo_code


	push    es
	mov     ax,Video_Bios_Seg           ; First, save num rows displayed
	mov     es,ax                       ; from the video BIOS data area.
	mov     al,byte ptr es:[BIOS_ROWS]
	push    ax                          ; save num rows.
	push    bx
	mov	si, offset logocopy
	test	byte ptr [si+2],40h
	jz	nodiserr
	jmp	Diserr
nodiserr:
	xor     bx,bx                       ; assume no display of logo
	cmp     bDo_Logo,FALSE
	jz      call_Logo
	mov     bx,1                        ;draw logo.
call_Logo:
	call    Logo                        ; Now display the logo. Remember,
					    ; logo returns AX = restore code.
	pop     bx
	pop     dx                          ; get num pows.
	mov     byte ptr es:[BIOS_ROWS],dl  ; Now, restore the video BIOS

	pop     es      
	mov     cx,ax
	jcxz    no_logo_code

	cmp	cx,128
	jbe	logosizeOK
	mov	ax, offset increaselogosize
	jmp	prt_err

logosizeOK:
	;
	;   Copy the restore code from the logo to a safe area and
	;   Fill in [LogoRestore] with a far pointer to the copied
	;   code.
	;

	mov     si,offset LogoSignature
	mov     di,offset LogoCopy
	rep     movsb

	mov     bx,cs
	mov     dx, offset LogoCopy
	mov     cl,4
	shr     dx,cl
	add     bx,dx

	mov     LogoRestore.off, 4+3
	mov     LogoRestore.sel, bx

	jmp     short init_exit

no_logo_code:
	;
	;   There is no code to copy
	;   point [LogoRestore] some where safe!
	;
	mov     bx,cs
	mov     LogoRestore.off, offset aRetF
	mov     LogoRestore.sel, bx

init_exit:

	push    ax                      ;save offset from bloaway to be saved

	mov     ax,cs
	mov     ds,ax
	mov     es,ax

	;; Check if we are going to execute DOSX or kernel. 
	;; In either case, we replace the exename
	;; with dosswap.exe which will exec one of them.

	cld

IFNDEF	ROM

	mov     si, offset exename      ;get exename's offset
	mov     di, offset SavedExeName ;save it.
	call    strcpy                  

ENDIF	;ROM

IFDEF ROM
	call	SetInstallCheckHandler	; also reports ROMTOC in std mode ROM
	cmp	WhichMode, ENHANCEDMODE
	jnz	NotEnhancedMode
ELSE
	cmp     WhichMode, ENHANCEDMODE
	jnz     NotEnhancedMode
	call	SetInstallCheckHandler	;set installation check handler.
ENDIF

	jmp     short No_Dosswap        

NotEnhancedMode:
if 0
	cmp     WhichMode,STANDARDMODE
endif
	mov     dx, offset szWin286
if 0
	jz      Do_Dosswap
	mov     dx,offset szKernel
endif

Do_Dosswap:

;dx = offset of exec file

	call    Init_Dosswap            ;copy dosswap.exe into exename.
	jnc     @F
	jmp     prt_err
@@:
	mov     cs:ExecSwap,1   
IFDEF MINOLDAP
	; save ss 
	lea	si, gresswitchinfo
	mov	cx, SIZE Switch_Info
	lea	di, dgresswitchinfo
	cld
	rep	movsb
ENDIF

No_Dosswap:

	pop     ax
	push    ax

	; before we start windows, move our argv0 into
	; the environment seg so that our child process (dosswap) will have
	; this information in its environment.
	; THIS HAS TO GO TO KRNL ETC.

	call    Mov_Argv0_To_Env
	pop     ax
	cmp     cs:ExecSwap,1           ;are we going to exec dosswap ?
	jnz     init_fin                ;No, get out.

	push    cs
	pop     ds
	mov     bx,GlobalNetHeapSize

	; we have set parameters for alloc_global
	; alloc_global will blow away from ax+blow_before_alloc
	; then make a get memory call.
	; it will pass back in ax
	; ax + blow_before_alloc + GlobalHeapSize - blowaway

	
	jmp     Alloc_Global            ;alloc_global returns to proper place.

	; Do not return to this code.
	
init_fin:

	clc
	ret

init    ENDP

diserr:
	lea	dx,dosil
	mov	ah,09
	int	21h			; error message
loopwaitchar:
	mov	ax,0c07h
	int	21h			; flush keyboard
	cmp	al,0dh			; enter ?
	je	disfatal
	or	al,20h
	cmp	al,63h
	jne	loopwaitchar
	jmp	nodiserr
disfatal:
	mov	ax,4c00h
	int	21h

;****************************************************************************
;
; SetInstallCheckHandler
;
; ASSUMES DS=CS
;
;****************************************************************************

SetInstallCheckHandler proc near

	push    es
	mov     ax,352fh
	int     21h
	mov     word ptr oldint2fHandler, bx
	mov     word ptr oldint2fHandler + 2, es
	pop     es

	mov     ax,252fh
	lea     dx, Int2fEnhancedHook
	int     21h
 
	ret

SetInstallCheckHandler endp

;****************************************************************************
;
; Init_Dosswap
;
; This function will make all the necessary checks required for starting
; dosswap.exe
;
; ENTRY: (dx == offset szKernel) || (dx == offset szWin286)
;        si points to the exename's first char (unqualified
;        DS = CS =ES
;
; Uses:  ALL
; Exit:
;        clc - No error
;        stc - error
;               AX = ERR_NO_EXE => dosswap.exe not found.
;****************************************************************************

Init_Dosswap    PROC NEAR

	mov     ret_addr,dx             ;save the exe file's offset.

;shrink smartdrive, shrink win.com to 64k and then initialize from system.ini.

	call    ShrinkTo64kb            ;shrink to 64 kb.

	call    ShrinkSmartDrv          ;shrink smart drive             

	call    IsNetWorkLoaded         ;sets value for NetBiosLoaded.

	call    Read_From_SysIni        ;read from system.ini

	push    cs
	pop     ds                      ;be safe        

	call    Init_Common_SS          ;init common(to /s /r) switcher entries
	
	mov     bx, offset szDosswap    ;search for dosswap.exe
	call    find_exe                ;
	jc      NO_XE                   ;couldn't find dosswap.exe

	cld
	push    cs
	pop     es
	lea     di,exename
	xor     al,al
	mov     cx,-1
	repne   scasb
	dec     di
	mov	LenExeName,di
	sub	LenExeName,offset exename
	mov     al,'\'
SearchForCmdOff:
	dec     di
	cmp     al,es:[di]
	jnz     SearchForCmdOff
	inc     di
 
	sub     di, offset exename
	mov     CmdOffset, di           ;save it for later fixes.

	call    Init_Switch_Info        ;initialize the switcher structure
	call    Switch_WinPMT           ;switches PROMPT and WINPMT in environ.
	clc
	ret
NO_XE:
	lea     ax,ERR_NO_EXE
	ret

Init_Dosswap    ENDP

;WINOLDAP

;****************************************************************************
; Switch_WinPMT:
;
; This fuction loks in the environment for strings WinPMT and PROMPT
; If it finds both of them, it flips them.
;
; ENTRY: ds=cs
;
;****************************************************************************

Switch_WinPMT proc near

	lea     si,prompt       
	mov     ax,word ptr execblock.env
	mov     es,ax
	xor     di,di
	call    search_string                   ;search for prompt = 
	jc      Switch_WinPMTDone               ;no prompt.
	mov     bx,di
	xor     di,di
	lea     si,winpmt
	call    search_string                   ;search for winpmt = 
	jc      Switch_WinPMTDone               ;no winpmt.
	mov     si,bx                           ;switch es:si and  es:di

; now switch them
	mov     cx,promptlen - 1
@@:
	mov     al,es:[si]
	mov     ah,es:[di]
	xchg    ah,al
	mov     es:[si],al
	mov     es:[di],ah
	inc     si
	inc     di
	loop    @B

Switch_WinPMTDone:

	mov     ax,ds
	mov     es,ax
	ret

Switch_WinPMT endp

;****************************************************************************
;
; Search_string:
;
; Entry: ds:si -> string es:di -> environ
;****************************************************************************

Search_string proc near

	mov     dx,si   
	cld

SSKeep_looking:

	mov     si,dx
	mov     cx,promptlen
	repe    cmpsb                   ;try to match
	jz      match_found

Not_StringEQ:
	dec     di
get_nextstr:
	inc     di
	mov     al,es:[di]
	or      al,al
	jnz     get_nextstr
	
	inc     di
	cmp     byte ptr es:[di],0
	jne     SSKeep_looking
	jmp     short match_not_found

match_found:
	mov     al,es:[di]
	cmp     al,'='          
	jne     Not_StringEQ            ;somebody had variable string@#$
	sub     di,promptlen
	clc
	jmp     short searchstringend
	
match_not_found:

	stc

searchstringend:

	ret

search_string endp
;WINOLDAP
;****************************************************************************
; Init_Switch_Info
;
; This function will initialize the switch info structure.
;
; ENTRY: dx points to either szKernel or szWin386
;
; EXIT: 
;       Carry clear - success, also
;       The first entry of the switch_info structure is the kernel.exe or
;       dosx.exe
;
;       Carry set - failure.
;
;****************************************************************************   

Init_Switch_Info proc near
	
	call    Switcher_Hook           ;establish the switcher hook
	
	push    cs
	pop     ds                      ;ds -> cs.
	lea     di,gresswitchinfo       ;ds:di -> switcher info.

	call    _INIT_PROGRAM_LIST      ;initializes gresswitchinfo.

	call    Init_286                ;Yes, add dosx.exe krnl286.exe to P_L.
	ret
Init_Switch_Info endp

IF 0

;****************************************************************************
;
; Init_86
;
; This function adds krnl.exe to the Program_List.
; Most probably, krnl.exe's defaults are same as DOS shell's.
; We add the Flag DONTSHOW to that of Dos shell.
;
; ENTRY: ds:di point to gresswitchinfo
;
; EXIT: None
;
;****************************************************************************


Init_86 PROC    NEAR

	push    cs
	pop     es                              ;es -> cs

; get free entry, rely on the fact that the free entry is going to be 
; the entry used by _ADD_PROGRAM_TO_LIST.

	call    _GET_FREE_ENTRY                 ;al = free entry

; add kernel.exe (SavedExeName) to the list.

	push    bx
	push    dx
	lea     bp,SavedExeName
	call    _ADD_PROGRAM_TO_LIST            ;add SavedExeName to the list
	pop     dx
	pop     bx

	call    DoGet_Ith_Program_Entry         ;get this entry

	mov     [si].Program_Flags,F_SHELL      ;set this as shell
	or      [si].Program_Flags,F_NOTITLE
	or      [si].Program_Flags,F_WINDOWS_TASK
	or      [si].Program_Flags,F_GRAPHICS
	or      [si].Program_Flags,F_NO_PAUSE
	or      [si].Program_Flags,F_NOSAVESCREEN

	mov     [si].Conv_Req,MEM_CONV_REAL_KB - 30 ;set conventional memory req.
	mov     [si].XMS_Req,0                  ;set XMS required
	mov     [si].XMS_Want,0                 ;set XMS desired(Might change)
	mov     [si].Window_Handle,-1
	call    cpu_type
	cmp     ax,386h
	jnz     @F
	mov     [di].M_CPU_Type,WF_CPU386
	jz      Init_86_Over
@@:
	cmp     ax,286h
	jnz     @F
	mov     [di].M_CPU_TYPE,WF_CPU286
	jz      Init_86_Over
@@:
	mov     [di].M_CPU_TYPE,0

Init_86_Over:   
	clc
	ret

Init_86 ENDP

ENDIF

;****************************************************************************
;
; Init_286
;
; This function adds dosx.exe to the list of programs to be executed
; It also adds the parameter krnl.exe and other required parameters 
; to the global parameters
;
; ENTRY: ds:di points to gresswitchinfo
;
; EXIT: NONE
;
;****************************************************************************

Init_286        PROC    NEAR

	push    cs
	pop     es                              ;get es = cs.

; get free entry, this will be the one added later.

	call    _GET_FREE_ENTRY                 

; add the entry corresponding to dosx

	push    bx
	push    dx
	lea     bp,SavedExeName
	call    _ADD_PROGRAM_TO_LIST            ;add SavedExeName
	pop     dx
	pop     bx

	call    DoGet_Ith_Program_Entry         ;get this entry 

	mov     [si].Program_Flags,F_SHELL      ;set this as shell
	or      [si].Program_Flags,F_NOTITLE
	or      [si].Program_Flags,F_WINDOWS_TASK
	or      [si].Program_Flags,F_GRAPHICS
	or      [si].Program_Flags,F_NO_PAUSE
	or      [si].Program_Flags,F_NOSAVESCREEN

	mov     [si].Window_Handle,-1           ;Doesn't have a Windows handle.
	mov     [si].Conv_Req,0		        ;set conventional memory req.
	mov     [si].XMS_Req,0ffffh             ;set XMS required
	mov     [si].XMS_Want,0ffffh            ;set XMS desired(Might change)

	call    cpu_type
	cmp     ax,386h
	jnz     @F
	mov     [di].M_CPU_Type,WF_CPU386
	jz      Init_286_Over
@@:
	cmp     ax,286h
	jnz     @F
	mov     [di].M_CPU_TYPE,WF_CPU286
	jz      Init_286_Over
@@:
	mov     [di].M_CPU_TYPE,0

Init_286_Over:  

	clc
	ret     

Init_286        ENDP

filesize                dw      0
;----------------------------------------------------------------------------
;
; Init_Common_SS
;
; initializes common switcher structure.
;
; We have already read system.ini
; Initialize Swap_Path1, Swap_Path2, Min_Path1, Min_Path2
; GlobalHeapSize in the switcher entry struct.
; Copy parameters also. 
;
;----------------------------------------------------------------------------

Init_Common_SS  proc near
	cmp     filesize,0                      ;has this been found out ?
	jnz     sftsizeknown
	call    GetFileSize
	cmp     ax,-1
	jnz     @F
	mov     ax,03bh                         ;default
@@:
	mov     filesize, ax

sftsizeknown:

	push    ds
	pop     es                              ;es = ds

;copy swap path 1. For this, we determine if swap path has been found in
;system.ini. If it is then we copy it. Else we copy fpArgv0 and then
;temp. This will be performed by FindSwapPath.

	mov     ax,0
	call    FindSwapPath                    ;find first swap path
	mov     ax,1
	call    FindSwapPath                    ;find the alternate swap path

;if SwapPath1 and SwapPath2 are same then we set SwapPath2 to 
;current directory of the first fixed drive.

	lea     si,gresswitchinfo.Swap_Path1
	lea     di,gresswitchinfo.Swap_Path2
	xor     bl,bl                           ;es:di is terminated by null.
	call    strcmpi
	jnz     SwapPathsDiff
	call    GetTempDrive                    ;gets first fixed/remove disk.
	lea     si,gresswitchinfo.Swap_Path2
	mov     dl,ffdisk
	or      dl,dl
	jnz     @F
	mov     dl,frdisk                       ;no fixed disk, use removable.
@@:
	mov     [si],dl                         ;save it.
	sub     dl,'A' - 1                      ;base for next call is 1.
	inc     si
	mov     ax,'\:'
	mov     [si],ax
	add     si,2
	push    si
	mov     ah,47h
	int     21h
	pop     si
	lodsb
	or      al,al   
	jz      SwapPathsDiff                   ;\ terminated.
@@:
	lodsb
	or      al,al
	jnz     @b                              ;search for 0.
	dec     si
	mov     ax,'\'
	mov     [si],ax
		
SwapPathsDiff:

;initialize GlobalHeapSize
;We have to convert HeapSizekb to paragraphs.
;we want less than ffff paragraphs.

	mov     ax,HeapSizekb
	cmp     ax, 64                          ;we don't want to alloc > 64k
	jbe     @F
	lea     ax, HeapSizeTooLarge            ;error message
	jmp     prt_err                 
@@:
	mov     bl,64
	mul     bl              
	lea     di,gresSwitchInfo
	mov     [di].GlobalHeapSize,ax          ;we ignore the carry if any 
	mov     [di].Num_Wpgms,0
	mov     GlobalNetHeapSize,ax

;initialize Min_Path1, Min_Path2        
	
	mov     ax,MinUserSp1
	mov     [di].Min_Path1,ax
	mov     ax,MinUserSp2
	mov     [di].Min_Path2,ax

	mov     word ptr [di][0].XMSSaveSize,0
	mov     word ptr [di][2].XMSSaveSize,0

	lea     di,gresswitchinfo
;we will always look at netbios request under windows. If any async
;requests go by and somebody prevents a switch, we will go back to
;windows and ask the user if netheapsize should be increased.

	mov     [di].Global_Flags,0
;;      cmp     NetAsyncSwitch,0
;;      jz      @F
;;      or      [di].Global_Flags,GF_NET_ASYNC_SWITCH_OK
;;@@:
	mov     word ptr [di].Signature, '30'
	mov     word ptr [di][2].Signature, '01'

	call	in_virtual_mode			;
	jz	copy_params
	or	[di].Global_Flags,GF_EMM386	;emm386 is present.
copy_params:

	mov     si,80h
	push    ds
	pop     es
	lea     di,[di].Parameters              ;Now copy parameters
	xor     ch,ch                           ;get rid of ch
	mov     cl,byte ptr ds:[si]             ;count
	inc     cx                              ;for the count itself.
	inc     cx                              ;for 0d
	cld
	rep     movsb
IFNDEF MINOLDAP
;for making sure that dosswap.exe cannot be run from dosswap.exe

	mov     word ptr ds:[80h],2002h         
	mov     word ptr ds:[82h],0d08h
ENDIF
	ret             

Init_Common_SS endp

;****************************************************************************
;
; set_pmode286
;
; This function will make all the necessary checks required for starting
; pmode win286.
;
; ENTRY: None.
;
; EXIT:
;
; GLOBALS:
;
;**************************************************************************** 

set_pmode286    PROC NEAR

	call    cpu_type           ; Make sure were on a 286 or 386 box !
	cmp     ax,286h            
	jb      err_286_m          ; If not a 386 or 286 box no go.
	call    himem_test         ; Check for correct himem install.
	jc	pmode_done	   ; If carry set. Failure.
IFDEF ROM
	call	ROM_test	   ; Really a ROM out there?
	jc	pmode_done
ENDIF
	mov     bx,offset szWin286 ; return pointer to win286 exe.
IFNDEF ROM
	call    find_exe           ; Qualify the filename pointed to by BX.
	jnc     pmode_done         ; No carry ? if yes all is good.
	mov     ax,offset msg_nodosx
ENDIF
	jmp     short pmode_done

err_286_m:
	stc
	mov     ax,offset Msg_Need286or386

pmode_done:
	ret

set_pmode286    ENDP

;****************************************************************************
;
; set_win386
;
; This function will make all the necessary checks required for starting
; win386.
;
; ENTRY: None.
;
; EXIT:
;
; GLOBALS:
;
;**************************************************************************** 

set_win386    PROC NEAR

	call    cpu_type           ; Make sure were on a 286 or 386 box !
	cmp     ax,386h
	jne     err_386_m          ; If not a 386 or 286 box no go.
	call    himem_test         ; Check for correct himem install.
	jc      w386_done          ; If carry set, failure.
	mov     bx,offset szWin386 ; return pointer to win386 exe.
	call    find_exe           ; Qualify the filename pointed to by BX.
	jnc     w386_done
	mov     ax, offset msg_nowin386
	jmp     short w386_done

err_386_m:
	stc
	mov     ax,offset Msg_Need386

w386_done:
	ret

set_win386    ENDP

IF 0

;****************************************************************************
;
; set_real
;
; This function will make all the necessary checks required for starting
; real mode windows.
;
; ENTRY: None.
;
; EXIT:
;       AX      points to error message if carry set
;       BX      points to 
;
; GLOBALS:
;
;**************************************************************************** 

set_real    PROC NEAR

	clc
	mov     ax,es:[2]           ; Grab PSP:02h End Allocation seg.
	mov     bx,cs               ; Our SEG is CS.
	sub     ax,bx               ; The difference in these is memory
				    ; allocated to me. (in paragraphs).
	cmp     ax,MEM_CONV_REAL    ; do we have enough conv mem?
	jb      real_mem_failed

	mov     bx,offset szKernel  ; return pointer to win286 exe.
	call    find_exe            ; Qualify the filename pointed to by BX.
	jnc     real_done
	mov     ax,offset msg_nokernel
	stc                         ; failure
	jmp     real_done

real_mem_failed:
	stc                         ; failure, set carry
	mov     ax,offset msg_lowmem

real_done:        
	ret

set_real    ENDP

ENDIF	;ROM

;---------------------------------------------------------------------------
;  check_real
;
;  check for enought conventional memory
;
;  entry:
;       ES points to our PSP
;
;  returns:
;       carry set on error (not enought memory)
;               AX      points to error message if carry set
;       carry clear on success
;
;---------------------------------------------------------------------------

check_real    PROC NEAR

	clc
	mov     ax,es:[2]           ; Grab PSP:02h End Allocation seg.
	mov     bx,cs               ; Our SEG is CS.
	sub     ax,bx               ; The difference in these is memory
				    ; allocated to me. (in paragraphs).
	cmp     ax,MEM_CONV         ; do we have enough conv mem?
	jb      check_failed
	jmp     check_done

check_failed:
	stc                         ; failure, set carry
	mov     ax,offset msg_lowmem

check_done:        
	ret

check_real    ENDP


;***************************************************************************
;
; himem_test
;
; This function will make sure the correct version of himem is installed to
; support windows 3.0. If himem is not present or the version number is
; not correct this function will return an appropiate error message.
;
; XMS call returns  ax = XMS version HIBYTE major ver, LOBYTE minor ver
;                   bx = DEBUG minor version
;
; ENTRY: None
;
; EXIT:  Returns a pointer to an appropiate error message in AX.
;
;***************************************************************************

himem_test    PROC NEAR

       push    bx
       mov     ah,0
       call    XmsCall
       jc      no_himem
       or      ax,ax
       jz      no_himem
       cmp     ah,02
       jb      wrong_ver
       ja      himem_ok
       cmp     bx,MS_HIMEM_VER
       jb      wrong_ver

himem_ok:       
       clc
       jmp     short himem_done

no_himem:
       mov     ah,88h                    ; func, get extended mem amount.
       int     15h                       ; call bios.
       or      ax,ax                     ; Is there any extended memory ?
       jnz     ext_mem_fnd
       mov     ax,offset Msg_Need286or386
       stc
       jmp     short himem_done

ext_mem_fnd:
       mov     ax,offset msg_no_himem
       stc
       jmp     short himem_done

wrong_ver:
       mov     ax,offset msg_wrong_himem
       stc

himem_done:
       pop     bx
       ret

himem_test    ENDP

IFDEF ROM

;***************************************************************************
;
; ROM_test
;
; Verify that ROM Windows exists on this machine at the expected location.
;
;***************************************************************************

ROMTOC_SIG	db	'ROMWINTOC',0
lenROMTOC_SIG	equ	$-ROMTOC_SIG

ROM_test	proc	near

	push	es
	push	cx
	push	si
	push	di

	cld
	mov	di,szID
	mov	ax,parROMTOC
	mov	es,ax
	mov	si,offset ROMTOC_SIG
	mov	cx,lenROMTOC_SIG
	repe cmpsb

	pop	di
	pop	si
	pop	cx
	pop	es
	jne	no_ROM_found

	clc
	ret

no_ROM_found:
	mov	ax,offset msg_no_ROM
	stc
	ret

ROM_test	endp

ENDIF	;ROM

;***************************************************************************
;
; mem_pmode286
;
; This function will check to see that there is enough extended memory to
; support windows 3.0 286 protect mode.
;
; ENTRY: DS == CS
;
; EXIT:
;
;***************************************************************************

mem_pmode286    PROC NEAR

       mov	Bambi,0		; don't shrink it.
       call	DoBambiStuff	; get in DX XMS, cx = HMA
       jc	no_go_286	; no himem

       add     dx,cx            ; Sum possible HMA with available XMS.
       cmp     dx,W286PMODE_MIN ; is it enough ?
       jae     XMS_ok

       mov     Bambi,1		; shrink it
       call    DoBambiStuff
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
       ; memory for running win386, one last determination we need to make
       ; is weather or not we have LIM driver in the system and if we do,
       ; will he allow 286pmode to disable him.
       ;
XMS_ok:
       call    pmode_emm_present
       jc      chk_friendly
       jmp     w286p_ok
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
       
       call    Check_For_EMM_Handles
       jnc     w286p_ok         ; If carry clear, were golden to run 386p.
				; If carry set, no go for 386p mode.
no_go_286:
       stc

w286p_ok:
       ret

mem_pmode286    ENDP

;***************************************************************************
;
; ShrinkBambi
; Bambi shrinks itself on win386 startup...
;
;***************************************************************************
shrinkbambi proc near
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	push	ds
	pushf

	mov	ax,1605h		; win386 startup
	xor	bx,bx
	mov	si,bx
	mov	es,bx
	mov	ds,bx
	mov	di,030ah		; 3.1
	mov	cx,bx
	mov	dx,bx
	int	2fh

	popf
	pop	ds
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret

shrinkbambi endp

;*****************************************************************************
;
; GrowBambi:
; bambi grows itself on win386 exit
;*****************************************************************************
growbambi proc near

	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	push	ds
	pushf

	mov	ax,1606h		; win386 exit
	xor	dx,dx
	int	2fh

	popf
	pop	ds
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret

growbambi endp

;***************************************************************************
;
; mem_win386
;
; This function will check to see that there is enough extended memory to
; support windows 3.0 386 protect mode.
;
; ENTRY: DS == CS
;
; EXIT:
;
;***************************************************************************

mem_win386    PROC NEAR

       mov	Bambi,0		; don't shrink it.
       call	DoBambiStuff	; get in DX XMS, cx = HMA
       jc	no_go_386	; no himem

       add     dx,cx            ; Sum possible HMA with available XMS.
       cmp     dx,W386_MIN      ; is it enough ?
       jae     XMS_ok2

       mov     Bambi,1		; shrink it
       call    DoBambiStuff
       add     dx,cx            ; Sum possible HMA with available XMS.
       cmp     dx,W386_MIN      ; is it enough ?
       jae     XMS_ok2

       call    mem_from_SD      ; can we get ext mem from smartdrv ?
       jc      no_go_386
       add     ax,dx            ; Otherwise add up available (AX + DX)
       cmp     ax,W386_MIN      ; is it enough ?
       jb      no_go_386
       ;
       ; Here we have found that we seem to have the required amount of XMS
       ; memory for running win386, one last determination we need to make
       ; is weather or not we have an EMM in the system and if we do, will
       ; it allow win386 to take over management of its EMM services
       ; including it's existing EM pages.
       ;
XMS_ok2:
       call    emm_present
       jnc     chk_friendly2
       clc
       jmp     w386_ok
       ;
       ; Here, we have found an EMM driver. Now lets see if its our friend
       ; or foe.
       ;
chk_friendly2:

       call    friendly_emm_guy ; See if EMM driver allows handle import.
       jnc     w386_ok          ; If carry clear, were golden to run 386p.
				; If carry set, no go for 386p mode.

no_go_386:
       stc

w386_ok:
       ret

mem_win386    ENDP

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

	push  bx                       ; Save BX
	push  cs
	pop   ds
	mov   dx,offset EMM_Name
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
	mov   dx,offset EMMIoctlBuf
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
	pop   bx
	ret

friendly_emm_guy   ENDP

Bambi	db	0

DoBambiStuff proc near

       clc
       mov     ah,1             ; XMS call, Request HMA.
       mov     dx,0ffffh        ; Ask for entire HMA.
       call    XmsCall          ; call driver.
       jc      no_go_DBS        ; Carry set indicated no Himem.

       cmp     Bambi,0		; shrink it ?
       jz      SkipShrinkBambi
       call    ShrinkBambi
SkipShrinkBambi:
       or      ax,ax            ; AX = 1 if we got the HMA.
       jz      HMA_Error
       ;
       ; Here, we have the HMA, release it and add 64k EXT Memory available.
       ;
       mov     ah,2             ; XMS release HMA
       call    XmsCall     
       mov     cx,64            ; We have 64 kb available.
       jmp     short Look_More  ; Now, keep looking for memory.

HMA_Error:
       xor     cx,cx            ; CX = 0, because no HMA for us.

Look_More:
       mov     ah,08h           ; Get XMS Memory Free
       call    XmsCall          ; call XMS driver, Total memory in DX
       cmp     Bambi,0
       jz      SkipGrowBambi
       call    GrowBambi
SkipGrowBambi:
       clc

No_Go_DBS:
	ret
DoBambiStuff endp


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
	push  bx

	call  cpu_type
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
	pop   bx
	pop   dx
	ret

pmode_emm_present      ENDP

; in_virtual_mode
; uses: ax,flags
; entry: none
; exit: Z = not in virtual mode, NZ = in virtual mode

in_virtual_mode proc near
	call	cpu_type
	cmp	ax,386h
	mov	ax,0			; do not XOR
	jne	not_virtual
.386P
	smsw	ax
.8086
not_virtual:
	test	ax,1	
	ret
in_virtual_mode endp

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

if 0

;****************************************************************************
;
; BOOL check_handles(void);
;
; Function will check the number of file handles avaiable. If this number is
; less than some predefined number we will return carry set to indicate an
; insufficent number of handles are available for starting windows.
;
; ENTRY: None.
;
; EXIT: Carry set = insufficent handles available. Carry clear = all is well
;
;****************************************************************************

check_handles    PROC NEAR

       push  bx                  ; save BX.
       push  es
       push  ds
       push  cx
       clc
       cld

       lds   si,cs:[34h]                ; Get handle storage ptr from PSP DS:SI
       mov   Old_PSP_hptr.off,si        ; Save offset.
       mov   Old_PSP_hptr.sel,ds        ; Save selector.
       mov   ax,cs:[32h]
       mov   Old_PSP_hcnt,ax            ; Save old handle count.
       mov   di,offset new_psp          ; Load pointer to new_psp ES:DI
       mov   word ptr cs:[32h],MIN_FH+5 ; Update PSP handle count.
       mov   cs:[36h],es                ; Update PSP handle pointer selector.
       mov   cs:[34h],di                ; Update PSP handle pointer offset.
       mov   cx,5                       ; Move 5 pointers to new table.
       rep   movsb                      ; Do the move.
       ;
       ; Ok, now that we've taken care of the PSP patching, lets get on
       ; with the actual file handle check.
       ;

       mov   di,offset fhandles  ; DI --> points to area for handle storge.
       mov   ax,ds               ; Assure ES = DS for future stosw
       mov   es,ax
       mov   cx,MIN_FH           ; Load CX with min file handles number
       ;
       ; First, open com1
       ;
       mov   ax,3d00h            ; Function 3dh open file.
       mov   dx,offset com1      ; CS = DS = ES so this be ok.
       int   21h
       jc    dup_error
       dec   cx                  ; decrement count.
       mov   bx,ax               ; place handle in bx for DUP call.
       stosw                     ; Save handle so we can close it later.
       ;
       ; Now, keep on a dup'in till we either reach the min or run out.
       ;
next_handle:

       mov   ax,3d00h            ; function 45h DUP handle.
       mov   dx,offset com1
       int   21h
       jc    dup_error
       stosw                     ; Save handle away.
       loop  next_handle         ; keep duping.

       mov   si,offset fhandles  ; SI --> points to list of file handles.
       mov   cx,MIN_FH           ; Load CX with min file handles number
       call  close_handles       ; close all those handles !
       jc    handle_error        ; carry set indicates some problems.
       clc                       ; make sure no carry.
       jmp   short handles_ok    ; If were here, life is wonderful !

dup_error:                       ; uhoh, need to close handles we duped.
       mov   ax,MIN_FH
       sub   ax,cx               ; number of handles to close.
       mov   cx,ax
       jcxz  handle_error
       mov   si,offset fhandles
       call  close_handles

handle_error:
       mov     ax,offset msg_low_handles
       stc

handles_ok:
       pushf
       ;
       ; Ok, lastly we need to return the PSP to it's former self.
       ;
       mov   si,offset new_psp
       les   di,Old_PSP_hptr
       mov   cs:[36h],es
       mov   cs:[34h],di
       mov   cx,Old_PSP_hcnt
       mov   cs:[32h],cx
       mov   cx,5
       rep   movsb
       popf
       pop   cx
       pop   ds
       pop   es
       pop   bx

       ret

check_handles    ENDP 

;
; This proc is called only from check_handles. It assumes the following
; on call: CX is loaded close count, es:si points to handle list. If carry
; set upon return from call to this func, problms occured.
;

close_handles  PROC NEAR

next_close:
       lodsw                     ; get handle that needs closing
       mov   bx,ax               ; handle in bx for close func
       mov   ah,3eh              ; func close file.
       int   21h
       jc    close_error
       loop  next_close          ; keep closing till we run out.

close_error:
       ret

close_handles  ENDP

endif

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

	mov  dx,offset SMRTDRVName        ; DS:DX pointer to smartdrv name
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
	mov  dx,offset SMRTDRVInfo        ; Now, make call to get SD info.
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

	mov  dx,offset EMM_Name           ; DS:DX pointer to emm driver name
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

;****************************************************************************
;
;   find_exe
;
;   find a exe to run
;
;   Will first look in argv[0]/system, then in argv[0]
;
;       bx  is pointer to exe name
;       es,ds,cs = PSP
;
;   returns CARRY flag set ==> error, else exename contains fullpathname
;
;
;****************************************************************************

find_exe PROC NEAR

	push    bx           ; Save BX

;   First, try to find the exe in our argv0

	add     bx,systemlen
	call    try_exe
	jnc     fe_ok

;   Next, try to find the exe in argv0\system.

	sub     bx,systemlen
	call    try_exe
	jnc     fe_ok

;   Next, try looking in the current working directory.

	add     bx,systemlen
	call    look_CWD
	jnc     fe_ok

;   If exe path still not qualified we need to look through the path
;   for the desired exe name.

        call    look_path
	jc	fe_system
	call	parsefilename
	clc
        jnc     fe_ok

fe_system:

;   Lastly, if exe path is still not qualified we need to look through
;   the path\system subdirectory for the desired exe name.

	sub     bx,systemlen
	call    look_path
	jc	fe_ok
	call	parsefilename
	clc
fe_ok:
	pop     bx
	ret
find_exe ENDP

DRIVESPECIFIED		equ	1
ROOTSPECIFIED		equ	2

;*******************************************************************
; parsefilename
;
; DESCRIPTION:	looks in exename. If no drive is specified, gets the
;		current drive and fixes that. If any .\ is present
;		then it will expand it to current directory.
;*******************************************************************
parsefilename	proc	near
	
	cld

	mov	ax,cs
	mov	ds,ax
	mov	es,ax			;es,ds=cs
	lea	si,exename
	xor	bl,bl
	cmp	byte ptr [si][1],':'
	jnz	SpDrive
	or	bl,DRIVESPECIFIED
	add	si,2
SpDrive:
	cmp	byte ptr [si],'\'
	jnz	SpCasesFound		;we have to find current dir
	or	bl,ROOTSPECIFIED
SpCasesFound:
	lea	si,exename
	lea	di,tempexe
	test	bl,DRIVESPECIFIED
	jz	FindDrvAndCp
	movsw				;copy drive letter and the ':'
	jmp	short chk4defdir
FindDrvAndCp:	
	mov	ah,19h
	int	21h
	mov	ah,':'
	stosw				;copy Drive letter and the ':'
chk4defdir:
	test	bl,ROOTSPECIFIED
	jnz	pfn_copy		;yes
	mov	dl,tempexe		;get  the drive letter
	sub	dl,'A' - 1
	mov	ah,47h
	mov	byte ptr [di],'\'	;add a slash
	inc	di
	xchg	si,di
	int	21h
	xchg	si,di			;get back
	cmp	byte ptr es:[di],0	;root...
	jz	defroot
	mov	cx,-1
	xor	al,al
	repne	scasb			;reach end of the directory
	mov	byte ptr es:[di][-1],'\'
defroot:
	cmp	byte ptr [si],'.'	;either .\filename or filename.
	jnz	pfn_copy
	add	si,2
pfn_copy:
	lodsb
	stosb
	or	al,al
	jnz	pfn_copy		;copy exename => tempexe.
	lea	si,tempexe
	lea	di,exename
	xor	cx,cx
pfn_revcopy:
	lodsb
	stosb
	inc	cx
	or	al,al
	jnz	pfn_revcopy
	dec	cx			; for zero...
	mov	LenExeName,cx
	ret
parsefilename	endp

;****************************************************************************
;
;   try_exe
;
;   build fully qualifed path name
;
;       bx  is pointer to exe name
;       es,ds,cs = PSP
;
;   returns CARRY flag set ==> error, else exename contains fullpathname
;
;   USES:
;       ax,dx
;****************************************************************************

try_exe PROC NEAR
	;
	; Find our argv[0] in the environment segment
	;
	push    di                      ; save registers.
	push    si
	push    ds
	mov     ax,fpArgv0.sel          ; we need pointer to argv[0].
	mov     ds,ax                   ; load up ds little buckaroo.
	assume ds:nothing
	mov     si,fpArgv0.off          ; load up the offset to argv[0].
	;
	; copy argv[0] to exename, remember end of path in dx
	;
	mov     di,offset exename
	mov     dx,di
find_end:
	lodsb                           ; load  al, from ds:si
	stosb                           ; store al,   to es:di
	cmp     al,'\'                  ; Look for path seperator in argv[0].
	jz      slash
	cmp     al,'/'
	jnz     notslash
slash:
	mov     dx,di                   ; Only of we find a slash will we
notslash:                               ; append the directory to the .exe
	or      al, al                  ; were going to try to exec.
	jnz     find_end

	pop     ds
	assume  ds:_TEXT
	;
	; copy exe name in bx to end of exename in dx
	;
	mov     di, dx          ; end of path name
	mov     si, bx          ; string to copy
copy:
	lodsb
	stosb
	or      al, al
	jnz     copy

	call    existance_test
	pop     si
	pop     di
	ret

try_exe ENDP

;****************************************************************************
;
; look_CWD - Procedure will check to see if the exe name pointer to by BX
;            is in the CWD.
;
; ENTRY: No formal Prameters, BX will however point to the exename string.
;
; EXIT:  No formal return value, carry flag set indicates exe was found in
;        CWD, carry flag clear indicates exe not in CWD.
;
; Uses:
;       ax,dx
;****************************************************************************

look_CWD   PROC   NEAR

	push    di                   ; Preserve DI, SI
	push    si

	mov     ah,19h               ; Get current disk.
	int     21h                  ; Call DOS.
	mov     dl,al                ; Current Drive in dl for GetCWD call.
	inc     dl                   ; convert A=0 to A=1 for GetCWD call.
	add     al,'A'               ; Convert pyysical to logical drv spec.
	push    ds                   ; Ensure ES = DS
	pop     es
	lea     di,exename           ; Grab pointer to exename buffer.
	stosb                        ; strcpy drive spec into exename.
	mov     al,':'
	stosb                        ; strcpy colin into exename.
	mov     al,'\'
	stosb                        ; strcpy backslash into exename.
	lea     si,CWDbuffer         ; Address of buffet to hold CWD.
	mov     ah,47h               ; Func int21/47h
	int     21h                  ; Call DOS.
	jc      pre_error            ; Carry set, error !

Next_CWD_char:
	lodsb                        ; strcpy CWD to exename.
	stosb
	or      al,al                ; While not end of CWD.
	jnz     Next_CWD_char
	dec     di

	cmp     byte ptr [di-1],'\'  ; Do we need to cat a '\' ?
	je      None_needed
	mov     al,'\'               ; cat on a path seperator.
	stosb

None_needed:
	mov     si, bx               ; string to copy (exename)

Next_exe_char:
	lodsb                        ; strcat exename to CWD.
	stosb
	or      al,al    
	jnz     Next_exe_char

	call    existance_test       ; Now, see if exename is in CWD.

pre_error:
	pop     si                   ; Restore and return.
	pop     di
	ret

look_CWD ENDP

;****************************************************************************
;
; NumField - Procedure will parse a numeric field from the command tail.
;            The signed numeric value will be returned in BX.
;
; ENTRY: DS:SI  Points to numeric string. String may be preceded by + or -.
;           CX  Length of commanf tail.
;
; EXIT:   BX    Signed short BCD integer containing numeric value converted
;               to an INT.
;
;****************************************************************************

NumField   PROC   NEAR

	push    dx
	xor     bx, bx
	xor     ah, ah
	dec     cx
	jz      GotNum
	lodsb
	cmp     al,'+'               ; Let them say /l[+-]nnnn
	je      NextDigit
	cmp     al,'-'
	jne     TestDigit            ; Must be [0-9]
	mov     sign, 1              ; Indicate negitive number.

NextDigit:
	mov     byte ptr [si-1],' '  ; Obliterate the sign char if found.
	dec     cx
	jz      GotNum
	lodsb
TestDigit:
	sub     al, '0'              ; Is the digit 0 - 9 ?
	jb      GotNum               ; Not 0-9, done
	cmp     al, '9'
	ja      GotNum               ; Not 0-9, done
	shl     bx, 1                ; Multiply BX * 2 ( bx = bx * 2 )
	mov     dx, bx               ; dx = bx * 2
	shl     bx, 1                ; Multiply BX * 2 ( bx = bx * 4 )
	shl     bx, 1                ; Multiply BX * 2 ( bx = bx * 8 )
	add     bx, dx               ; Add (BX * 8)+(BX * 2) ie bx = bx * 10
	add     bx, ax               ; Now, add the next digit.
	jmp     short NextDigit      ; Now go parse for the next digit.
GotNum:
	dec     si
	inc     cx
	cmp     sign, 0
	je      RetNum
	neg     bx
RetNum:
	pop     dx
	ret

NumField    ENDP

;***************************************************************************
;
;   Test for file existance
;   
;   ENTRY: fully qualified path is expected to live at the exename buffer.
;
;   EXIT:  returns carry set if file does not exist at path.
;
;   Uses:
;          dx,ax,bx
;***************************************************************************

existance_test PROC NEAR

	mov     dx,offset exename
	mov     ax,3D00h        ; Use OPEN for reading
	int     21h
	jc      nofile          ; File not there
	mov     bx,ax
	mov     ax,3E00h        ; Close the handle
	int     21h
nofile:
	ret

existance_test ENDP

;***************************************************************************
;
; look_path(void)
;
; Procedure will search path for filename pointed to by BX. If the search
; is successful carry flag will be clear and the buffer at offset 'exename'
; will be filled with a fully qualified filename ready to be execed. If
; carry is set, the path search was unsuccessful and the buffer contents
; will be undefined.
;
; ENTRY: BX = offset of exename buffer
;
; EXIT: Carry set if failure, no carry if success.
;
; Uses:
;       dx,es,si,di,cx,ax,bx
;***************************************************************************

look_path PROC NEAR

	push    ds
	mov     dx,ds                   
	mov     es,dx                   ; Make sure es points to ds.
	mov     ds, ds:[2Ch]            ; Get environment seg.
	assume  ds:nothing
	assume  es:_TEXT
	xor     si,si                   ; Index 0 into environment seg.
	cld                             ; compare upward ( inc di,di ).

envline1:
	mov     di, offset path         ; pointer to path string.
	mov     cx, pathlen             ; load up string length.
	repe    cmpsb                   ; while strings match
	jz      path_found              ; if cx = 0, we've found the path.

end_string:
	lodsb
	or      al,al                   ; each environment string is single
	jnz     end_string              ; null terminated.
	
	cmp     byte ptr ds:[si],0      ; the end of the environment block.
	jne     envline1                ; if not, keep looking for path.

	jmp short no_success            ; If we make it here, no success !

path_found:

; Excellent ! we have found the path statement in the environment block.
; DS:SI will point to the first char following PATH.

	lodsb                           ; Grab a byte from DS:SI
	cmp     al,'='                  ; is it the equal sign ?
	jne     path_found              ; Nope, keep looking.

look_next_seg:

	mov     di,offset exename       ; load up a destination for
	mov     dx,di                   ; the fully quallified filename.

find_next_seg:
	lodsb                           ; load a byte from the path. ds:si
	stosb                           ; store a byte into exename. es:di
	cmp     al,0                    ; End of string ?
	je      last_try                ; If yes, no success.
	cmp     al,';'                  ; Look for path seperator.
	jnz     find_next_seg           ; keep looking for ";"

last_try:
	mov     fpEnvironment.sel,ds    ; Save environment path segment.
	mov     fpEnvironment.off,si    ; Save offset into path
	
	dec     di                      ; point dest to ';'
	dec     di                      ; point dest to char before ';'
	cmp     byte ptr es:[di],'\'    ; do we have the needed path sep ?
	jz      cat_execname            ; Yes, ready to cat exec filename.
	inc     di                      ; point destination at ';'
	mov     byte ptr es:[di],'\'    ; No, slap a path sep char in.

cat_execname:
	inc     di                      ; point to char after '\'
	push    es                      ; reset ds to _TEXT
	pop     ds
	mov     si, bx                  ; string to concatinate.
cat_str:
	lodsb                           ; grab a byte from the source. ds:si
	stosb                           ; place it at the dest es:di
	or      al, al                  ; go until end !
	jnz     cat_str

; Now we need to see if the file exists in this path segment. If it does
; we are finished. Otherwise, we need to keep looking.

	call    existance_test          ; does the file exist at the path we
	jnc     qualify_success         ; If no carry, success !
	mov     si,fpEnvironment.off    ; restore pointer to path offset.
	mov     ds,fpEnvironment.sel    ; restore pointer to path segment.
	cmp     byte ptr ds:[si-1],0    ; Was the last path seg the end of
	jnz     look_next_seg           ; the path ?

no_success:
	stc

qualify_success:
	pop     ds
	ret

look_path ENDP

;****************************************************************************
; 
;  Identify_Argv0
;
;  Code here will identify the name of the exe that was run. There are three
;  possible names for the loader. All the loaders are identical and the
;  identification is done here. This function will also save a FAR pointer to
;  the fully qualified argv[0] since it will be needed later.
;
;  ENTRY:     es,ds,cs = PSP
;
;  RETURNS: None.
;
;  GLOBALS: Sets one of the three Booleen variables to true depending on the
;           exe name it finds ion argv[0].
;
;           wincom = TRUE if win.com loader run, FALSE otherwise.
;           win286 = TRUE if win286.com loader run, FALSE otherwise.
;           win386 = TRUE if win386.com loader run, FALSE otherwise.
;
;           Also saves a FAR pointer to the fully qualified exe name in
;           fpArgv0.
;
;****************************************************************************

Identify_Argv0 PROC NEAR
	;
	; Find our argv[0] in the environment segment
	;
	mov	si, offset logocopy
	add	word ptr ds:[si+1], offset GetDosVer - offset LogoCopy
	push    ds
	mov     ds, ds:[2Ch]            ; Get environment seg.
	assume  ds:nothing
	xor     si,si
nextline:
	lodsb                           ; load from ds:si
	or      al,al                   ; each environment string is single
	jnz     nextline                ; null terminated.
	lodsb
	or      al,al                   ; Now look for end of environment
	jnz     nextline                ; block.
	inc     si                      ;
	inc     si                      ; found beginning of argv[0]
	;
	;       save par pointer to argv[0] because we'll need it later.
	;

	mov     fpArgv0.off,si
	mov     fpArgv0.sel,ds

	;
	; seek within argv[0] to exename, remember end of path in dx
	;
seek_end:
	lodsb                           ; load  al, from ds:si
	cmp     al,'\'                  ; Look for path seperator in argv[0].
	jz      path_sep
	cmp     al,'/'
	jnz     no_path_sep
path_sep:
	mov     dx,si                   ; when we find a slash we need to
no_path_sep:                            ; save it's location because it might
	or      al, al                  ; be the end of the path.
	jnz     seek_end

	mov     si,dx                   ; Now we have a pointer to exe name.
	cmp     byte ptr ds:[si+3],'3'  ; look at the 4th char in exe name.
	je      win386_com              ; we need to figure out if it's
	cmp     byte ptr ds:[si+3],'2'  ; win286.com, win386.com or win.com ?
	je      win286_com
	mov     wincom,TRUE
	jmp short finished_ID

win386_com:
	mov win386,TRUE
	jmp short finished_ID

win286_com:
	mov win286,TRUE

finished_ID:
	pop     ds                      ; Good, we are done now.
	ret

Identify_Argv0 ENDP

;****************************************************************************
;
; Check_DosVer
;
; Make sure we have DOS version 3.10 or greater before we try to start
; windows.
;
; ENTRY: None.
;
; EXIT:  Returns carry set if version check failed. Will also load AX with
;        an error message offset.
;
;****************************************************************************

Check_DosVer PROC NEAR

	clc
	mov     ax,3000h      ; Get DOS ver call.
	int     21h
	add	si, offset GetDosVer
	mov	di, offset logocopy
	cmp     al,3          ; al = Major version
	jb      ver_failed
	ja      ver_ok
	cmp     ah,0ah        ; ah = Minor version
	jae     ver_ok

ver_failed:
	stc
	mov     ax,offset bad_dos_ver
	ret
ver_ok:

	mov     DosVersion, ax  ;save version
	push	ds
	pop	es
	mov	cx, offset getdosverend - offset getdosver
	rep	movsb
; DOS 3.10 =< version =< DOS 3.21  => FileSize = 53
; DOS 3.21  < version  < DOS 4.00  => unknown
; DOS 4.00 =< version =< DOS 4.10  => FileSize = 58
; DOS 4.10  < version              => unknown
;             version =  DOS 10    => FileSize = 3bh never used!!!.
; OS|2
	xor     bx,bx
	cmp     al,10                   
	mov     bx,03bh                 ; we will never use this value. 
	jae     have_file_size          ; OS|2 
	xor     bx,bx
	cmp     al,3
	ja      DOS_4
	mov     bx,56                   ; DOS 3
	cmp     ah,0
	jz      have_file_size
	mov     bx,53
	cmp     ah,31
	jbe     have_file_size
	jmp     short unknown_DOS

DOS_4:
	mov     bx,03bh
	cmp     al,5                    ; DOS 5
	je      have_file_size          ; yes

; REMOVED FOLLOWING! DOS 3.4 will be
; called 4.0 so we don't know the size!
;;;     mov     bx,58
;;;     cmp     ah,1                    ; DOS 4
;;;     jbe     have_file_size

unknown_DOS:
	mov     bx,0                    ;we will find out later.
have_file_size:
	mov     filesize,bx
	clc
	ret
GetDosVer:
	call	IsMSDOS
	test	ax,2000h
	jnz	SHORT dosverdone
	cmp	CheckDos,0
	je	dosverdone
	push	si
	mov	si,offset logocopy
	mov	byte ptr [si],0c3h
	pop	si
dosverdone:
	ret
getdosverend:

Check_DosVer ENDP


;****************************************************************************
;                                                                         
;  XmsCall
;
;  Function returns AX = 0 if himem is not installed. Otherwise it will
;  make the requested call.
;
;  ENTRY: None
;
;  EXIT:  Carry set indicates Himem not present.
;
;  Saves all registers.
;                                                                         
;****************************************************************************

XmsCall PROC NEAR

	push    cx            ; First, save the registers we trash.
	push    es
	xor     dx,dx         ; Init DX to zero.
	mov     cx,ax
	mov     ax,4300h      ; Hello XMS?
	int     2fh           ; multiplex call
	cmp     al,80h
	stc                   ; If XMS does not answer with 80h were done.
	jnz     xc_exit
	mov     ax,4310h      ; Get XMS function pointer
	int     2fh
	mov     ax,cx         ; Get XMS function number back
	mov     xms.sel,es
	mov     xms.off,bx
	call    [xms]
	clc

xc_exit:
	pop     es            ; Finaly, restore the registers we trash.
	pop     cx
	ret

XmsCall ENDP

;****************************************************************************
;
; Mov_Argv0_To_Env
;
; Ok, this will need some explaning. This is what the tail end of an
; environment segment looks like:
;
; foo1=foobar(NULL)foo2=foobar2(NULL)(NULL)(DW)fully qualified argv_0(NULL)
;
; The DWord after the env block preceding argv0 is Argc. What this code is
; going to do is place it's argv0 into its own environment by stripping off
; it's executable name (win.com) and prepending a windir= to argv0. Then
; we will shif it back one byte and doubly NULL terminating the and of argv0.
; The resulting env seg will look like:
;
; foo1=foobar(NULL)foo2=foobar2(NULL)windir=path to win.com(NULL)(NULL)
;
; ENTRY: None.
;
; EXIT:  None.
;
;****************************************************************************

Mov_Argv0_To_Env PROC NEAR

	push    es                   ; save these guys cause we trash them.
	push    ds
	cld                          ; set direction flag low to high
	mov     si,fpArgv0.off       ; Set up a source pointer ds:si
	mov     ds,fpArgv0.sel
	mov     es,fpArgv0.sel
	xor	di,di		     ; collect length in di
	;
	; Seek to the end of argv0
	;
seek_end_argv0:
	lodsb                        ; Get a char for argv0
	inc	di		     ; collect length
	or      al,al                ; End yet ?
	jnz     seek_end_argv0       ; No, keep looking.
IFDEF MINOLDAP
	mov	ax, fpArgv0.sel
	mov	swindir.off,0		; FOR STUPID WORDSTAR guys.
	mov	swindir.sel, ax
	mov	ax, si
	sub	ax, fpArgv0.off	     ; max len of windir in cx
	add	ax, si
	add	ax, 20h		     ; add length of dosx.exe + round-off
	mov	cl,4
	shr	ax, cl
	mov	slenenv, ax	     ; len in paras of env reqd
ENDIF
	;
	; Seek back to '\' path seperator.
	;
	std                          ; Set direction to decrement addresses.
	dec     si                   ; Point back to end of argv0.
	dec	di
keep_looking:
	lodsb
	dec	di		     ; decrement count
	or	di,di
	jz	MATE_GetOut
	cmp     al,'\'               ; Was it a PATH sep char ?
	jne     keep_looking         ; Keep looking for '\'
	;
	; Now ds:si points to end of argv0 path.
	; We need to move the remainder of argv0 ahead by the length
	; of the environment variable were going to add.
	;
	mov     di,si                ; Set up destination pointer.
	add     di,env_var_len-1
	xor     ax,ax                ; Double NULL terminate new end of env.
	stosb                        ; Store a null terminator byte.
	stosb                        ; Double Null terminate end of ENV block.
	
continue_move:
	lodsb
	or      al,al                ; Beginning of Argv0 ?
	jz      finished_move        ; If yes, then were done moving argv0.
	stosb                        ; If not, continue move.
	jmp     short continue_move

finished_move:
	lea     si,szWindir          ; Get pointer to new environment var.
	push    cs                   ; Make sure DS is correct.
	pop     ds
	mov     di,ds:fpArgv0.off       ; Get pointer to old argv0
	sub     di,3                 ; Adjust pointer to start on new env var
	cld                          ; set direction flag low to high
	mov     cx,env_var_len       ; Set CX to length of the string copy.

	rep     movsb                ; Do the string copy.
IFDEF MINOLDAP
	; save the ptr to windir for patch of dosx's env seg later
	mov	swindir.off, di
ENDIF
MATE_GetOut:
	cld
	pop     ds                   ; Restore ES and DS.
	pop     es
	ret
 
Mov_Argv0_To_Env ENDP

;****************************************************************************
;
;   cpu_type - return type of processor (386 vs. 8088/86/286).
;       This routine relies on Intel-approved code that takes advantage
;       of the documented behavior of the high nibble of the flag word
;       in the REAL MODE of the various processors.  The MSB (bit 15)
;       is always a one on the 8086 and 8088 and a zero on the 286 and
;       386.  Bit 14 (NT flag) and bits 13/12 (IOPL bit field) are
;       always zero on the 286, but can be set on the 386.
;
;       For future compatibility of this test, it is strongly recommended
;       that this specific instruction sequence be used.  The exit codes
;       can of course be changed to fit a particular need.
;
;       CALLABLE FROM REAL MODE ONLY - near ROUTINE
;
;       this routine was stolen from EMM/386 source code
;
;   ENTRY:  (none)
;   EXIT:   ax = 386H if 386
;           ax = 286H if 286
;           ax = 0 otherwise
;   USED:   none
;   STACK:  6 bytes
;
;****************************************************************************

cpu_type PROC NEAR
	pushf                           ; save entry flags

	xor     ax,ax                   ; 0000 into AX
	push    ax
	popf                            ; try to put that in the flags
	pushf
	pop     ax                      ; look at what really went into flags
	test    ax,08000h               ; Q: was high bit set ?
	mov     ax,0
	jnz           cpu_exit          ;  Y: 8086/8088
	mov     ax,07000h               ;  N: try to set the NT/IOPL bits
	push    ax
	popf                            ;      ... in the flags
	sti                             ; (for VDMM/IOPL0)
	pushf
	pop     ax                      ; look at actual flags
	test    ax,07000h               ; Q: any high bits set ?
	mov     ax,286h
	jz            cpu_exit          ;   N: 80286
					;   Y: 80386
	mov     ax,386h
cpu_exit:
	popf
	ret
cpu_type ENDP

	assume  ds:_TEXT

include filesize.asm

GetStartingNumLines proc near
	push    es
	mov     bx,40h
	mov     es,bx
	mov     bx,84h
	mov     al,es:[bx]
	inc     al
	pop     es
	ret
GetStartingNumLines endp
;--------------------------------------------------------------------------
;
; _INIT_PROGRAM_LIST
;
;
; Entry:
;       ds:di -> Switch_Info struct
;
; Exit: NONE
;
; Uses:
;
;--------------------------------------------------------------------------

_INIT_PROGRAM_LIST proc

IFDEF MINOLDAP
     mov	byte ptr [di].cmdcom,0		; init value
ENDIF
     mov        [di].Num_Programs,-1                    ; No Programs
     mov        [di].GlobalNetBufSeg,-1
     mov        [di].Id_Serial,0                ;running 0th app
     mov        [di].Int_15_Users_Id,0          ;First app is using int 15 mem.
     xor        ax,ax   
     call       GetStartingNumLines             ;get num lines.
     mov        [di].Num_Lines,al               ;ax = num lines.
     mov        [di].Screen_Back,70h            ;BackGround screen = black ?
     mov        [di].Title_Fore,0               ;Title Foregr = white ?
     mov        [di].Title_Back,30h             ;Title's backgr.
     or         [di].Global_Flags,GF_IRQ9_GLOBAL ; IRQ 9 is globally handled
     mov        ax, filesize
     mov        [di].SFT_Size,ax                ;SFT size (!bug !bug)
;;     mov      [di].Min_Path1,50               ;Min path free area = 0
;;     mov      [di].Min_Path2,150              ;Min path free area = 0
     mov        [di].XMS_Handle,0               ;No xms handle
     mov        word ptr [di][0].XMS_Size,0     ;No xms required
     mov        word ptr [di][2].XMS_Size,0     ;No Xms required

; mark all entries as free

     mov cx,MAX_NUM_PROGRAMS

initnext:
     mov bx,cx
     dec bx
     call DoGet_Ith_Program_Entry
     mov [si].Program_Flags,F_FREE
     mov [si].Program_Id,0
     mov [si].Path_Id,0
     mov [si].Window_Handle, -1
     loop initnext
     mov [di].First_In_List,0; First program is zero'th

     ret

_INIT_PROGRAM_LIST endp

;----------------------------------------------------------------------
;
;
;----------------------------------------------------------------------
find_sft_size proc near
	ret
find_sft_size endp
;----------------------------------------------------------------------
;
; ADD_PROGRAM_TO_LIST
;
; Entry:
;       ds:di -> Switch_Info struct
;       es:bp-> program name (first char for now!)
; Exit:
;       Carry set if no memory, else cleared.
; Uses:
;       BUG BUG
;
;---------------------------------------------------------------------

_ADD_PROGRAM_TO_LIST proc

     call _GET_FREE_ENTRY
     jnc  @f
     jmp  too_many_programs             ;No memory.
@@:  
     inc [di].Num_Programs
     mov cl,[di].First_In_List          ;get first entry
     call DoGet_Ith_Program_Entry       
     mov [si].Next_In_List,cl           ;ds:si -> new entry
     mov [si].Program_Flags,2
;set various other variables that are essential

     mov [si].Conv_Req,0                ;0k conventional memory needed
     mov [si].XMS_Req,0                 ;XMS memory needed
     mov [si].XMS_Want,0                ;XMS memory desired

     mov [si].HK_Scan_Code_1,0          ;1st directed hot key scan code
     mov [si].HK_Scan_Code_2,0          ;2nd directed hot key scan code
     mov [si].HK_Shift_State,0          ;directed hot key shift state


     push si                            ;save si
     mov si,bp                          ;now es:si -> pgm name 
     mov bp,di                          ;now ds:bp->switchinfo
     lea di,[di].Program_Name           ;now ds:di -> program_name
     mov ax,es                  
     mov dx,ds
     mov ds,ax                          ;ds:si -> pgm name
     mov es,dx                          ;es:di -> new entry
     mov cx,MAX_PROGRAM_LENGTH          ;copy pgm name
     cld
     rep movsb
     mov  ds,dx                         ;original ds
     mov  es,ax                         ;original es
     mov  di,bp                         ;now ds:di -> switchinfo. 
     pop  si                            ;get back si.Now ds:si -> new entry
  
;; copy the file name part of the program name as the title.

     push di
     lea  dx,[si].Program_Title
     lea  si,[di].Program_Name          ;ds:si -> program name.
     mov  di,dx                         ;es:di -> Program_Title.

     mov  dx,si                         ;save start of string.

; get to the end of the string first.

@@:
	lodsb
	or      al,al
	jnz     @b
	dec     si
	dec     si
;
; now walk back till '\', ':' or dx

@@:
	cmp     si,dx
	jbe     pt_2
	mov     al,[si]
	cmp     al,':'
	je      pt_1
	cmp     al,'\'
	je      pt_1
	dec     si
	jmp     @b
pt_1:
	inc     si
pt_2:

; now copy the title over.

@@:
	lodsb   
	mov     [di],al
	inc     di
	inc     cx
	or      al,al
	jnz     @b
	pop     di                              ;ds:di -> gresswitchinfo

     mov [di].First_In_List,bl                  ;new entry is first 

;set that last guy to point to front

     push bx
     mov bl, [di].Num_Programs                  ;get last entry
     call Get_Ith_List_Program_Entry
     pop dx                                     ;get back new entry
     mov [si].Next_In_List,dl                   ;chain back (make a circle)

     clc                                        ;no error
     ret
too_many_programs:
     ret
_ADD_PROGRAM_TO_LIST endp

;----------------------------------------------------------------------
;
; Switcher_Hook
;
;       installs the hook and identifies the dat which it is going to
;       instance. Figures out the id also.
;----------------------------------------------------------------------

Switcher_Hook proc

	push    ds
	smov    ds,cs

;;;  DTS API indicates that we must get a unique ID for our switcher
;;;  If no-one is around to answer, we have to ourselves become the
;;;  Id handler

	mov     ax,SWTCH_ALLOC_SWTCH_ID
	xor     bx,bx 
	mov     es,bx
	mov     di,bx
	mov     cx,0D055h 
	int     2fh                             ;allocate switcher id
	or      bx,bx
	jnz     idsalreadyhandled

;;; we have to make ourselves a new id, and handle IDs from now on

	mov     gresSwitchInfo.Switcher_Id,1  ;; we are ID 1
	mov     GlobalSwitcherId,1
	jmp     doneswitcherhooks
	
idsalreadyhandled:
	mov     gresSwitchInfo.Switcher_Id,bl
	mov     GlobalSwitcherId,0

;at this point, try to disable earlier switcher.

	mov     ax, SWTCH_DETECT_SWITCHER
	xor     bx,bx
	mov     di,bx
	mov     es,bx
	int     2fh                             ;get the switcher's address.
	mov     ax,di
	mov     word ptr SuspendedSwitcher, ax
	mov     ax,es
	mov     word ptr SuspendedSwitcher+2, ax
	or      ax,di                           ;are these 0 ?
	jz      DoneSwitcherHooks
	xor     ax,ax
	mov     di,ax
	mov     es,ax
	mov     ax,SWTCH_SUSPEND_SWITCHER
	call    dword ptr SuspendedSwitcher     ;make the call.
	or      ax,ax                           ;has the switcher suspended ?
	jz      doneswitcherhooks
;; Our switchers will always allow us to disable them.
;;      test    ax,1                            ;does it disallow us ?
;;      jz      @F                              
;;      lea     dx, AdvisedToFail               ;we have been advised to fail.
;;      jmp     prt_err
;;@@:   
	xor     ax,ax
	mov     word ptr SuspendedSwitcher, ax
	mov     word ptr SuspendedSwitcher+2, ax

doneswitcherhooks:

	mov     ax,352Fh                        ;save interrupt 2f
	int     21h
	mov     WORD PTR chain_int2f,bx
	mov     ax,es
	mov     WORD PTR chain_int2f[2],ax
	mov     dx,offset handle_lists          ;patch interrupt 2f with
	mov     ax,252fh                        ;our own routine
	int     21h

	smov    ds,cs
	push    si
	push    di
	lea     si,sinfo                        ;ds:si ->sinfo
	mov     byte ptr [si],3
	lea     di,iinfo                        ;ds:di ->starting address
	mov     word ptr [si].SIS_Instance_Data_Ptr,di
	mov     word ptr [si].SIS_Instance_Data_Ptr+2,ds ;save address
	lea     si,[si].SIS_Virt_Dev_File_Ptr   ;initialize SIS_Vert_Dev_F...
	mov     word ptr [si],0
	add     si,2
	mov     word ptr [si],0
	push    es
	push    bx
	push    ax
	push    di
	mov     ah,52h
	int     21h                             ;get dos data.
	add     bx,4                            ;get ptr to sft.
@@:
	cmp     word ptr es:[bx], -1            ;is this the last block ?
	jz      @F
	les     bx,es:[bx]                      ;get next block.
	jmp     short @B
@@:
	pop     di                              
	mov     word ptr [di],bx
	mov     word ptr [di+2],es
	pop     ax                              ;get back registers
	pop     bx
	pop     es              
	mov     [di].IIS_Size,4                 ;size of data we want to save
	add     di,SIZE Instance_Item_Struc     ;load next struct
	mov     word ptr ds:[di],0              ;should be zero (api req.)
	add     di,2
	mov     word ptr ds:[di],0
	pop     di
	pop     si
	
	pop     ds
	ret
Switcher_Hook endp

;----------------------------------------------------------------------
;
; _GET_FREE_ENTRY
;
; Entry:
;       ds:di -> gresswitchinfo
;
; Exit:
;       bl = index of free entry, -1 if none
;       carry set if error
;
; Uses: CX,
;
;----------------------------------------------------------------------

_GET_FREE_ENTRY proc

     mov cx,MAX_NUM_PROGRAMS-1

continue_find_free:
     mov bl,cl                                  ;get cl'th entry
     call DoGet_Ith_Program_Entry
     test [si].Program_Flags,F_FREE             ;is it free ?
     jne found_one                              
     loop continue_find_free                    

no_free:
     mov bl,-1                                  ;No free entries
     stc                                        ;set carry
     ret

found_one:                                      ;free entry found.
     clc
     ret
_GET_FREE_ENTRY endp

;-----------------------------------------------------------------------;
;                                                                       ; 
; test_another_instance:                                                ;
;                                                                       ;
;       Tests if any other instance of windows 3.0 /3.1 is around.      ;
; If there is one, we exit.                                             ;
;-----------------------------------------------------------------------;

test_another_instance   proc

;check for win 3.1

	mov     ax,INSTALLCHECK
	int     2fh                     ;check if running under win 3.1.
	or      ax,ax                   
	jnz     checkfor30Enh		;didn't respond in 3.0
	lea	dx,EnhancedActive
	cmp	cx,ENHANCEDMODE
	jz	putupmess
	lea     dx,StdActive
	cmp     cx,STANDARDMODE
	jz      putupmess
	lea     dx,RealActive
	jnz	putupmess

checkfor30Enh:

;check for 3.0 Enhanced mode.

	mov     ax,WIN386CHECK          ;check for win386.exe
	int     2fh
	lea     dx, win30
	test    al,7fh
	jz	SHORT checkforstd30
; check for running in system VM (ID = 1).  Indicates MSDPMI running.
	mov	ax,WIN386GETVMID
	xor	bx, bx			;paranoia...
	int	2fh
	lea	dx, win30
	cmp	bx, 1
	jne	putupmess		;running in a VM
	lea	dx, msdpmi
	jmp	putupmess

checkforstd30:
;check for 3.0 winoldap

	mov	ax,4680h
	int	2fh
	xor	dx,dx
	or	ax,ax			;running under 3.0 derivative ?
	jnz	TAI_OVER		;no.

;rule out DOS 5.0 task switcher.

	mov	ax,4b02h		;detect switcher
	push	bx
	push	es
	push	di
	xor	bx,bx
	mov	di,bx
	mov	es,bx
	int	2fh
	pop	di
	pop	es
	pop	bx
	xor	dx,dx
	or	ax,ax
	jz	TAI_OVER		;running under DOS 5.0 task switcher
	lea	dx,win30
putupmess:
TAI_OVER:
	ret
test_another_instance   endp

NetBiospresent  db      0       ;if 1, netheapsize will be read from system.ini
TempNCB         db      size NCB_Struc  dup (0)

;-----------------------------------------------------------------------;
;                                                                       ;
; IsNetworkLoaded:                                                      ;
;       Sets NetBiosPresent to 1 iff netbios handler is                 ;
; installed.                                                            ;
;-----------------------------------------------------------------------;

IsNetworkLoaded proc near

	assume  ds:_TEXT

	push    es

	mov     ax,355Ch                ;make sure the Int 5Ch vector
	int     21h                     ; really points somewhere
	assume  es:NOTHING

	mov     ax,es                   ;can't be installed if 0 vector
	or      ax,bx                   ;is the vector 0 ?
	jz      INL_End                 ;no network

; make another test by doing a dummy NetBios call.

	smov    es,cs                   ;get our segment
	assume  es:_TEXT

	mov     cx,(size NCB_Struc)/2   ;build a dummy NCB with an invalid
	mov     di,offset TempNCB       ;7Fh (Install) command code
	mov     bx,di                   ;es:bx points to a NCB structure
	xor     ax,ax                   ;want to initialize the NCB
	cld
	rep stosw

	mov     es:[bx].NCB_Command,NB_Install;issue invalid request
	int     5Ch                     ;make the netbios request
	cmp     al,RC_Invalid_Cmd       ;if it says invalid command, then
	jnz     INL_End                 ;no NetBios, no handler to install
	mov     NetBiosPresent,1        ;look for netheapsize.

INL_End:

	pop     es

	ret

IsNetworkLoaded endp

_TEXT   ENDS
	end     code_start
