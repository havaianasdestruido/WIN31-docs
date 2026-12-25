;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	loader.inc - Loader initialization table struc
;
;   Version:	1.00
;
;   Date:	15-Jul-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   15-Jul-1988 RAP
;
;==============================================================================

;	These are the fixed selector numbers for the GDT
;
;	Do not change anything without consulting files which include
;	this one. Add new selectors to the end and update the
;	gdt declaration and initialization code elsewhere.
;

REAL_CSEL	equ	 8h	    ; code sel for return to real mode
REAL_DSEL	equ	10h	    ; data sel for return to real mode
TSS_DESC	equ	18h	    ; descriptor to TSS
GDT_SEL 	equ	20h	    ; descriptor to GDT, WARNING: DEBUG DEPEND
VMM_CSEL	equ	28h	    ; VMM code segment
VMM_DSEL	equ	30h	    ; VMM data segment
PM_Call_Back_CS equ	3Bh	    ; Will be prot mode call back CS selector
ROM_SEL 	equ	40h	    ; selector that points to BIOS data
				    ; selector 40h mappes quite nicely with
				    ; segment 40h!

;
; Max size of PS/2 INT 15 AH = C0h system equipment data we support.
;   This size DOES NOT include the WORD count at the start of this
;   data.
;
MAX_PS2_SYS_DESC_LEN	EQU	64


Exit_Err_Msg_Len    equ 256	    ; max length of error messages

; initialization data passed from real mode loader to protected mode

Init_Data   STRUC
    first_page		dw  ?	    ; first page above loader_arena
    last_page		dw  ?	    ; last FULL page in main loader alloc block
    dosMemory		dd  ?	    ; offset pointer to dos memory table
				    ; each entry is struc Common_Memory_struc
				    ; terminated with a 0,0 entry
    dosHiMemory 	dd  ?	    ; offset pointer to HI dos memory table
				    ; each entry is struc Common_Memory_struc
				    ; terminated with a 0,0 entry
    extMemory		dd  ?	    ; offset pointer to extended memory table
				    ; each entry is struc Mem_Region_struc
				    ; terminated with a 0,0 entry
    vmm_linear		dd  ?	    ; linear address of VMM code & data
    vmm_pg_size 	dw  ?	    ; # of linear pages for VMM code & data
    vmm_init_linear	dd  ?	    ; linear address of VMM init code & data
    vmm_init_pg_size	dw  ?	    ; # of linear pages for VMM init code & data
    pgdir_Linear	dd  ?	    ; linear address of page dir
    vm1pt_Linear	dd  ?	    ; linear address of 1st page table
    vmmpt_Linear	dd  ?	    ; linear address of VMM page table

    device_list 	dd  ?	    ; linear address of device list
    info_chain_linear	dd  ?	    ; linear address of info chain built during
				    ; INT 2F startup broadcast

    UglyTSRName 	db  8 dup (0);Name of ugly TSR set by DOSMGR for SHELL

    initIDT		df  ?	    ; far prot. ptr to Deb386 initIDT
    ini_size		dw  ?	    ; size of packed ini
    ini_ptr		dd  ?	    ; offset to packed ini in low memory
    SysEquipFlags	dd  ?	    ; return from int 11 system info
    SysDescPtrVal	dd  0	    ; seg:off or 0:0
    SysDescCpy		db  (MAX_PS2_SYS_DESC_LEN + 2) DUP (?)
    TrueINT23Vect	dd  ?	    ; INT 23 vector passed to loader
    TrueINT24Vect	dd  ?	    ; INT 24 vector passed to loader
    ExtraFlgs		dw  0	    ; Extra flags from loader
    Next_Arena		dw  0	    ; SEG addr of next arena after WIN386 arena
				    ;	== 0 if none (WIN386 arena last)
    DOSminor		db  ?	    ; from DOS service 30h
    DOSmajor		db  ?	    ; from DOS service 30h
    OEMid		db  ?	    ; from DOS service 30h
    NumVOLEnts		db  0	    ; Number of Win386_Startup_Info_Struc(s)
				    ;	which are inside loader at start of
				    ;	info_chain_linear
    ini_path		db  'x:\'
    ini_dir		db  (128-3) DUP(?)
    IDBCS_Table		db  16 DUP (0)
Init_Data   ENDS

DOSversion	    equ word ptr DOSminor
;
; Bits of ExtraFlgs
;
Ldr_EF_80486	    equ     0000000000000001B
Ldr_EF_HiDOSLinked  equ     0000000000000010B	; High DOS arenas were linked in
						;   when WIN386 was started
Ldr_EF_IsHighDOS    equ     0000000000000100B	; High DOS arenas do exist
Ldr_EF_LdInV86	    equ     0000000000001000B	; Loader ran in V86 mode

Ldr_EF_HavVOLEnts   equ     1000000000000000B

init_VMM_Base	    equ vmm_linear	 ; linear address of VMM code & data
init_VMM_Size	    equ vmm_pg_size	 ; # of linear pages for VMM code & data
init_VMM_IBase	    equ vmm_init_linear  ; linear address of VMM init code & data
init_VMM_ISize	    equ vmm_init_pg_size ; # of linear pages for VMM init code & data
init_VMM_PD_Base    equ pgdir_Linear	 ; linear address of page dir
init_VMM_PT_Base    equ vmmpt_Linear	 ; linear address of VMM page table
init_VM1PTPtr	    equ vm1pt_Linear	 ; linear address of 1st page table
init_First_VM_Page  equ first_page	 ; first page above loader_arena


Loader_Data   STRUC
; Ld_XMS_Addr must be first item!!!!!
    Ld_XMS_Addr     dd	?	; SEG:OFFSET Address loader called XMS driver at
    loader_arena    dw	?	; DOS memory arena of the loader code
; exit information
    exit_pos	    df	?	; position to replace loaderData & ExitCode back
				; to before exiting via a jump thru exit_code
    exit_size	    dw	?	; # of bytes to copy back to exit_pos
    exit_code	    df	?	; far prot. ptr to ExitCode to get back to
				; real mode
    Ld_XMS_Ver	    dw	?	; Version of XMS loader saw
    win386_has_HMA  dw	0	; high memory allocated by Win386 (0/1 = F/T)
    A20_enable_cnt  dw	0	; A20 enable count before Win386
    Exit_Flags	    dw	0	; special exit control flags
    DOS_Exit_Code   db	-1	; EXIT code that loader is to set on DOS exit
    Error_Msg	    db	Exit_Err_Msg_Len dup (0)
    DelList	    db	((128*3)+4) dup (0)
Loader_Data   ENDS

; Exit_Flags
EF_Hang 		equ 0000000000000001B  ; Hang, do not exit to DOS
EF_HaveDelList		equ 0000000000000010B  ; Have "delete on exit" files
EF_IsPatQEMM		equ 0000000000000100B  ; Patched old QEMM on start up
EF_Is386Mx		equ 0000000000001000B  ; 386Max is installed
EF_ResetPISVer		equ 0000000000010000B  ; Reset Paging Import ver on exit
EF_QEMM60Hack		equ 0000000000100000B  ; Special QEMM Maddness
EF_QEMM5xHack		equ 0000000001000000B  ; Special QEMM Maddness level 2
EF_RestHDOSLnk		equ 0000000010000000B  ; Restore Hi DOS arenas to linked state
EF_LIMuLdHi		equ 0000000100000000B  ; Load Hi from LIMulator not DOS

;------------------------------------------------------------------------------
;
;   device_list structure
;
Device_List_Entry STRUC
DLE_DDB_linear	    dd	?
DLE_reference_data  dd	?
DLE_device_ID	    dw	?
Device_List_Entry ENDS



;------------------------------------------------------------------------------
;
;			   Memory Manager Interfaces
;
;------------------------------------------------------------------------------


;   The structure for passing the list of low memory blocks from loader to
;   the Memory Manager

Common_Memory_struc struc
CM_seg		    dw	    ?
CM_size 	    dw	    ?	    ; in paragraphs
Common_Memory_struc ends


;   The structure for passing the list of free memory blocks from loader to
;   the Memory Manager

Mem_Region_struc struc
MR_First	    dd	    ?	    ; page #'s
MR_Last 	    dd	    ?
Mem_Region_struc ends


;------------------------------------------------------------------------------
;
;				Cache Flags
;
;------------------------------------------------------------------------------

CF_Have_Handle	    EQU     00000001b
CF_Have_Handle_Bit  EQU     0
CF_In_Free_List     EQU     00000010b
CF_In_Free_List_Bit EQU     1
CF_File_Read	    EQU     00000100b
CF_File_Read_Bit    EQU     2


;------------------------------------------------------------------------------
;
;	      Fixed offset of combined header in Win386.Exe
;
;------------------------------------------------------------------------------

Combined_Header_Off EQU     0

; end of loader.inc
