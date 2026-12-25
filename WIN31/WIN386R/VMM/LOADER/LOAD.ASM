PAGE 58,132
;******************************************************************************
TITLE load.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	load.asm -
;
;   Version:	2.00
;
;   Date:	26-Jan-1989
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   12-Jul-1988 RAP
;   30-Aug-1988 RAP add in support for multiple extended memory blocks and
;		    reading the image from the EXE file
;   26-Jan-1989 RAP started 2.0 changes for loading 32 bit segmented EXE files
;
;==============================================================================
.386p

	Not_VxD EQU 1

	.xlist
IFDEF	DBCS
	include	dbcs.inc
ENDIF	; DBCS
	include vmmsys.inc
	include desc.inc
	include realseg.inc
	include xms.inc
	include ldxms.inc
	include arena.asm
	include int2fapi.inc
	include ldebug.inc
	include smartdrv.inc
	.list

Child_Device_Identifier = '*'	; if this identifier preceeds a device
				; specification in the INI file, then the
				; device is a child combined into win386.exe


W386INT2F MACRO service
	mov	ax, (W386_Int_Multiplex SHL 8) OR service
	int	W386_API_Int
	ENDM

;******************************************************************************
; D A T A
;******************************************************************************

_DATA	SEGMENT

Extrn	SystemIni_Not_FoundFnF:byte
Extrn	SystemIni_Not_FoundPnF:byte
Extrn	SystemIni_Not_FoundOF:byte
Extrn	SystemIni_Not_FoundAcc:byte
Extrn	SystemIni_Not_FoundShr:byte
Extrn	SystemIni_Not_FoundGen:byte
Extrn	Win386_badGen:byte
Extrn	Win386_badFnF:byte
Extrn	Win386_badPnF:byte
Extrn	Win386_badOF:byte
Extrn	Win386_badAcc:byte
Extrn	Win386_badShr:byte
Extrn	Device_Not_FoundGen:byte
Extrn	Device_Not_FoundPnF:byte
Extrn	Device_Not_FoundFnF:byte
Extrn	Device_Not_FoundOF:byte
Extrn	Device_Not_FoundAcc:byte
Extrn	Device_Not_FoundShr:byte
Extrn	NoSwapFile:byte
Extrn	SwapFileError:byte
Extrn	BadSwapFileINI:byte
Extrn	INIPermSize:byte
IFDEF DEBUG
Extrn	INIVxDRMBreak:byte
ENDIF
Extrn	INIPermDrive:byte
Extrn	PermDescName:byte
Extrn	PermDescBuf:byte
Extrn	PermProgName:byte
Extrn	PermProgBuf:byte
Extrn	PermProgExec:byte
Extrn	ExecArgs:byte
Extrn	first_pg_table:dword
Extrn	QEMMDevName:byte

Deb386id = 0F386h		; version ID of Deb386 and PDOSDEB

PUBLIC	initData
PUBLIC	env_seg
PUBLIC	Limit_seg
PUBLIC	argv0
PUBLIC	argv0_end
PUBLIC	start_ini_list
PUBLIC	WinDir_Str
PUBLIC	Path_Str
PUBLIC	Next_Path
PUBLIC	Novell_Flag
PUBLIC	XMScontrol

EMBTable_Size  equ 64			; maximum # of extended memory blocks
					; that will be allocated  (HIMEM 2.04
					; defaults to 32 handles, and if we
					; really needed to allocate this many,
					; then the memory must be super
					; fragmented!
UMBTable_Size	equ 16			; maximum # of UMB blocks we can handle.
MaxDevices equ	100


loaderDataAdr	dd  0
page_dir_phys	dd  0

HighRoundSeg	dw  0
HighRoundSz	dw  0

IFDEF DEBUG
loader_name	db 'loader', 0
ENDIF

debugdd_name	db '$DebugDD', 0
CRLF		db  13, 10, '$'

WinDir_Str	db  "WINDIR",0
Path_Str	db  "PATH",0
	PUBLIC	LoadHi30Compat
LoadHi30Compat	label byte
		db  0

	ALIGN 4
initData    Init_Data <>
load_info   Win386_Startup_Info_Struc <>

IFDEF	DBCS
DBCS_Table_Japanese	db	81h, 9fh, 0e0h, 0fch, 0, 0
DBCS_Table_Korean	db	81h, 0fdh, 0, 0
;TCA code range
;DBCS_Table_Chinese	 db	 81h, 0fdh, 0, 0
;Big-5 code range
DBCS_Table_Chinese	db	81h, 0feh, 0, 0
ENDIF	; DBCS

	ALIGN 4
Next_Path	dd	0
ds_base 	dd	0
env_seg 	dw	0
Limit_seg	dw	0
dgroup_end	dw	0
start_ini_list	dw	0		; offset to start of devices loaded
					; from the INI file
info_chain	dd	0
argv0		dd	0
argv0_end	dw	0

gdt_linear	label	fword
		dw	GDTlen		; limit
gdt_base	dd	00000000h	; base addr

idt_linear	label	fword
		dw	IDTlen		; limit
idt_base	dd	00000000h	; base addr

XMScontrol	dd	0		; long pointer to XMS control function

blkSize 	dd	0		; available bytes in current ext blk
next_tbl_entry	dw	0

blkTable    ExtBlk_Struc EMBTable_Size DUP(<>) ; table of extended memory blk info

PUBLIC UMBhandleUsed_table_Sz
UMBhandleUsed_table_Sz dw  UMBTable_Size DUP(0)

;
; This table contains the XMS UMB handles that are allocated by the loader
; and freed before we jump into Prot Mode. These handles are used for
; special things by the V86MMGR.
;
PUBLIC UMBhandleFree_Table
UMBhandleFree_table dw	UMBTable_Size DUP(0)

PUBLIC	MoveBlkRec
MoveBlkRec	ExtMemMoveStruct    <>

SMRTDRVInfo	SD_IOCTL_Read	    <>

	ALIGN 4

MaxIDTentry	= 4Fh

IDTstart	dd  (MaxIDTentry + 1) * 2 DUP(0) ; allocate dummy IDT table
IDTlen		equ	$ - IDTstart - 1

PUBLIC Win386_file
Win386_file dw	?

PUBLIC Cache_XMS_Handle
PUBLIC Win386_File_Size
PUBLIC Cache_File_Pointer
PUBLIC Cache_First_Page
PUBLIC Cache_Flags
PUBLIC Cache_EB_Pointer
Cache_XMS_Handle	dw	?
Cache_XMS_Handle_Size	dw	?
Win386_File_Size	dd	?
Cache_File_Pointer	dd	0
Cache_First_Page	dd	?
Cache_EB_Pointer	dw	?
Cache_Flags		db	0

	ALIGN 4

PUBLIC name_ptr
name_ptr    dd	?
name_buf    db	128 DUP(?)

Novell_Flag	db	0	; Flag for OpenFile == 0 if don't know yet
				;		    == 1 if NOT Novell
				;		    == 2 if Novell

_DATA	ENDS


STACK	SEGMENT
	public	stk_top, stk
stk_top label	byte
	db	1024 DUP(?)
stk	label	byte

	PUBLIC LAST_OFF
	ALIGN 16		; pargraph boundary
LAST_OFF   label byte

STACK	ENDS



_TEXT	SEGMENT

EXTRN	Read_INI:near
EXTRN	GetDeviceSpec:near
EXTRN	OpenFile:near
EXTRN	FindProgramSpec:near
EXTRN	InitDeviceLoading:near
EXTRN	EndDeviceLoading:near
EXTRN	LoadDevice:near
EXTRN	CopyMem:near
EXTRN	BumpToPage:near
EXTRN	CopyPageTables:near
EXTRN	ValidateOverflow:near
EXTRN	GetInstanceTablePtr:near
EXTRN	FindChildDevice:near
EXTRN	Get_Profile_Decimal_Int:near
EXTRN	Get_Profile_String:near
EXTRN	Get_Profile_Boolean:near
EXTRN	CheckPatchQEMM:near
EXTRN	CheckPatch386Max:near

ASSUME	CS:_TEXT, DS:_TEXT, ES:_TEXT

;******************************************************************************
;   Exit code data

;
; WARNING!!!!! loaderData MUST BE FIRST ITEM in _TEXT segment. Its offset
;   is used to size the "resident" loader code.
;
PUBLIC	    loaderData
loaderData  Loader_Data <>	    ; initialization data copied to upper
				    ; memory to supply prot mode code with
				    ; certain information, and used during
				    ; exiting

real_IDT    label fword 	    ; let it overwrite the first 3 words of
				    ; the PM GDT

; attemp to align GDTstart at a dword boundary
  nxt_dword   = (SIZE Loader_Data) MOD 4
  IF nxt_dword
	    db	(4 - nxt_dword) DUP(0)
  ENDIF

free_GDTs   equ 25

GDTstart    label byte		    ; label for everyone to refer to the GDT
				    ; build here in the code segment, so that
				    ; it can be relocated with the loaderData
				    ; and ExitCode

GDT_ENTRY     0, 0,    1, 0			    ; [ 0] null selector
.erre  REAL_CSEL EQ $ - GDTstart
GDT_ENTRY     0, 0,    0, D_CODE0		    ; [ 8] REAL_CSEL
.erre  REAL_DSEL EQ $ - GDTstart
GDT_ENTRY     0, 0,    0, D_DATA0		    ; [10] REAL_DSEL
.erre  TSS_DESC EQ $ - GDTstart
GDT_ENTRY     0, 0,    0, 0			    ; [18] TSS descriptor
.erre  GDT_SEL EQ $ - GDTstart
GDT_ENTRY     0, 0,    0, D_DATA0		    ; [20] debugger (GDT)
.erre  VMM_CSEL EQ $ - GDTstart
GDT_32ENTRY   0, 0,    0, D_CODE0, <D_PAGE32 + 0Fh> ; [28] VMM_CSEL
.erre  VMM_DSEL EQ $ - GDTstart
GDT_32ENTRY   0, 0,    0, D_DATA0, <D_PAGE32 + 0Fh> ; [30] VMM_DSEL
.erre  (PM_Call_Back_CS-App_Priv_Level) EQ $ - GDTstart
GDT_ENTRY     0, 0,    0, 0			    ; [38] Used for PM break pts
.erre  ROM_SEL EQ $ - GDTstart
GDT_ENTRY  400h, 0, 300h, App_RW_Data		    ; [40] ROM data for
						    ;	     PM windows

First_Deb_Sel = $ - GDTstart

		dq  free_GDTs DUP(0)		    ; preallocate some extra
						    ; entries

GDTlen		equ   $ - GDTstart - 1

PUBLIC EMBhandle_table
EMBhandle_table dw  EMBTable_Size DUP(0)
		dw  0		    ; end of list

;
; This table contains the XMS UMB handles that are allocated by the loader
; and left allocated during the WIN386 run. These handles are used for
; global V86 data areas. These handles have to be freed when we exit
;
PUBLIC UMBhandleUsed_Table
UMBhandleUsed_table dw	UMBTable_Size DUP(0)

VM_Switch_Call	dd	0	    ; API address for virtual mode switching

PrevINT24Vect	dd	0	    ; Prev INT 24 vector in place when loader started

;******************************************************************************
	PUBLIC	debugdd_entry
debugdd_entry dd 1			; 0, if int 68h available
					; 1, if no debugger available
					; cs:ip, if device driver debugger
;******************************************************************************

SMRTDRVDelta	SD_IOCTL_WR_GrwShrk <,0>

DidStartupINT2f db	0	    ; Set NZ if we did the startup INT 2F
				    ;  call

Int2324PstLoad	db	0	    ; This flag is used by the int 23 and
				    ;  int 24 handlers to tell if we are at
				    ;  load time or POST load time.
				    ; It is 0 during loading, non zero after
				    ;  loading

SMRTDRVName	db	SD_DEV_NAME ; Name for smart drive opens


exit_Stack equ 400h		    ; this is the size of the stack we will
				    ; run on at exit time.

;******************************************************************************
;
;   ReleaseExtMem
;
;   DESCRIPTION:    release all XMS blocks (called by ExitCode and by
;		    AllocateExtMem if not enough available memory)
;
;   ENTRY:	    DS = CS
;
;   EXIT:
;
;   USES:
;
;==============================================================================
PUBLIC ReleaseExtMem
ReleaseExtMem PROC NEAR

	mov	si, OFFSET _TEXT:EMBhandle_table
free_handles:
	mov	dx, [si]
	add	si, 2
	or	dx, dx			;Q: end of list?
	jz	short last_handle
	CallXMS [loaderData.Ld_XMS_Addr], DeallocateExt   ; free extended memory block
	jmp	free_handles
last_handle:
	ret

ReleaseExtMem ENDP

;******************************************************************************
;
;   ReleaseUMBMem
;
;   DESCRIPTION:    release all UMB blocks (called by ExitCode and by
;		    AllocateExtMem if not enough available memory)
;
;   ENTRY:	    DS = CS
;
;   EXIT:
;
;   USES:
;
;==============================================================================
PUBLIC ReleaseUMBMem
ReleaseUMBMem PROC NEAR

	mov	si, OFFSET _TEXT:UMBhandleUsed_table
	mov	cx, UMBTable_Size
free_Uhandles:
	xor	dx, dx
	xchg	dx, [si]
	add	si, 2
	or	dx, dx			;Q: used entry?
	jz	short SkipUHnd		;   N: Skip
	CallXMS [loaderData.Ld_XMS_Addr], ReleaseUpperBlk   ; free UMB
SkipUHnd:
	loop	free_Uhandles
	ret

ReleaseUMBMem ENDP

;******************************************************************************
;
;   ExitCode
;
;   DESCRIPTION:    This code is responsible switching back to real mode,
;		    for freeing the allocated XMS memory, disabling A20
;		    and exiting back to DOS.  It is copied up to high memory
;		    during Win386 entry, but copied back to the same original
;		    load location at exit time (to avoid any fixups, etc.)
;
;		    Because of this restoration process, the code can not
;		    use DGROUP, so it will basically be treated as a small
;		    memory app where cs = ds = es = ss
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================
PUBLIC ExitCode
ExitCode PROC  NEAR
	cli
	mov	ax, REAL_DSEL
	mov	ss, ax
	mov	sp, exit_Stack + exitsize
	mov	ds, ax
	mov	es, ax
	mov	fs, ax
	mov	gs, ax

	mov	eax, cr0
	and	eax, 7FFFFFFFh		; disable PG bits
	mov	cr0, eax

	mov	eax, cr3
	and	eax, 00000FFFh
	mov	cr3, eax		; clear out paging cache

	mov	eax, cr0
	and	al, 0FEh		; disable PE bits
	mov	cr0, eax
	db	0EAh			; far jump to clear cache & load cs
	dw	OFFSET _TEXT:flush
Real_CS dw	0
flush:
	mov	ax, cs
	mov	ds, ax
	mov	es, ax
	mov	ss, ax
	mov	sp, exit_Stack + exitsize

	xor	eax, eax
	mov	fs, ax
	mov	gs, ax

	mov	word ptr [real_IDT], 0FFFFh ; limit for real mode IDT
	mov	dword ptr [real_IDT+2], eax ; base of 0 for real mode IDT
	lidt	[real_IDT]

IFDEF DEBUG
    ;
    ; Reinitialize the debugger
    ;
	mov	ah,45h
	cmp	cs:[debugdd_entry], 1	;Q: driver debugger available?
	je	SHORT no_debuggerE	;   N:
	jl	SHORT use_int68E	;   N: use int 68h interface
	call	cs:[debugdd_entry]	;   Y:
	jmp	short no_debuggerE

use_int68E:
	int	68h
no_debuggerE:
ENDIF
    ;
    ; Call virtual mode enable if approp
    ;
	cmp	dword ptr [VM_Switch_Call],0
	jz	short NoEnabCall
	mov	ax,1
	pushad
	push	ds
	call	[VM_Switch_Call]
	pop	ds
	popad
NoEnabCall:
    ;
    ; Restore A20 state by undoing the enable we did during startup
    ;
	GetXMSctl_func
	mov	word ptr cs:[loaderData.Ld_XMS_Addr], bx
	mov	word ptr cs:[loaderData.Ld_XMS_Addr.2], es
	CallXMS [loaderData.Ld_XMS_Addr], LocalDisableA20 ; disable the A20 address line
    ;
    ; Enable interrupts, world is now restored properly for ints.
    ;
	sti
    ;
    ; Make SURE the current PSP is the WIN386 PSP
    ;
	mov	bx, cs:[loaderData.loader_arena]
	inc	bx
	mov	ax,5000h
	int	21h
    ;
    ; Free the extended and UMB memory we allocated
    ;
	call	ReleaseExtMem
	call	ReleaseUMBMem
    ;
    ; Free the HMA if we allocated it.
    ;
	cmp	[loaderData.win386_has_HMA], 0
	jz	short leave_HMA
	CallXMS [loaderData.Ld_XMS_Addr], ReleaseHMA
leave_HMA:				; it wasn't allocated for Win386
    ;
    ; Restore Hi Dos UMB link state. Note that on old pre 5.0 DOSs this
    ;	call will fail and not do anything.
    ;
	mov	ax,5803h		; Set UMB link state
	xor	bx,bx			; assume Unlinked
	test	[loaderData.Exit_Flags], EF_RestHDOSLnk
	jz	short DoUMBCl
	inc	bx			; Restore to Linked
DoUMBCl:
	int	21h
    ;
    ; Reset SMARTDRV size if approp
    ;
	mov	ax, cs
	mov	ds, ax
ASSUME	DS:_TEXT
	cmp	[SMRTDRVDelta.SD_I_W_GS_Size],0
	je	short NoSmartReset2
	mov	dx,offset _TEXT:SMRTDRVName
	mov	ax,3D02h
	int	21h
	jc	short NoSmartReset2
	mov	bx,ax
	mov	[SMRTDRVDelta.SD_I_W_FuncGS],SD_IOCTL_WR_Grow_Cache
	mov	dx,offset _TEXT:SMRTDRVDelta
	mov	cx,SIZE SD_IOCTL_WR_GrwShrk
	mov	ax,4403h
	int	21h
	mov	ax,3E00H
	int	21h
NoSmartReset2:
    ;
    ; Delete files on the "delete on exit" list.
    ;
	test	[loaderData.Exit_Flags], EF_HaveDelList
	jz	short NoDelList
    ;
    ; Before we do this, we need to make sure WIN386 doesn't have any files
    ;	open. The files we are typically deleting are the permanent swap files.
    ;	One or more of these files may still be open, need to close first
    ;	so that we are not trying to delete or set attribute an open file
    ;	(SHARE gets upset with us if we try to do that).
    ;
	mov	bx,3			; Do not close STDIN,STDOUT,STDERR
	mov	cx,20-3
CloseEm:
	mov	ax,3E00h
	int	21h
	inc	bx
	loop	CloseEm
	lea	si,[loaderData.DelList]
NextDel:
	cmp	byte ptr [si],0 	; End of list?
	je	short NoDelList 	; Yes.
	mov	dx,si			; Point at file name with DS:DX
	xor	cx,cx			; Clear all attributes
	mov	ax,4301h		; Set attributes
	int	21h			; Ignore any errors on this
	mov	ax,4100h		; Delete
	int	21h			; Ignore any errors on this
	cld
SkipDel:
	lodsb
	or	al,al
	jz	short NextDel
	jmp	short SkipDel

NoDelList:
ASSUME	CS:_TEXT, DS:DGROUP, ES:DGROUP
    ;
    ;	Print an error message if any
    ;
	lea	esi, [loaderData.Error_Msg]
	cmp	BYTE PTR [esi], 0
	je	short exit_to_DOSOK
    ;
    ; Reset the video mode to make sure the LOGO screen is gone
    ;
	mov	ax,0003h
	int	10h
	mov	ah,15
	int	10h
	cmp	al,3
	je	short NotMono2
	mov	ax,0007h
	int	10h
NotMono2:
	cld
	mov	cx, Exit_Err_Msg_Len	; max string length
print_error_loop:
	lodsb				; get the next character
	test	al, al			; if end of string then print cr/lf
	jz	SHORT print_cr_lf	; else display the character
	mov	dl, al
	mov	ah, 2
	int	21h
	loop	print_error_loop

print_cr_lf:				; print cr/lf
	mov	ah, 2
	mov	dl, 13
	int	21h
	mov	dl, 10
	int	21h

	test	[loaderData.Exit_Flags], EF_Hang    ;Q: hang and wait for reboot?
	jnz	$			;   Y: wait for the user to reboot

exit_to_DOSErr:
	xor	dx,dx			; dx = 0, WIN386 exit

	W386INT2F W386_Exit		; broadcast exit

	mov	al,0FFh 		; -1 EXIT code if was error message
	jmp	short DoExit

exit_to_DOSOK:
	xor	dx,dx			; dx = 0, WIN386 exit

	W386INT2F W386_Exit		; broadcast exit

	mov	al, [loaderData.DOS_Exit_Code]
DoExit:
	test	[loaderData.Exit_Flags],EF_ResetPISVer ; Special stuff?
	jz	short NoPgImpReset	; No.
    ;
    ; Old versions of some LIMulators leave the paging import version set
    ;	to 1.10 after 3.10 runs. This means that if the user runs 3.00 after
    ;	running 3.10 he will get REAL MODE because 3.00 WIN.COM sees paging
    ;	import version 1.10 which it does not understand. To work around this
    ;	we need to get the paging import version reset to 1.00. We do this by
    ;	"faking" a start of 3.00 enhanced mode.
    ;
	push	ax			; Save exit code
	push	ds
	xor	bx, bx
	mov	cx, bx
	mov	dx, bx			; dx = 0 means WIN386 starting
	mov	si, bx
	mov	di, 0300h		; Fake version 3.00
	mov	es, bx
	mov	ds, bx

	W386INT2F W386_Startup

	xor	dx,dx			; dx = 0, WIN386 exit

	W386INT2F W386_Exit		; broadcast exit

	pop	ds
	pop	ax			; Restore exit code
NoPgImpReset:
    ;
    ; Make sure the high 16 bits of all of the 32 bit regs are 0 so that
    ;	HOSEBAG programs like Lotus 1-2-3 Ver 3.0 will not get confused.
    ;	These idiot programs assume that nobody else in the world plays
    ;	with 32 bit registers and that the high 16 bits are always 0 when
    ;	they start. They seem to be too lazy to do these 8 MOVZXs during
    ;	their startup.
    ;
	movzx	eax,ax
	movzx	ebx,bx
	movzx	ecx,cx
	movzx	edx,dx
	movzx	esi,si
	movzx	edi,di
	movzx	ebp,bp
	movzx	esp,sp

	mov	ah, 4Ch
	int	21h			; back to DOS

ExitCode ENDP

;----------------------------------------------------------------
;
; WARNING DO NOT USE 386 OR 286 INSTRUCTIONS IN THIS ROUTINE
;
PUBLIC LoaderINT23
LoaderINT23 PROC FAR

	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	bp
	push	ds
	push	es
	cmp	cs:[Int2324PstLoad],0	; At load time?
	jne	short Ign23		; No, post load, ignore it
	xor	si,si			; Int 21s OK
	call	LoadErrorCleanUp
	stc				; Abort
	jmp	short I23Dn

Ign23:
	clc
I23Dn:
	pop	es
	pop	ds
	pop	bp
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret

LoaderINT23 ENDP

;----------------------------------------------------------------
;
; WARNING DO NOT USE 386 OR 286 INSTRUCTIONS IN THIS ROUTINE
;
PUBLIC LoaderINT24
LoaderINT24 PROC FAR

	cmp	cs:[Int2324PstLoad],0	; At load time?
	jne	short Ign24		; No, post load, FAIL it
CPrev24:
	pushf
	call	cs:[PrevINT24Vect]
	cmp	al,2			; Abort?
	jne	short I24Dn		; No, pass user resp back
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	bp
	push	ds
	push	es
	xor	si,si
	dec	si			; Int 21s NOT OK at INT 24 time
	call	LoadErrorCleanUp
	pop	es
	pop	ds
	pop	bp
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	jmp	short I24Dn

Ign24:
	mov	al,3			; Fail
	test	ah,00001000B		; Fail allowed?
	jnz	short I24Dn		; Yes, use fail
	mov	al,0			; Ignore
	test	ah,00100000B		; Ignore allowed?
	jnz	short I24Dn		; Yes, use ignore
	mov	al,1
I24Dn:
	iret

LoaderINT24 ENDP

exitsize  = $ - loaderData		; size of loaderData & ExitCode, # of

nxt_dword = exitsize MOD 4
IF nxt_dword				; bytes that need to be copied to
exitsize = exitsize + 4 - nxt_dword	; upper memory for Win386 and restored
ENDIF					; to exit!  (the size must be even, so
					; make it a multiple of 4 (dwords))


ASSUME	CS:_TEXT, DS:DGROUP, ES:DGROUP

PrevINT21Vect	dd	0

IFDEF DEBUG
	PUBLIC	VxD_RM_Init_Break
VxD_RM_Init_Break   db 0
ENDIF

;******************************************************************************
;
;   Fake IDT entry, for temporary IDT created to handle accidental interrupts
;   which might occur before protected mode Win386 gets a valid IDT created
;
;==============================================================================

fault_iret:
IFDEF DEBUG
	push	ds
	push	eax
	mov	ax, VMM_DSEL
	mov	ds, ax
	mov	eax, 0B8000h
	mov	byte ptr ds:[eax], 'f'
	int 1
	pop	eax
	pop	ds
ENDIF
	add	esp, 4		; pop and discard error code
trap_iret:
	iretd

;******************************************************************************
;
;   SetIDTentry - set the 4 fields of a dword IDT entry, it only deals with
;		  16 bit offsets (the high word is assumed 0), and it forces
;		  REAL_CSEL as the selector
;
;   ENTRY   si	points to IDT entry to set
;	    bx	offset to routine
;
;   EXIT
;   USES
;
;==============================================================================

PUBLIC SetIDTentry
SetIDTentry PROC NEAR
	mov	word ptr [si], bx		; low word of offset
	mov	word ptr [si+6], 0		; high word of offset
	mov	word ptr [si+2], REAL_CSEL	; selector
	mov	word ptr [si+4], 0EE00h 	; access
	ret
SetIDTentry ENDP

;******************************************************************************
;
;   Init_IDT - set up a dummy IDT to handle accidental interrupts which might
;	       occur before protected mode Win386 gets a valid IDT created
;
;   ENTRY
;
;   EXIT
;   USES    nothing
;
;==============================================================================

PUBLIC Init_IDT
Init_IDT PROC NEAR
	push	si
	push	bx
	push	cx

	mov	si, OFFSET DGROUP:IDTstart  ; offset to first entry
	mov	cx, 8
	mov	bx, OFFSET _TEXT:trap_iret  ; ints 0 - 7 are normal
idt_l1: call	SetIDTentry		    ; (no exit code)
	add	si, 8			    ; next entry
	loop	idt_l1

	mov	bx, OFFSET _TEXT:fault_iret ; int 8 is a fault with error code
	call	SetIDTentry
	add	si, 8

	mov	bx, OFFSET _TEXT:trap_iret  ; int 9 is normal
	call	SetIDTentry
	add	si, 8

	mov	cx, 5
	mov	bx, OFFSET _TEXT:fault_iret ; ints 10 - 14 are faults with
idt_l2: call	SetIDTentry		    ; error codes
	add	si, 8
	loop	idt_l2

	; setup dummy 46h vector for debugging before kernel has initialized a
	; new IDT
	mov	si, OFFSET DGROUP:IDTstart + 46h * 8
	mov	bx, OFFSET _TEXT:trap_iret  ; int 46h is normal
	call	SetIDTentry

	pop	cx
	pop	bx
	pop	si
	ret
Init_IDT ENDP


;******************************************************************************
;
;   CopyToExtMem
;
;   DESCRIPTION:    copy low memory buffer to upper memory using the params
;		    specified in MoveBlkRec (the XMS call wants an offset into
;		    the block for MoveBlkRec.DstOff, but it is easier to deal
;		    with the true physical address, so this routine uses that
;		    field as a physical address and converts it to a block
;		    offset for the actual call, after the call the field is
;		    restored to the original physical address)
;
;   ENTRY:	    DS:SI points to MoveBlkRec which contains:
;		      Len	bytes to copy
;		      SrcH	0 (low memory)
;		      SrcOff	seg:off of buffer to copy from
;		      DstH	ext mem blk handle
;		      DstOff	physical address of destination
;
;   EXIT:
;
;   USES:	    EAX
;
;==============================================================================
PUBLIC	CopyToExtMem
CopyToExtMem PROC NEAR

	push	bx
	push	dx

	mov	dx, [si.DstH]
	CallXMS XMScontrol, LockExt	; lock the block to get the physical
	shl	edx, 16 		; edx = dx:bx = base physical adr
	mov	dx, bx
	mov	eax, [si.DstOff]
	push	eax			; save physical adr
	sub	eax, edx		; offset into block
	mov	[si.DstOff], eax
	CallXMS XMScontrol, MoveMemory	; copy the read block to high mem
	pop	eax
	mov	[si.DstOff], eax	; restore original physical adr

	mov	dx, [si.DstH]
	CallXMS XMScontrol, UnlockExt	; unlock the block

	pop	dx
	pop	bx
	ret

CopyToExtMem ENDP


;******************************************************************************
;
;   ModifyGDTentry - modify a statically defined GDT entry by changing the
;		     base, limit and access fields
;
;   ENTRY   DS:[ESI] points to start of the GDT
;	    EAX = new base value
;	    EBX = selector to modify (0, 8, 10h, 18h, ...)
;	    CX = new limit
;	    DL = new access field, if DH > 0
;
;   EXIT
;
;   USES
;
;==============================================================================

PUBLIC ModifyGDTentry
ModifyGDTentry PROC NEAR

	push	eax
	mov	[esi+ebx], cx	    ; replace limit value
	mov	[esi+ebx+2], ax     ; replace low word of base value
	shr	eax, 16 	    ; isolate high word
	mov	[esi+ebx+4], al     ; replace low byte of high word of base
	mov	[esi+ebx+7], ah     ; replace high byte of high word of base
	or	dh, dh		    ; new access byte?
	jz	short mg_exit
	mov	[esi+ebx+7], dl
mg_exit:
	pop	eax
	ret
ModifyGDTentry ENDP


;******************************************************************************
;
;   AllocNextExtBlk
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:	    DX is allocated handle  (0, if none)
;		    ECX is page size of the block
;		    C set if no more memory, or EMBhandle_table full
;
;   USES:	    AX, EDX
;
;==============================================================================

PUBLIC AllocNextExtBlk
AllocNextExtBlk PROC NEAR

	push	bx
	push	esi
	push	di
	CallXMS XMScontrol, QueryFreeExt
	or	ax, ax			;Q: all memory allocated?
	jz	no_more_mem		;   Y:
	movzx	ecx, ax
	mov	dx, ax			; Kb to allocate
	push	ecx			; XMS might tromp high word.
	CallXMS XMScontrol, AllocateExt
	pop	ecx
	or	ax, ax			;Q: Worked?
	jz	no_more_mem		;   No

use_this_handle:
	movzx	esi, [next_tbl_entry]
	shl	si, 1
.erre (SIZE EMBhandle_table) EQ (2 * EMBTable_Size)
	mov	cs:[si+EMBhandle_table], dx ; save handle
	mov	di, dx			; allocated handle
	shl	ecx, 10 		; convert Kb to bytes

	lea	esi,[esi][esi*4]	; Original si * 10
.erre (SIZE ExtBlk_Struc) EQ 10
	push	ecx			; XMS might tromp high word.
	CallXMS XMScontrol, LockExt	; lock the block to get the physical
	pop	ecx
	or	ax, ax			;Q: Worked?
	jz	short no_more_mem	;   No

	shl	edx, 16 		; edx = dx:bx
	mov	dx, bx
	add	ecx, edx
	add	edx, P_SIZE - 1 	; find first page boundary in the block
	shr	edx, 12 		; edx is page # of first page
	mov	[si+blkTable.EB_first], edx ; first page
	mov	eax, ecx
	and	ax, P_SIZE-1		; extra bytes beyond last page
	sub	ecx, P_SIZE - 1 	; linear address of last byte in block
	shr	ecx, 12 		; ecx is page # of last page
	cmp	ecx, edx		;Q: same page?
	jne	short fullpgs		;   N:
	or	ax, ax			;Q: does it include the whole page?
	jz	short fullpgs		;   Y:
	xor	ecx, ecx		;   N: 0 last page, to flag small blk
	mov	[si+blkTable.EB_last], ecx ; last page
	jmp	short no_more_mem	; we're not interested in blks that are
					;less than 1 pg, and all others are
					; going to be less than or equal to
					; this one (XMS standard)  This block
					; could be up to 6K and just span a
					; page boundary, but even then it isn't
					; really worth continuing for such
					; small runts!!!!!!!!!!!!!!!!!!
fullpgs:
	mov	[si+blkTable.EB_last], ecx ; last page
	mov	[si+blkTable.EB_extra], ax ; save # of extra bytes
	sub	ecx, edx
	inc	ecx
	push	ecx			; XMS might tromp high word.

	mov	dx, di
	CallXMS XMScontrol, UnlockExt	; unlock the block

	pop	ecx
	mov	si, [next_tbl_entry]
	inc	si
	mov	[next_tbl_entry], si
	cmp	si, EMBTable_Size	;Q: end of table?
	jmp	short gmem_exit 	;  N: return C clear
					;  Y: return C set
;
;   If there is an XMS block allocated for the boot file cache then put it
;   in the last position of the free list.
;
no_more_mem:
	test	[Cache_Flags], CF_Have_Handle
	jz	SHORT return_none
	bts	[Cache_Flags], CF_In_Free_List_Bit
	jc	SHORT return_none

	mov	si, [next_tbl_entry]
	shl	si, 1
	lea	esi,[blkTable][esi][esi*4]  ; next_tbl_entry * 10
.erre (SIZE ExtBlk_Struc) EQ 10
	mov	[Cache_EB_Pointer], si
	mov	dx, [Cache_XMS_Handle]
	movzx	ecx,[Cache_XMS_Handle_Size]
	jmp	Use_This_Handle

return_none:
	xor	ecx, ecx
	xor	dx, dx			; return C set	(cmc)

gmem_exit:
	cmc
	pop	di
	pop	esi
	pop	bx
	ret

AllocNextExtBlk ENDP

;******************************************************************************
;
;   LoaderINT21
;
;   DESCRIPTION: This code deals with the "LOGO screen". When we start up,
;		 The display may not be in text mode. We wish to RESET it
;		 to text mode if we get any errors so that the logo screen
;		 is erased, and the message is displayed in text mode.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	None
;
; WARNING DO NOT USE 386 OR 286 INSTRUCTIONS IN THIS ROUTINE
;
;==============================================================================

PUBLIC LoaderINT21
LoaderINT21 PROC FAR

	pushf
	cmp	ah,40h
	jne	short NotXWrt
	cmp	bx,0001h
	je	short ResetDisp
	cmp	bx,0002h
	jne	short I21Dn
ResetDisp:
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	bp
	push	ds
	push	es
	mov	ax,0003h
	int	10h
	mov	ah,15
	int	10h
	cmp	al,3
	je	short NotMono
	mov	ax,0007h
	int	10h
NotMono:
	xor	ax,ax
	mov	ds,ax
	mov	ax,word ptr cs:[PrevINT21Vect.2]
	mov	word ptr ds:[(21h*4)+2],ax
	mov	ax,word ptr cs:[PrevINT21Vect]
	mov	word ptr ds:[(21h*4)],ax
	pop	es
	pop	ds
	pop	bp
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	popf
	push	word ptr cs:[PrevINT21Vect.2]
	push	word ptr cs:[PrevINT21Vect]
	mov	word ptr cs:[PrevINT21Vect.2],0
	mov	word ptr cs:[PrevINT21Vect],0
	ret

NotXWrt:
	cmp	ah,02h
	je	short ResetDisp
	cmp	ah,09h
	je	short ResetDisp
I21Dn:
	popf
	jmp	cs:[PrevINT21Vect]

LoaderINT21 ENDP

;******************************************************************************
;
;   ReleaseExtMemAtLoad
;
;   DESCRIPTION:    release all XMS blocks (called by ExitCode and by
;		    AllocateExtMem if not enough available memory)
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================
PUBLIC ReleaseExtMemAtLoad
ReleaseExtMemAtLoad PROC NEAR

	push	ds
	mov	ax, SEG DGROUP
	mov	ds, ax
	mov	eax, [XMScontrol]	; set _TEXT:Ld_XMS_Addr = DGROUP:XMScontrol
	mov	cs:[loaderData.Ld_XMS_Addr],eax
	test	[Cache_Flags], CF_Have_Handle
	jz	SHORT NoCache
	test	[Cache_Flags], CF_In_Free_List
	jnz	SHORT NoCache
	mov	dx, [Cache_XMS_Handle]
	CallXMS XMScontrol, DeallocateExt   ; free cache extended memory block
NoCache:
	and	[Cache_Flags], NOT(CF_Have_Handle)
	mov	ax, cs
	mov	ds, ax			; set ds = cs for real ReleaseExtMem
	call	ReleaseExtMem		; release all extended memory
	call	ReleaseUMBMem
	pop	ds
	ret

ReleaseExtMemAtLoad ENDP


;******************************************************************************
;
;   AllocateExtMem
;
;   DESCRIPTION:    Try to allocate extended memory for Win386
;		    by allocating all available extended memory blocks
;
;
;   ENTRY:
;
;   EXIT:	    ECX is total # of pages available
;		    sets XMScontrol for subsequent XMS calls
;
;   USES:	    AX, BX, ECX, EDX & and sets ES = DS
;
;   NOTE:	    Loader is aborted, if an error condition is detected and we
;		    don't return to the caller
;		    (possible errors:  no XMS driver or not enough memory
;		     available)
;
;==============================================================================
PUBLIC AllocateExtMem
AllocateExtMem PROC NEAR

	QueryXMS <short No_Himem>
	GetXMSctl_func
	mov	word ptr [XMScontrol], bx
	mov	word ptr cs:[loaderData.Ld_XMS_Addr], bx
	mov	word ptr [XMScontrol+2], es
	mov	word ptr cs:[loaderData.Ld_XMS_Addr.2], es
	mov	bx, ds
	mov	es, bx

	CallXMS XMScontrol, GetVersion
	mov	cs:[loaderData.Ld_XMS_Ver],ax
	cmp	ax, 0200h		;Q: correct XMS spec supported?
	jb	short No_Himem		;   N:

	CallXMS XMScontrol, QueryFreeExt
	or	ax, ax			;Q: all memory allocated?
	jnz	short Mem_Avail 	;  N: allocate it!
Low_Ext_Mem:
	Error	No_XMS_Memory_Avail	;  Y: error

No_Himem:
	Error	No_XMS_Driver

Mem_Avail:
	call	Alloc_Cache_Block	; Allocate block for cache

	xor	ecx, ecx
	push	ecx
ext_alloc_lp:
	call	AllocNextExtBlk 	; allocate handle & place in table
	jc	short ext_lp_exit
	mov	eax, ecx
	pop	ecx
	add	ecx, eax
	push	ecx
	jmp	short ext_alloc_lp

ext_lp_exit:
	pop	ecx			; ecx is total # of pages allocated
	mov	[next_tbl_entry], 0	; reset index for loading file, in
					; case we need more blocks
	call	Cache_Win386_File	; Now

	ret

AllocateExtMem ENDP


;******************************************************************************
;
;   Alloc_Cache_Block
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

Alloc_Cache_Block PROC NEAR

	pusha
    ;
    ; NOTE THAT OpenFile IS NOT USED HERE! We must open the "win386.exe"
    ;	specified by argv[0], not go grovelling around for it.
    ;
	mov	cx, ds
	lds	dx, [argv0]		; DS:DX points to file name
	mov	ax, 3D00h
	int	21h			; AX is open file handle
	mov	ds, cx
	mov	es, cx
	jnc	short VMM_opened
	push	ds
	push	es
	mov	ax, 5900h
	int	21h			; Extended error
	pop	es
	pop	ds
	mov	dx, OFFSET DGROUP:Win386_badFnF
	cmp	ax,2			; File Not found
	je	short ini_got_err2
	mov	dx, OFFSET DGROUP:Win386_badPnF
	cmp	ax,3			; Path Not found
	je	short ini_got_err2
	mov	dx, OFFSET DGROUP:Win386_badOF
	cmp	ax,4			; Too many open files
	je	short ini_got_err2
	mov	dx, OFFSET DGROUP:Win386_badAcc
	cmp	ax,5			; Access denied
	je	short ini_got_err2
	mov	dx, OFFSET DGROUP:Win386_badShr
	cmp	ax,32			; Sharing violation
	je	short ini_got_err2
	mov	dx, OFFSET DGROUP:Win386_badGen
ini_got_err2:
	xor	bx, bx			; No device name
	jmp	error_w_msg		; Can't run

VMM_opened:
	mov	[Win386_file], ax

	mov	bx, ax
	mov	ax, 4202h
	xor	cx, cx
	mov	dx, cx
	int	21h
	shl	edx, 10h
	mov	dx, ax
	mov	[Win386_File_Size], edx

	mov	ax, 4200h
	xor	cx, cx
	mov	dx, cx
	int	21h

	mov	edx, [Win386_File_Size]
	add	edx, 03FFh		; Round up to next Kb
	shr	edx, 10 		; Convert to Kbytes
	mov	cx,dx			; Save size in K

	CallXMS XMScontrol, AllocateExt
	or	ax, ax			;Q: Worked?
	jz	short ABC_Not_Enough_Mem

	mov	[Cache_XMS_Handle], dx
	mov	[Cache_XMS_Handle_Size], cx
	or	[Cache_Flags], CF_Have_Handle

ABC_Not_Enough_Mem:
	popa
	ret

Alloc_Cache_Block ENDP


;******************************************************************************
;
;   Cache_Win386_File
;
;   DESCRIPTION:
;
;   ENTRY:
;	ECX = Total number of pages of extended memory available
;
;   EXIT:
;
;   USES:
;
;==============================================================================

Cache_Win386_File PROC NEAR

	pusha

	test	[Cache_Flags], CF_Have_Handle
	jz	CWF_No_Can_Do

	%OUT Does this test make sense?
	mov	esi, [Win386_File_Size]
	shl	ecx, 12
	sub	ecx, esi
	shr	esi, 1
	cmp	ecx, esi
	jb	CWF_No_Can_Do

	mov	si, [Cache_EB_Pointer]
	mov	ecx, [si.EB_First]
	mov	[Cache_First_Page], ecx

	mov	dx, (Combined_Header_Off AND 0FFFFh)
	mov	cx, (Combined_Header_Off SHR 16)
	mov	ax, 4200h
	mov	bx, [Win386_file]
	int	21h

	mov	[Cache_File_Pointer], Combined_Header_Off

CWF_Read_File_Loop:
	mov	bx, [Win386_file]
	mov	dx, OFFSET DGROUP:LAST_OFF
	mov	cx, 8000h
	mov	ah, 3Fh
	int	21h
    %OUT JC ERROR!!!!
	movzx	eax, ax

	lea	si, [MoveBlkRec]
	add	eax, 11b			; Round to dword if last block
	and	eax, NOT 11b
	mov	[si.Len], eax
	mov	[si.SrcH], 0
	mov	WORD PTR [si.SrcOff], OFFSET DGROUP:LAST_OFF
	mov	WORD PTR [si.SrcOff+2], ds
	mov	dx, [Cache_XMS_Handle]
	mov	[si.DstH], dx
	mov	ecx, [Cache_File_Pointer]
	sub	ecx, Combined_Header_Off
	mov	[si.DstOff], ecx
	lea	ecx, [ecx+eax+Combined_Header_Off]
	mov	[Cache_File_Pointer], ecx

	CallXMS XMScontrol, MoveMemory	; copy the read block to high mem

%OUT Test for error

	cmp	ecx, [Win386_File_Size]
	jb	CWF_Read_File_Loop

CWF_File_Read:
	or	[Cache_Flags], CF_File_Read
	mov	[Cache_File_Pointer], 0

CWF_No_Can_Do:
	popa
	ret

Cache_Win386_File ENDP



;******************************************************************************
;
;   GetNextExtBlk
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:	    AX is next extended memory handle  (AX = 0, if end of list)
;
;   USES:	    EAX, Flags
;
;   NOTE:
;
;==============================================================================

PUBLIC GetNextExtBlk
GetNextExtBlk PROC NEAR

	push	esi
	push	edx

Too_Small:
	movzx	esi, [next_tbl_entry]
	xor	ax, ax			; Assume fail
	cmp	si, EMBTable_Size	;Q: end of table?
	jae	short get_mem_exit	;   Y: no mem
	shl	si, 1
	lea	esi,[esi][esi*4]	; next_tbl_entry * 10
.erre (SIZE ExtBlk_Struc) EQ 10
	mov	edx, [si+blkTable.EB_first] ; get first page
	mov	eax, [si+blkTable.EB_last]
	or	eax, eax		; Small block or unused block?
	jz	short SkipBlk		; Yes.
	sub	eax, edx
	inc	eax			; # of usable pages in the blk
	shl	eax, 12 		; convert to # of bytes
	mov	[blkSize], eax		; save
	mov	si, [next_tbl_entry]
	shl	si, 1
.erre (SIZE EMBhandle_table) EQ (2 * EMBTable_Size)
	mov	ax, cs:[si+EMBhandle_table]; get handle
	shr	si, 1
	inc	si
	mov	[next_tbl_entry], si
get_mem_exit:
	pop	edx
	pop	esi
	ret

SkipBlk:
	inc	[next_tbl_entry]
	jmp	short Too_Small

GetNextExtBlk ENDP

;******************************************************************************
;
;   GetBlkSpecs
;
;   DESCRIPTION:    get specifications of current blk
;
;   ENTRY:
;
;   EXIT:	    AX is blk's handle (0 if no current blk)
;		    BX is pointer to ExtBlkStruc entry for the blk in
;		       blkTable
;
;   USES:
;
;==============================================================================
PUBLIC GetBlkSpecs
GetBlkSpecs PROC NEAR

	xor	ax, ax			; Assume failure
	xor	bx, bx
	push	esi
	movzx	esi, [next_tbl_entry]	; index of next blk
	dec	si			; index of current blk
	jl	short no_cur_blk	; no current blk
	shl	si, 1
.erre (SIZE EMBhandle_table) EQ (2 * EMBTable_Size)
	mov	ax, cs:[si+EMBhandle_table]; get handle
	lea	bx, [blkTable][esi][esi*4]     ; next_tbl_entry * 10
.erre (SIZE ExtBlk_Struc) EQ 10
no_cur_blk:
	pop	esi
	ret

GetBlkSpecs ENDP


;******************************************************************************
;
;   AllocPage
;
;   DESCRIPTION:    get next available page of extended memory
;
;   ENTRY:	    nothing
;
;   EXIT:	    AX is Extended blk handle
;		    EBX is page #
;
;   USES:	    flags, AX, EBX
;
;   NOTE:	    Loader is aborted, if GetNextExtBlk returns a 0 handle
;		    and we don't return to the caller.  A 0 handle indicates
;		    that the list of available extended memory is empty, so
;		    we have run out of memory and can't satisfy the request.
;
;==============================================================================
PUBLIC	  AllocPage
AllocPage PROC NEAR

	push	ecx
	call	GetBlkSpecs
	or	ax, ax			;Q: a block assigned?
	jnz	short got_a_blk 	;   Y:
ap_next_blk:
	call	GetNextExtBlk		;   N: attempt to get one
	or	ax, ax			;Q: invalid blk (end of list)?
	jz	short mem_error 	;   Y: we're done
	call	GetBlkSpecs

got_a_blk:
	mov	ecx, [bx.EB_first]
	cmp	ecx, [bx.EB_last]	;Q: any usable pages?
	ja	ap_next_blk		;   N: attempt to get another blk

	inc	[bx.EB_first]		; store next available page #
	mov	ebx, ecx
	pop	ecx
	ret

mem_error:
	call	ReleaseExtMemAtLoad	; release all extended memory
	jmp	Low_Ext_Mem		; print message & exit

AllocPage ENDP

;******************************************************************************
;
;   PeekPages
;
;   DESCRIPTION:    Similar to AllocPage above, but just determines what the
;		    next 3 available pages of extended memory are and doesn't
;		    actually allocate any of them!  It is used to build
;		    the page directory before the page tables have been
;		    copied up to extended memory.
;
;   ENTRY:	    nothing
;
;   EXIT:	    IF Carry clear
;		      EAX is 1st page #
;		      EBX is 2nd page #
;		      ECX is 3rd page #
;		    ELSE Carry set - not enough pages left
;
;   USES:	    EAX, EBX, ECX, flags
;
;==============================================================================
PUBLIC PeekPages
PeekPages PROC NEAR

	push	edx
	push	esi
	push	[blkSize]		; save the global variables that
	push	[next_tbl_entry]	; GetNextExtBlk modifies, since we
					; want to modifiy their current settings
	xor	esi, esi		; assume none
	xor	edx, edx

	call	GetBlkSpecs
	or	ax, ax			;Q: a block assigned?
	jnz	short pp_got_a_blk	;   Y:
pp_next_blk:
	call	GetNextExtBlk		;   N: attempt to get one

	or	ax, ax			;Q: invalid blk (end of list)?
	jz	short pp_error		;   Y: we're done
	call	GetBlkSpecs

pp_got_a_blk:
	mov	ecx, [bx.EB_first]
	cmp	ecx, [bx.EB_last]	;Q: any usable pages?
	ja	pp_next_blk		;   N: attempt to get another blk

pp_fnd_another:
	or	esi, esi		;Q: all 3 found?
	jnz	short pp_exit		;   Y:
	mov	esi, edx
	mov	edx, ecx
	inc	ecx
	cmp	ecx, [bx.EB_last]	;Q: another usable page?
	ja	pp_next_blk		;   N:
	jmp	pp_fnd_another		;   Y:

pp_error:
	stc
	jmp	short pp_ret
pp_exit:
	mov	eax, esi		; eax = 1st
	mov	ebx, edx		; ebx = 2nd
					; ecx = 3rd
	clc
pp_ret:
	pop	[next_tbl_entry]	; restore original settings
	pop	[blkSize]
	pop	esi
	pop	edx
	ret

PeekPages ENDP

;******************************************************************************
;
;   GetHMAandA20
;
;   DESCRIPTION:    request HMA and save result status (whether Win386 owns HMA
;		    or not, so that we can free it when we exit)
;		    And count the A20 local enable count, for emulating XMS
;		    while in protected mode.
;
;   ENTRY:
;
;   EXIT:
;		    loaderData.win386_has_HMA and loaderData.A20_enable_cnt are
;		    set appropriately
;
;   USES:	    AX, BX, CX, DX
;
;==============================================================================
PUBLIC GetHMAandA20
GetHMAandA20 PROC NEAR

	mov	dx, 0FFFFh
	CallXMS XMScontrol, RequestHMA
	mov	cs:[loaderData.win386_has_HMA], al
    ;
    ; See if A20 is on or off. If ON need to count number of "ons" and pass
    ;	it up to protected mode
    ;
	CallXMS XMScontrol, QueryA20
	xor	bx, bx			; Assume its off
	or	al, al
	jz	short A20_disabled
    ;
    ; loop locally disabling A20, until it is actually disabled  (to count
    ;	enables)
    ;
	xor	cx, cx
da_lp:	CallXMS XMScontrol, LocalDisableA20
	inc	cx
	xor	bx,bx		    ; Assume bomb out (zero "ons" count)
	cmp	cx,1000h	    ; Reached RIDICULOUS value?
	ja	short A20_disabled  ; YES, give the hell up.....

	CallXMS XMScontrol, QueryA20
	or	al, al
	jnz	short da_lp

; redo the enables
	push	cx		    ; Save ons count
ea_lp:	CallXMS XMScontrol, LocalEnableA20
	loop	ea_lp
	pop	bx
A20_disabled:
	mov	cs:[loaderData.A20_enable_cnt], bx ; store current enable count
	ret

GetHMAandA20 ENDP

;******************************************************************************
;
;   AllocateUMBmem
;
;   DESCRIPTION:    allocate XMS UMB memory and evaluate it for use
;
;   ENTRY:	    None
;
;   EXIT:	    Fills in UMBhandleUsed_table, UMBhandleUsed_table_Sz and
;		    UMBhandleFree_Table
;
;   USES:	    Flags
;
;==============================================================================
PUBLIC AllocateUMBmem
AllocateUMBmem	PROC NEAR

	pushad
	mov	cx, UMBTable_Size
	xor	si,si
UMBGLoop:
	mov	dx,0FFFFh

	CallXMS XMScontrol, RequestUpperBlk

	cmp	bl,080h 		; Func not implemented
	je	short UMBDone
	cmp	bl,0B0h 		; Smaller UMB avail?
	jne	short UMBAnal		; No, finished with allocs

	CallXMS XMScontrol, RequestUpperBlk

	or	ax,ax
	jz	short UMBAnal		; Failed???? finished with allocs
	mov	cs:[UMBhandleUsed_table][si], bx
	mov	[UMBhandleUsed_table_Sz][si], dx
	inc	si
	inc	si
	loop	UMBGLoop
    ;
    ; Analyse the alloced UMBs and move those suitable for page
    ;	aligned regions into the UMBhandleFree_table
    ;
UMBAnal:
	mov	cx, UMBTable_Size
	mov	si, offset _TEXT:UMBhandleUsed_table
	mov	bx, offset DGROUP:UMBhandleFree_table
	mov	di, offset DGROUP:UMBhandleUsed_table_Sz
UMBAnalLp:
	movzx	eax, word ptr [di]
	shl	eax, 4			; Size in paras to size in bytes
	cmp	eax, P_SIZE		; Possible as page aligned region?
	jb	short UMBKeep		; No
	movzx	edx, word ptr cs:[si]
	shl	edx, 4			; Starting linear address
	add	eax, edx		; Byte after last byte of block
	shr	eax, 12 		; Page byte after last byte is in
	push	bx
	mov	bx, dx
	shr	edx, 12 		; Page region starts in
	test	bx, 0FFFh		; Starts on page boundary?
	jz	short UMPPStrt		; yes
	inc	edx			; No, page region starts on next page
UMPPStrt:
	pop	bx
	cmp	edx, eax		; Suitable for page region?
	jae	short UMBKeep		; Nope
    ;
    ; Move UMB which is suitable for page region into UMBhandleFree_table
    ;
	xor	dx, dx
	mov	word ptr [di],dx
	xor	dx, dx
	xchg	dx, word ptr cs:[si]
	mov	word ptr [bx],dx
UMBKeep:
	lea	si,[si+2]
	lea	di,[di+2]
	lea	bx,[bx+2]
	loop	UMBAnalLp
UMBDone:
	popad
	ret

AllocateUMBmem	ENDP

;******************************************************************************
;
;   AllocateDOSandSetUMBmem
;
;   DESCRIPTION:    allocate all of DOS memory and build a table for the Win386
;		    memory manager the table is a list of entries, each having
;		    2 words:
;
;			segment     dw
;			paragraphs  dw
;
;		    and is terminated with an entry of 0,0
;
;   ENTRY:	    [ES:DI] points to memory location available for building
;		    the table
;
;   EXIT:	    ES:DI -> next table location
;
;   USES:	    All but SEGS and BP
;
;==============================================================================
PUBLIC AllocateDOSandSetUMBmem
AllocateDOSandSetUMBmem PROC NEAR

	cld
	mov	eax, [ds_base]
	movzx	edi, di
	add	eax, edi		; linear address of dos memory table
	mov	[initData.dosMemory], eax

; find first paragraph above our arena

	mov	ax, cs:[loaderData.loader_arena]

	add	ax, 9			; this will be first usable paragraph
					; (starting at PSP_seg:80 - add 1 to
					;  get from arena to PSP_seg, then add
					;  8 to get to first paragraph)
					; NOTE: command line must be copied
					;	out before this is used!
	cld
	stosw				; this will be first entry in dosMemory
	mov	bx, ax
	add	ax, 0FFh
	movzx	ax, ah			; ax is now first usable page #
	mov	[initData.first_page], ax
	shl	ax, 2 * 4		; convert page # to a paragraph
	sub	ax, bx			; ax is # of paragraphs from first para
					; to first page
	stosw				; complete first entry in dosMemory table

; Unlink the high dos memory so this alloc loop allocates only low DOS memory

	test	[initData.ExtraFlgs],Ldr_EF_IsHighDOS
	jz	short alloc_Lp
	mov	ax,5803h
	xor	bx,bx			; Link out arenas
	int	21h
alloc_lp:
	mov	ah, 48h
	mov	bx, 0A000h		; attempt to allocate 640K
	mov	cx, bx
	int	21h
	jnc	short alloc_ok		; no problem  (this shouldn't happen)
					; if error, then bx = available size
	or	bx, bx
	jz	short SetLast		; no more memory to allocate
	mov	ah, 48h
	mov	cx, bx
	int	21h			; allocate largest available
	jc	short SetLast
alloc_ok:
	cld
	stosw				; [di++] = ax  (segment of memory)
	mov	ax, cx
	stosw				; [di++] = cx  (# of paragraphs)
	jmp	alloc_lp		; try again

SetLast:

; Add the high round area if any

	mov	ax,[HighRoundSeg]
	mov	cx,[HighRoundSz]
	jcxz	Free_UMBs
	cld
	stosw				; [di++] = ax  (segment of memory)
	mov	ax, cx
	stosw				; [di++] = cx  (# of paragraphs)

; Free the UMBs which were suitable for page aligned regions

Free_UMBs:
	mov	cx, UMBTable_Size
	xor	bx, bx
Free_UMBLp:
	push	cx
	push	bx
	xor	dx,dx
	xchg	dx, [UMBhandleFree_table][bx]
	or	dx,dx
	jz	short UMBFrSkpIt

	CallXMS XMScontrol, ReleaseUpperBlk

UMBFrSkpIt:
	pop	bx
	pop	cx
	lea	bx,[bx+2]
	loop	Free_UMBLp

; Add the UMBs which were not suitable for page aligned regions to the low
;   region list

	mov	cx, UMBTable_Size
	xor	bx, bx
Set_alloc_UMBLp:
	push	cx
	mov	cx, [UMBhandleUsed_table_Sz][bx]
	jcxz	UMBSkpIt
	mov	ax, cs:[UMBhandleUsed_table][bx]
	cld
	stosw				; [di++] = ax  (segment of memory)
	mov	ax, cx
	stosw				; [di++] = cx  (# of paragraphs)
UMBSkpIt:
	pop	cx
	lea	bx,[bx+2]
	loop	Set_alloc_UMBLp

	xor	ax, ax
	cld
	stosw				; terminate table with 0,0 entry
	stosw
;
; Set address of Hi DOS region list
;
	mov	eax, [ds_base]
	movzx	edi, di
	add	eax, edi		; linear address of Hi dos memory table
	mov	[initData.dosHiMemory], eax
;
; link the high dos memory back in and allocate that. We don't do anything
;   with this memory besides allocate it, it is up to the DOSMGR device
;   to process this list and figure out what to do with the blocks later
;   on after we get into protected mode.
;
alloc_HiDos:
	test	[initData.ExtraFlgs],Ldr_EF_IsHighDOS
	jz	short NoHiDos
	mov	ax,5803h
	xor	bx,bx
	inc	bx			; Link in arenas
	stc
	int	21h
	jc	short NoHiDos
	xor	si,si
alloc_HiDosLp:
	mov	ah, 48h
	mov	bx, 0A000h		; attempt to allocate 640K
	mov	cx, bx
	int	21h
	jnc	short takehidos 	; no problem  (this shouldn't happen)
					; if error, then bx = available size
	or	bx, bx
	jz	short NoHiDos		; no more memory to allocate
	mov	ah, 48h
	mov	cx, bx
	int	21h			; allocate largest available
	jc	short NoHiDos		; This shouldn't happen
takehidos:
	cld
	stosw				; [di++] = ax  (segment of memory)
	mov	ax, cx
	stosw				; [di++] = cx  (# of paragraphs)
	jmp	short alloc_HiDosLp

NoHiDos:
	xor	ax, ax
	cld
	stosw				; terminate table with 0,0 entry
	stosw
	ret

AllocateDOSandSetUMBmem ENDP


;******************************************************************************
;
;   BuildRegionList
;
;   DESCRIPTION:    build an extended memory table for the memory manager
;
;   ENTRY:	    [ES:DI] points to memory location available for building
;		    the table
;
;   EXIT:
;
;   USES:
;
;==============================================================================
PUBLIC BuildRegionList
BuildRegionList PROC NEAR

	movzx	edi, di
	mov	eax, [ds_base]
	add	eax, edi
	mov	[initData.extMemory], eax
	jmp	short cur_blk		; done the current blk first

region_lp:
	call	GetNextExtBlk		; get new blk handle
	or	ax, ax			;Q: invalid blk (end of list)?
	jz	short region_end	;   Y: we're done
cur_blk:
	call	GetBlkSpecs
	mov	eax, [bx.EB_first]
	mov	ecx, [bx.EB_last]
	cmp	eax, ecx		;Q: first page >= last page
	ja	region_lp		;   N: skip blk
storeblk:
	cld
.erre MR_First EQ 0
.erre MR_Last  EQ 4
.erre (SIZE MR_First) EQ 4
.erre (SIZE MR_Last)  EQ 4
.erre (SIZE Mem_Region_struc) EQ (2*4)
	stosd				; [di++] = ax  first page
	mov	eax, ecx
	stosd				; [di++] = cx  last page
	jmp	region_lp

region_end:
	xor	eax, eax
	cld
	stosd				; end list with two 0's
	stosd
	ret

BuildRegionList ENDP


;******************************************************************************
;   _cpu_type - return type of processor (386/486 vs. 8088/86/286).
;	This routine relies on Intel-approved code that takes advantage
;	of the documented behavior of the high nibble of the flag word
;	in the REAL MODE of the various processors.  The MSB (bit 15)
;	is always a one on the 8086 and 8088 and a zero on the 286 and
;	386/486.  Bit 14 (NT flag) and bits 13/12 (IOPL bit field) are
;	always zero on the 286, but can be set on the 386.
;
;	For future compatibility of this test, it is strongly recommended
;	that this specific instruction sequence be used.  The exit codes
;	can of course be changed to fit a particular need.
;
;	CALLABLE FROM REAL MODE ONLY - near ROUTINE
;
;	this routine was stolen from EMM/386 source code
;
;   ENTRY:  (none)
;   EXIT:   NZ = 386/486
;		 Carry Set
;		    386
;		 Carry Clear
;		    >= 486
;	    ZR = 8088/86/286
;   USED:   ax
;   STACK:  6 bytes
;------------------------------------------------------------------------------
PUBLIC _cpu_type
_cpu_type	proc	near
	pushf				; save entry flags
;
	xor	ax, ax			; 0000 into AX
	push	ax
	popf				; try to put that in the flags
	pushf
	pop	ax			; look at what really went into flags
	test	ax, 08000h		;Q: was high bit set ?
	jnz	short IsNot386_exit	;  Y: 8086/8088
	mov	ax, 07000h		;  N: try to set the NT/IOPL bits
	push	ax
	popf				;      ... in the flags
	sti				; (for VDMM/IOPL0)
	pushf
	pop	ax			; look at actual flags
	popf				; restore entry flags
	test	ax, 07000h		; Q: any high bits set ?
	jz	short IsNot386_exit2	;   N: 80286
    ;
    ; 386 or 486? See if we can set the AC (Alignment check) bit in Eflags
    ;	Need to insure stack is DWORD aligned for this to work properly
    ;
	push	cx
	xor	cx,cx			; Assume stack aligned
	mov	ax,sp
	and	ax,000011B
	jz	short NoStkAdj		; Stack is aligned
	mov	cx,ax			; set "pop" count
	sub	sp,ax			; Move to DWORD aligned
NoStkAdj:
	pushfd				; save entry flags (DWORD)
	push	dword ptr 40000h	; AC bit
	popfd
	pushfd
	pop	eax
	popfd				; Recover entry flags (DWORD)
	test	eax,40000h		; Did AC bit set?
	jnz	short cpu_is_486	; Yes, 486
	inc	ax			; Make AX non-zero
	add	sp,cx			; pop off alignment bytes
	pop	cx			; Entry cx
	or	ax,ax			; Set NZ
	stc				; Set carry, 386
	ret

cpu_is_486:
	add	sp,cx			; pop off alignment bytes
	pop	cx			; Entry cx
	or	eax,eax 		; Know this is not zero, clears carry
	ret

IsNot386_exit:
	popf				; restore flags
IsNot386_exit2:
	xor	ax, ax			; ax <-- 0, so set ZR
	ret

_cpu_type	endp

;******************************************************************************
;   Chk_Win386_Present - Check to see if Win386 is already installed
;
;   ENTRY:  (none)
;   EXIT:   NZ = Win386 already installed
;	    ZR = Win386 not installed yet
;   USED:   (flags)
;
;   NOTE: don't use 386 or 286 instructions since this can be executed on
;	  a 286 or 8086.
;------------------------------------------------------------------------------
PUBLIC Chk_Win386_Present
Chk_Win386_Present proc    near

	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	bp
	push	es
	push	ds

	W386INT2F W386_Get_Version
	or	al, al			; Set result flags
	jz	short CWPexit		; Not in.
	cmp	al, 80h 		; Is this HIMEM.sys ??????
	jne	short CWPexit
	Error	No_XMS_Driver		; Invalid XMS driver!

CWPexit:
	pop	ds
	pop	es
	pop	bp
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret

Chk_Win386_Present endp


;******************************************************************************
;
;   CheckStepping
;
;   DESCRIPTION:
;	This routine takes advantage of the fact that the bit INSERT and
;	EXTRACT instructions that existed in B0 and earlier versions of the
;	386 were removed in the B1 stepping.  When executed on the B1, INSERT
;	and EXTRACT cause an INT 6 (invalid opcode) exception.	This routine
;	can therefore discriminate between B1/later 386s and B0/earlier 386s.
;	It is intended to be used in sequence with other checks to determine
;	processor stepping by exercising specific bugs found in specific
;	steppings of the 386.
;
;
;   ENTRY:  REAL MODE on 386 processor (386 CPU already verified)
;
;   EXIT:   AX = B0, if B0 or prior
;	    AX = B1, if B1 or later
;	    (more steps may be added in later...)
;
;   USES:   FLAGS
;
;==============================================================================

PUBLIC CheckStepping
CheckStepping proc near

	push	bx
	push	cx
	push	dx

	mov	ax, 3506h		; save old INT 6
	int	21h
	mov	ax, es
	shl	eax, 16
	mov	ax, bx
	push	eax

	push	ds
	mov	dx, OFFSET _TEXT:int6	; set new int 6 handler as cs:int6
	mov	bx, cs
	mov	ds, bx			; DS = CS
	mov	ax, 2506h
	int	21h
	pop	ds

;
;   Attempt execution of Extract Bit String instruction.  Execution on
;   B0 or earlier with length (CL) = 0 will return 0 into the destination
;   (CX in this case).	Execution on B1 or later will fail and dummy INT 6
;   handler will return execution to the instruction following the XBTS.
;   CX will remain unchanged in this case.
;
	xor	ax, ax
	mov	dx, ax
	mov	cx, 0FF00h		; Extract length (CL)=0, CX=non-zero
	db	0Fh, 0A6h, 0CAh 	; XBTS CX, DX, AX, CL

	pop	eax
	mov	dx, ax
	shr	eax, 16
	push	ds			; restore int 6 vector
	mov	ds, ax
	mov	ax, 2506h
	int	21h
	pop	ds

	mov	ax, 0B0h
	or	cx, cx			; Q: CX = 0?
	jz	short ib_exit		;   Y: B0 or earlier
	inc	ax			;   N: B1 or later
ib_exit:
	pop	dx
	pop	cx
	pop	bx
	ret

;
;   Temporary INT 6 handler - assumes the cause of the exception was the
;   attempted execution of an XTBS instruction.
;
int6:
	push	bp
	mov	bp,sp
	add	word ptr [bp+2],3	; bump IP past faulting instruction
	pop	bp
	iret				; *** RETURN ***

CheckStepping endp


;******************************************************************************
;
;   CheckMult32
;
;   DESCRIPTION:    Check the 386 32-bit MULtiply instruction.	And display
;		    a warning message if the CPU fails.
;
;   ENTRY:	    REAL MODE
;
;   EXIT:	    nothing
;
;   USES:	    nothing
;
;==============================================================================

;
;   Patterns for 32-bit multiply test
;
multiplier	equ	00000081h	; multiplier
multiplicand	equ	0417A000h	; multiplicand
goodhi		equ	00000002h	; correct product (high order)
goodlo		equ	0FE7A000h	; correct product (low order)


PUBLIC CheckMult32
CheckMult32 proc near

	xor	cx, cx			; 64K times is a nice round number
mt_loop:
	mov	ebx, multiplier
	mov	eax, multiplicand

	mul	ebx

	cmp	edx, goodhi		; Q: high order answer OK ?
	jne	SHORT mt_fail		;   N: exit with error
	cmp	eax, goodlo		; Q: low order answer OK ?
	jne	SHORT mt_fail		;   N: exit with error
	loop	mt_loop 		;   Y: PASSED, loop to try again
	ret

mt_fail:
	Warning Mult32_Failed
	mov	ah, 08h 		; Keyboard input w/o echo
	int	21h			; Wait for a key
	mov	ah, 09h
	mov	dx, OFFSET DGROUP:CRLF
	int	21h
	ret				; Continue anyway
CheckMult32 endp

;******************************************************************************
;   mulproc - 32-bit multiply pattern test.  The supplied pattern
;   values must be used for consistent results.
;
;   ENTRY:  (none)
;   EXIT:   AX = 0 if passed, <> 0 if failed
;   USED:   EAX, EBX, EDX
;   STACK:  2 bytes
;------------------------------------------------------------------------------

PUBLIC mulproc
mulproc proc	near
	pushf
	cli				; disable ints (OS/2 may destroy hi reg)

	mov	ebx, [multiplier]
	mov	eax, [multiplicand]

	mul	ebx

	cmp	edx, [goodhi]		; Q: high order answer OK ?
	jne	SHORT mp_fail		;   N: exit with error
	cmp	eax, [goodlo]		; Q: low order answer OK ?
	je	SHORT mp_pass		;   Y: good answer, exit...
					;   N: exit with error
mp_fail:
	mov	ax, 0FFh		; set 'fail' return code
	jmp	short mp_exit		; and exit

mp_pass:
	xor	ax, ax			; set 'pass' return code

mp_exit:
	popf
	ret				; *** RETURN ***
mulproc endp


IFDEF DEBUG
PUBLIC Out_String
;
; ES:SI points to nul terminated string
;
PUBLIC Out_String
Out_String PROC NEAR

	cmp	cs:[debugdd_entry], 1	;Q: driver debugger available?
	je	SHORT os_no_deb 	;   N:
	jl	SHORT os_use_int68	;   N: use int 68h interface
	cld
	xor	al, al
	mov	cx, -1
	mov	di, si
	repne	scasb
	mov	cx, di
	sub	cx, si
	dec	cx

	mov	ax, DGROUP
	mov	ds, ax
	mov	dx, OFFSET DGROUP:debugdd_name
	mov	ax, 3DC2h		; open debugger device
	int	21h
	mov	bx, ax
	mov	ax, es
	mov	ds, ax
	mov	dx, si			; ds:dx -> string to print
	mov	ah, 40h
	int	21h
	mov	ah, 3Eh 		; close file
	int	21h
	ret

os_use_int68:
	push	esi
	movzx	esi, si
	mov	ah,52h
	int	68h
	pop	esi
os_no_deb:
	ret
Out_String ENDP
ENDIF


PUBLIC CallDebugger
CallDebugger PROC NEAR

	cmp	cs:[debugdd_entry], 1	;Q: driver debugger available?
	je	SHORT no_debugger	;   N:
	jl	SHORT use_int68 	;   N: use int 68h interface
	call	cs:[debugdd_entry]	;   Y:
	ret

use_int68:
	int	68h
no_debugger:
	ret

CallDebugger ENDP


;******************************************************************************
;
;   PrepareDebugger
;
;   DESCRIPTION:    Init IDT for PMode Debugger
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;   PRESERVES:	    SI, ES
;
;==============================================================================
PUBLIC PrepareDebugger
PrepareDebugger PROC NEAR

	push	si
	push	es

;------------------------------------------------------------------------------
;
; calculate linear address of temporary IDT
;
	call	Init_IDT		; setup temporary IDT
	mov	edi, OFFSET DGROUP:IDTstart
	mov	ax, ds
	movzx	eax, ax
	shl	eax, 4
	mov	[ds_base], eax
	add	eax, edi
	mov	[idt_base], eax 	; calc & store linear adr of IDT

;------------------------------------------------------------------------------
;
; init Debugger for protected mode operation
;
	mov	ax, 3D00h
	mov	dx, OFFSET DGROUP:debugdd_name	;ds:dx->db '$DebugDD',0
	int	21h
	jc	short no_debdd
	mov	bx, ax
	mov	ax, 440Ch
	mov	cx, 3001h
	push	ds
	mov	dx, cs
	mov	ds, dx
	mov	dx, OFFSET debugdd_entry ;ds:dx->dd ?
	int	21h
	pop	ds
	mov	ah, 3Eh
	int	21h
	Trace_Out 'Debugger device driver found'
	cmp	cs:[debugdd_entry], 0
	jz	short no_debdd
	jmp	short test_deb

no_debdd:
	push	es
	mov	ax, 3568h		; get Debugger int vector  (68h)
	int	21h
	mov	ax, es
	pop	es
	or	ax, bx			;Q: non-zero vector?
	jz	short no_Deb		;  N: zero initIDT, and skip
	mov	byte ptr cs:[debugdd_entry], 0 ; flag INT 68h debugger

test_deb:
	mov	ah, 43h 		; call to get version verification
	call	CallDebugger
	cmp	ax, Deb386id		;Q: Deb386 ID returned?
	je	short Init_Deb		;  Y: call to init it!
					;  N: zero initIDT, and skip

no_Deb: xor	edi, edi
	mov	dword ptr [initData.initIDT], edi   ; plug initIDT with 0:0
	mov	word ptr [initData.initIDT+4], di
	inc	edi
	mov	cs:[debugdd_entry], edi ; flag no debugger
	jmp	short Deb_chk_exit

Init_Deb:

IFDEF DEBUG
	push	di
	mov	ax, 5010h
	xor	bx, bx
	mov	cx, cs
	mov	di, OFFSET DGROUP:loader_name
	call	CallDebugger

	mov	ax, 5011h
	mov	bx, ds
	mov	cx, cs
	sub	bx, cx
	mov	cx, ds
	call	CallDebugger
	pop	 di
ENDIF

	push	ds
	mov	ax, cs			; ds = cs
	mov	ds, ax
	mov	si, OFFSET _TEXT:GDTstart
	mov	ax, 4400h		; initialize Debugger for protected mode
IFDEF DEBUG
	inc	ax			; indicate that this is a debugging
					; version of Win386
ENDIF
					; ds:si points to GDT
					; es:di points to IDT
	mov	bx, VMM_DSEL		; bx is VMM data selector, which
					;   gives access to first 256Mb of
					;   linear address space
	mov	cx, First_Deb_Sel	; cx is first Debugger usable selector
					; table entries
					;    (4 selectors are reserved)
	push	dx
	mov	dx, GDT_SEL		; GDT selector
	call	CallDebugger
	pop	dx
	pop	ds			; restore ds
	mov	dword ptr [initData.initIDT], edi
	mov	word ptr [initData.initIDT+4], es

Deb_chk_exit:
	pop	es
	pop	si
	ret

PrepareDebugger ENDP


;******************************************************************************
;******************************************************************************
;******************************************************************************
;
;  Error handling:
;
;
;   WARNING WARNING WARNING DO NOT USE 386 OR 286 INSTRUCTIONS HERE!!!!!!!!!!
;
;------------------------------------------------------------------------------

PUBLIC show_dev_name
show_dev_name PROC NEAR 	; NO 386/286 INSTRUCTIONS!!!!!!
	push	dx
	push	di
	push	ds
	push	es
	mov	ax, SEG DGROUP
	mov	ds, ax
	les	di, dword ptr [bx]
	lds	dx, dword ptr [bx]
	cld
	xor	al, al
	mov	cx, 0FFFFh
	repne	scasb
	dec	di
	mov	byte ptr [di], '$'
	mov	ah, 9
	int	21h
	mov	byte ptr [di], 0
	mov	ax, SEG DGROUP
	mov	ds, ax
	mov	dx, OFFSET DGROUP:CRLF
	mov	ah, 09h
	int	21h
	pop	es
	pop	ds
	pop	di
	pop	dx
	ret
show_dev_name ENDP

error_w_msg:			; NO 386/286 INSTRUCTIONS!!!!!!
	mov	ah, 9		; print error message
	int	21h
	or	bx, bx		;Q: name to print?
	jz	short error_exit;   N:
	call	show_dev_name

error_exit:			; NO 386/286 INSTRUCTIONS!!!!!!
	xor	si,si		; Int 21s OK
	call	LoadErrorCleanUp

	mov	ax, 4CFFh	; exit to DOS with error
	int	21h


;
; SI is flag that indicates whether any INT 21s are allowed
;   != 0 NO int 21s
;   == 0 int 21s OK
;
PUBLIC LoadErrorCleanUp
LoadErrorCleanUp PROC NEAR	; NO 386/286 INSTRUCTIONS!!!!!!

	xor	ax,ax
	xor	cx,cx
	xchg	ax,word ptr cs:[PrevINT21Vect.2]
	xchg	cx,word ptr cs:[PrevINT21Vect]
	mov	dx,ax
	or	dx,cx
	jz	short No21Reset2
	push	ds
	xor	dx,dx
	mov	ds,dx
	mov	word ptr ds:[(21h*4)+2],ax
	mov	word ptr ds:[(21h*4)],cx
	pop	ds
No21Reset2:
	cmp	cs:[EMBhandle_table], 0    ;Q: XMS allocated?
	jz	short no_xms_to_free	;   N:
	push	si
	call	ReleaseExtMemAtLoad	;   Y: free it all
	pop	si
no_xms_to_free:
	or	si,si
	jnz	short NoSmartReset
	cmp	cs:[SMRTDRVDelta.SD_I_W_GS_Size],0
	je	short NoSmartReset
	push	ds
	push	cs
	pop	ds
ASSUME	DS:_TEXT
	mov	dx,offset _TEXT:SMRTDRVName
	mov	ax,3D02h
	int	21h
	jc	short NoSmartResetP
	mov	bx,ax
	mov	[SMRTDRVDelta.SD_I_W_FuncGS],SD_IOCTL_WR_Grow_Cache
	mov	dx,offset _TEXT:SMRTDRVDelta
	mov	cx,SIZE SD_IOCTL_WR_GrwShrk
	mov	ax,4403h
	int	21h
	mov	ax,3E00H
	int	21h
NoSmartResetP:
	pop	ds
ASSUME	CS:_TEXT, DS:DGROUP, ES:DGROUP
NoSmartReset:
	test	[initData.ExtraFlgs], Ldr_EF_IsHighDOS
	jz	short NoHiDosFix
	test	[initData.ExtraFlgs], Ldr_EF_HiDOSLinked
	jnz	short NoHiDosFix
    ;
    ; Link the Hi DOS arenas back out.
    ;
	mov	ax,5803h
	xor	bx,bx			; Link out arenas
	int	21h
NoHiDosFix:
	cmp	cs:[DidStartupINT2f],0	; Should we send Exit Bcast?
	je	short SkipExitBcast	; NO
	xor	dx,dx			; dx = 0, WIN386 exit

	W386INT2F W386_Exit

SkipExitBcast:
	ret

LoadErrorCleanUp ENDP

SetSwapFileExec PROC NEAR

	mov	dx,offset DGROUP:PermProgName
	mov	bx,offset DGROUP:PermProgBuf
	call	Openfile
	jc	NoPermProg
	mov	bx,ax
	mov	ax,3E00h
	int	21h
	clc
NoPermProg:
	ret

SetSwapFileExec ENDP

IFDEF	DBCS

;******************************************************************************
;
;   Create_DBCS_Table
;
;   DESCRIPTION:    Subroutine to create DBCS leading byte table 
;
;   ENTRY:
;	NONE
;
;	WARNING DANGER: THIS ROUTINE IS CALLED BEFORE THE 386 PROCESSOR CHECK.
;	    NO 386 INSTRUCTIONS MAY BE USED.
;	    ALL CONDITIONAL JUMPS MUST BE SHORT!
;
;   EXIT:
;	NONE
;
;   USES:
;	Flags
;
;==============================================================================
PUBLIC	Create_DBCS_Table
Create_DBCS_Table	proc	near
	push	ax
	push	si
	push	di
	push	ds
	push	es
	sub	sp,30h

	lea	di,[initData.IDBCS_Table]
	push	ds
	pop	es
	cmp	[initData.DOSminor],20
	jae	short CBTOk
	mov	ax,3800h		; Get Country Info.
	xor	bx,bx			; INIT BX in case call 38 gags.
	mov	dx,sp
	int	21h
	cmp	bx,81			; 81 is Japan
	jne	short CBTNoJpn
	lea	si,DBCS_Table_Japanese
	jmp	short CBTLp1
CBTNoJpn:
	cmp	bx,82			; 82 is Korea
	jne	short CBTNoKrn
	lea	si,DBCS_Table_Korean
	jmp	short CBTLp1
CBTNoKrn:
;	cmp	bx,86			; 86 is Chinese (simplified)
	cmp	bx,88			;               (traditional)
	jne	short CBTExit
	lea	si,DBCS_Table_Chinese
	jmp	short CBTLp1
CBTOk:
	mov	ax,6300h		; Get Lead Byte Table
	int	21h
	cld
CBTLp1:
	lodsw
	stosw
	or	ax,ax
	jnz	short CBTLp1

CBTExit:
	add	sp,30h
	pop	es
	pop	ds
	pop	di
	pop	si
	pop	ax
	ret

Create_DBCS_Table	endp

;******************************************************************************
;
;   Test_DBCS_Lead_Byte
;
;   DESCRIPTION:
;	This service tests to see if the given value is in the legal range of
;	lead byte.
;
;   ENTRY:
;	AX = value to test
;
;   EXIT:
;	If Carry set
;		value is NOT in the legal range
;	else
;		value is in the legal range
;
;   USES:
;	Flags
;
;==============================================================================
PUBLIC	Test_DBCS_Lead_Byte
Test_DBCS_Lead_Byte	proc	near

	push	si
	push	ds

	mov	si,SEG DGROUP
	mov	ds,si
	lea	si,[initData.IDBCS_Table]
Vector_defined:
	cmp	word ptr [si],0
	jz	short not_lead
	cmp	al,[si]
	jc	short skip_next
	cmp	al,[si+1]
	ja	short skip_next
	jmp	short is_lead
skip_next:
	add	si,2
	jmp	short Vector_defined

not_lead:
	stc
	jmp	short test_done
is_lead:
	clc
test_done:
	pop	ds
	pop	si
	ret

Test_DBCS_Lead_Byte	endp

ENDIF	; DBCS

;
;
;   END WARNING DO NOT USE 386 OR 286 INSTRUCTIONS HERE!!!!!!!!!!
;
;------------------------------------------------------------------------------

;******************************************************************************
;******************************************************************************
;******************************************************************************
;
; main entry point for loader
;
;   WARNING WARNING DO NOT USE 386 OR 286 INSTRUCTIONS HERE!!!!!!!!!!
;
;==============================================================================

PUBLIC Start
Start	PROC	NEAR

	cld
	mov	bx, es
	dec	bx
	mov	cs:[loaderData.loader_arena], bx  ; save DOS memory arena
	mov	ax, SEG DGROUP
	mov	ds, ax
	mov	ss, ax
	mov	sp, OFFSET DGROUP:stk
	mov	ax, word ptr es:[2]
	mov	[Limit_seg],ax
	mov	ax, es:[2Ch]
	mov	[env_seg], ax

    ; The INT 23 and INT 24 handlers rely on DOS 3 behavior so we need to
    ;	check DOS version to make sure it's at least 3 before setting
    ;	the vectors
    ;
    ; check for valid DOS version 3 <= v < 10

	mov	ax, 3000h
	int	21h			; get DOS version
	cmp	al, 3			;Q: major version greater than 3
	jb	short bad_version
	cmp	al, 10			;Q: major version less than 10
	jb	short DOS_ok		;  Y:
bad_version:				;  N: error!
	Error	Illegal_DOS_Version

DOS_ok:
	mov	[initData.DOSmajor], al
	mov	[initData.DOSminor], ah
	mov	[initData.OEMid], bh
IFDEF	DBCS
	call	Create_DBCS_Table
ENDIF	; DBCS
    ;
    ; Now set the int 23 and int 24 vectors to the loader ones
    ;
	mov	ax,3523h
	int	21h
	mov	word ptr [initData.TrueINT23Vect],bx
	mov	word ptr [initData.TrueINT23Vect+2],es
	mov	ax,3524h
	int	21h
	mov	word ptr [initData.TrueINT24Vect],bx
	mov	word ptr [initData.TrueINT24Vect+2],es
	mov	word ptr cs:[PrevINT24Vect],bx
	mov	word ptr cs:[PrevINT24Vect+2],es
	mov	ax,3521h
	int	21h
	mov	word ptr cs:[PrevINT21Vect],bx
	mov	word ptr cs:[PrevINT21Vect+2],es
	push	ds
	push	cs
	pop	ds
	mov	dx,offset _TEXT:LoaderINT23
	mov	ax,2523h
	int	21h
	mov	dx,offset _TEXT:LoaderINT24
	mov	ax,2524h
	int	21h
	mov	dx,offset _TEXT:LoaderINT21
	mov	ax,2521h
	int	21h
	pop	ds

;------------------------------------------------------------------------------
;
; broadcast startup INT 2Fh
;
	call	Chk_Win386_Present	;Q: Is Win386 already installed?
	jz	short not_W3861 	;  N: cont
	Error	Already_in_Win386	;  Y: Can't run WIN386 again

not_W3861:
;------------------------------------------------------------------------------
;
; Patch those MMGRs
;
	call	CheckPatchQEMM
	jnc	short MMGRPDone
	call	CheckPatch386Max
MMGRPDone:
	push	ds
	xor	bx, bx
	mov	cx, bx
	mov	dx, bx			; dx = 0 means WIN386 starting
	mov	si, bx
	mov	di, DDK_version
	mov	es, bx
	mov	ds, bx
	inc	cs:[DidStartupINT2f]	; Flag that we did startup Bcast

	W386INT2F W386_Startup

	mov	word ptr cs:[VM_Switch_Call],si
	mov	word ptr cs:[VM_Switch_Call.2],ds
	pop	ds
	or	cx, cx
	jz	short startup_ok
	Error				; terminating device is responsible
					; for displaying error message!

startup_ok:
	mov	word ptr [info_chain], bx
	mov	word ptr [info_chain+2], es

;------------------------------------------------------------------------------
; SYSTEM CHECKS
;
; check for 386

	call	_cpu_type		;Q: 386/486 processor?
	jnz	short valid_386 	;  Y: cont
	Error	Not_386 		;  N: print message & stop

;------------------------------------------------------------------------------
;
;   END WARNING DO NOT USE 386 OR 286 INSTRUCTIONS HERE!!!!!!!!!!
;
;    We have performed the CPU type tests and now know we're on a 386
;
;==============================================================================

valid_386:
	jc	short DoStepChk
	or	[initData.ExtraFlgs],Ldr_EF_80486
	jmp	short step_ok		;No stepping check on 486

DoStepChk:
    ;
    ; We DO NOT perform the stepping check if we are in virtual mode
    ;	because the stepping check executes an invalid opcode. Virtual
    ;	mode managers get very upset about this.
    ;
	smsw	ax
	test	ax, 00000001b		;Q: running in protected mode?
	jz	short YesStepChk	;  N: Do stepping check
	or	[initData.ExtraFlgs],Ldr_EF_LdInV86 ; Set load in V86 mode
	jmp	short step_ok		;  Skip stepping check in V86 mode

YesStepChk:
	call	CheckStepping
	cmp	ax, 0B1h		;Q: B1 or later?
	jae	short step_ok		;  Y:
	Error	Illegal_B0_Stepping	;  N: print error & exit

step_ok:

; Check if this is one of the "flakey multiply" 386 chips (early B1s)

	call	CheckMult32

; Check if WIN386.EXE was loaded high. This is an error.

	mov	ax,5800h
	stc
	int	21h
	jc	short NotLdHigh
	test	al,10000000b		; Q: Loaded high?
	jz	short NotLdHigh 	;  N: Ok
	Error	Illegal_LdHigh		;  Y: print error & exit

NotLdHigh:

; Some LIMulators have their own "high DOS" int 21 API which is not
; compatible with DOS 5.00 because the INT 21h functionality doesn't live
; through the disable of the LIMulator we do later.

	test	cs:[loaderData.Exit_Flags],EF_LIMuLdHi
	jnz	short NoHighUMBs

; Set whether the high dos arenas were linked in when we started

	mov	ax,5802h
	stc
	int	21h
	jc	short NoHighUMBs
	or	al,al
	jz	short NotHighLink
	or	cs:[loaderData.Exit_Flags], EF_RestHDOSLnk
	or	[initData.ExtraFlgs], Ldr_EF_HiDOSLinked
	or	[initData.ExtraFlgs], Ldr_EF_IsHighDOS
NotHighLink:

; For the next step we want the high arenas linked in. This call also
;   allows us to check if there are any high dos arenas

	test	[initData.ExtraFlgs],Ldr_EF_HiDOSLinked
	jnz	short NoHighUMBs
	mov	ax,5803h
	xor	bx,bx
	inc	bx			; Link in arenas
	int	21h
	jc	short NoHighUMBs	; No high DOS arenas
	or	[initData.ExtraFlgs],Ldr_EF_IsHighDOS
NoHighUMBs:

; Set Next_Arena if WIN386 arena is not last

	mov	es, cs:[loaderData.loader_arena] ; es points to arena
	xor	si, si
	cmp	es:[si.arena_signature], arena_signature_end
	je	short NoNxtAr
	mov	ax, es
	add	ax, es:[si.arena_size]
	inc	ax
	mov	[InitData.Next_Arena],ax
NoNxtAr:

; get system equipment flags

	xor	eax,eax
	int	11h
	mov	[initData.SysEquipFlags], eax

; get system descriptor pointer, save as segment:offset for now

	stc			    ; set carry in case BIOS doesn't modify it!
	mov	ah, 0C0h
	int	15h
	jc	short no_sys_desc
	or	ah, ah		    ;Q: valid table ptr
	jnz	short no_sys_desc   ;	N:
    ;
    ; The system info may be in a "volatile" buffer which is remapped by a
    ;	LIM\UMBulator. To work properly we have to copy this info into
    ;	our own buffer.
    ;
	mov	word ptr [initData.SysDescPtrVal], bx
	mov	word ptr [initData.SysDescPtrVal+2], es
	push	es
	push	ds
	pop	es
	pop	ds
	lea	di,[initData.SysDescCpy]
	mov	si,bx
	cld
	lodsw
	stosw
	mov	cx,ax
	cmp	cx,MAX_PS2_SYS_DESC_LEN
	jbe	short LenOk
	mov	cx,MAX_PS2_SYS_DESC_LEN
LenOk:
	cld
	rep	movsb
	push	es
	pop	ds
no_sys_desc:
;----------------------------------------------------------
;
; Check out for asking SMARTDRV to release some EXT memory
;
	push	ds
	mov	ax, cs
	mov	ds, ax
assume ds:_TEXT
	mov	dx,offset _TEXT:SMRTDRVName
	mov	ax,3D02h
	int	21h
	jc	short NoSmartShrink
	mov	bx,ax
	pop	ds
assume	ds:DGROUP
	push	ds
	mov	ax,4400h
	int	21h
	jc	short NoSmartShrinkCls
	test	dx,0080h
	jz	short NoSmartShrinkCls
	test	dx,4000h
	jz	short NoSmartShrinkCls
	mov	dx,offset DGROUP:SMRTDRVInfo
	mov	cx,SIZE SD_IOCTL_Read
	mov	ax,4402h
	int	21h
	jc	short NoSmartShrinkCls
	cmp	ax,cx
	jne	short NoSmartShrinkCls
	mov	si,dx
	mov	ax,[si.SD_IR_Current_Size]
	sub	ax,[si.SD_IR_Min_Cache_Size]
	jbe	short NoSmartShrinkCls
	mov	dx, cs
	mov	ds, dx
assume ds:_TEXT
	mov	[SMRTDRVDelta.SD_I_W_FuncGS],SD_IOCTL_WR_Shrink_Cache
	mov	[SMRTDRVDelta.SD_I_W_GS_Size],ax
	mov	dx,offset _TEXT:SMRTDRVDelta
	mov	cx,SIZE SD_IOCTL_WR_GrwShrk
	mov	ax,4403h
	int	21h
	jc	short SmartShrinkFailed
	cmp	ax,cx
	je	short NoSmartShrinkCls
SmartShrinkFailed:
	mov	[SMRTDRVDelta.SD_I_W_GS_Size],0
NoSmartShrinkCls:
	mov	ax,3E00h
	int	21h
NoSmartShrink:
	pop	ds
assume	ds:DGROUP
;------------------------------------------------------------------------------
;
; SETUP EXIT CODE VARIABLES
;

	mov	ax, cs
	mov	es, ax

assume es:_TEXT
	mov	es:[Real_CS], ax	; save final CS for flush jmp

	mov	ebx, OFFSET _TEXT:loaderData
	mov	dword ptr es:[ebx.exit_pos], ebx
	mov	word ptr es:[ebx.exit_pos+4], REAL_DSEL
	mov	es:[ebx.exit_size], exitsize

; build pointer to ExitCode for an indirect jump from protected mode
	mov	ecx, OFFSET _TEXT:ExitCode
	mov	dword ptr es:[ebx.exit_code], ecx
	mov	word ptr es:[ebx.exit_code+4], REAL_CSEL

	mov	bx, ds			; es = ds
	mov	es, bx
assume	es:DGROUP
; setup valid exit GDT entries for "REAL_CSEL" and "REAL_DSEL"

	mov	ds, ax			; ds = cs (for location of GDT)
	mov	esi, OFFSET _TEXT:GDTstart ; create a 16 bit selector with
					; base at the same physical loaction
	movzx	eax, ax 		; as our current CS
	shl	eax, 4			; thus the prot mode offset is
	mov	ebx, REAL_CSEL		; identical to the real mode one
	mov	cx, 0FFFFh		; 64K limit
	xor	dx, dx			; no change in access byte
	call	ModifyGDTentry
	mov	ebx, REAL_DSEL		; set the data sel at the same base
	call	ModifyGDTentry
	mov	ax, es			; restore ds
	mov	ds, ax

;------------------------------------------------------------------------------
;
;   Set up agrv0 stuff for caching win386 file
;

	call	FindProgramSpec
	mov	word ptr [argv0], di
	mov	word ptr [argv0+2], es
	mov	[argv0_end], bx
	mov	bx, ds
	mov	es, bx

	call	AllocateExtMem		; allocate all extended memory
	call	GetHMAandA20

	call	PrepareDebugger

;------------------------------------------------------------------------------
;
; read in the INI file
;

	mov	bx, ds
	mov	es, bx
	mov	bx, OFFSET DGROUP:LAST_OFF
	call	Read_INI		; read & pack ini file into buffer
	jnc	short ini_ok		; jump if ini file found and packed
	mov	dx, OFFSET DGROUP:SystemIni_Not_FoundFnF
	cmp	ax,2			; File Not found
	je	short ini_got_err
	mov	dx, OFFSET DGROUP:SystemIni_Not_FoundPnF
	cmp	ax,3			; Path Not found
	je	short ini_got_err
	mov	dx, OFFSET DGROUP:SystemIni_Not_FoundOF
	cmp	ax,4			; Too many open files
	je	short ini_got_err
	mov	dx, OFFSET DGROUP:SystemIni_Not_FoundAcc
	cmp	ax,5			; Access denied
	je	short ini_got_err
	mov	dx, OFFSET DGROUP:SystemIni_Not_FoundShr
	cmp	ax,32			; Sharing violation
	je	short ini_got_err
	mov	dx, OFFSET DGROUP:SystemIni_Not_FoundGen
ini_got_err:
	xor	bx, bx			; No device name
	jmp	error_w_msg		; Can't run

ini_ok:
	pushad
	mov	bp,sp
IFDEF DEBUG
	xor	si,si
	mov	di,offset DGROUP:INIVxDRMBreak
	xor	eax,eax
	cmp	cs:[debugdd_entry],1
	je	short NoDbBrk
	call	Get_Profile_Boolean
NoDbBrk:
	mov	cs:[VxD_RM_Init_Break],al
ENDIF
    ;
    ; Check for special permanent swapfile cookies
    ;
	xor	si,si
	mov	di,offset DGROUP:INIPermSize
	call	Get_Profile_Decimal_Int
	jc	NoPermSwap
	jz	NoPermSwap
    ;
    ; We are supposed to have a permanent swap file because the size INI
    ;	variable exists. If the size == 0 though, we need to DELETE existing
    ;	swap file.
    ;
	push	eax			; Save the size
	mov	dx,offset DGROUP:PermDescName
	mov	bx,offset DGROUP:PermDescBuf
	call	OpenFile
	jc	short PermNoExist
	mov	bx,ax
	mov	ax,3E00h
	int	21h
	pop	eax
	or	eax,eax 		; Supposed to delete?
	jnz	NoPermSwap		; Nope, all happy....
	call	SetSwapFileExec
	jc	short NoSwapErr
	mov	di,offset DGROUP:ExecArgs + 1
	cld
	mov	ax,"d/" 	; Delete
	stosw
	mov	ax,"/ "
	stosw
	mov	ax,":f" 	; file
	stosw
	mov	si,offset DGROUP:PermDescBuf
	mov	cl,2+2+2
	jmp	short CpyLastArg

PermNoExist:
    ;
    ; Permanent swap file does not currently exist.
    ;
	pop	eax		; Size for perm swap
	or	eax,eax 	; Size == 0?
	jz	NoPermSwap	; Yes, no perm swap is CORRECT setting
    ;
    ; Need to call up SWAPFILE to create permanent swap
    ;
	call	SetSwapFileExec
	jnc	short SetCrtArgs
NoSwapErr:
	mov	dx,offset DGROUP:NoSwapFile
SwapSetErr:
	mov	ah, 9
	int	21h
	mov	dx, OFFSET DGROUP:PressToContinue
	mov	ah, 9
	int	21h
	mov	ah, 8
	int	21h
	jmp	NoPermSwap

SetCrtArgs:
	mov	di,offset DGROUP:ExecArgs + 1
	cld
	mov	ax,"c/" 	; Create
	stosw
	mov	ax,"/ "
	stosw
	mov	al,'d'		; DOS drive
	stosb
	push	di
	xor	si,si
	mov	di,offset DGROUP:INIPermDrive
	call	Get_Profile_String
	pop	di
	mov	si,dx
	mov	dx,offset DGROUP:BadSwapFileINI
	jc	short SwapSetErr
	cld
	lodsb
	and	al,NOT(20h)
	cmp	al,'A'
	jb	short SwapSetErr
	cmp	al,'Z'
	ja	short SwapSetErr
	stosb
	mov	ax,"/ "
	stosw
	mov	al,'s'		; Size
	stosb
	push	di
	xor	si,si
	mov	di,offset DGROUP:INIPermSize
	call	Get_Profile_String
	pop	di
	mov	si,dx
	mov	cl,2+2+1+1+2+1
CpyLastArg:
	cld
CpySz:
	lodsb
	or	al,al
	jz	short CpyDn
	stosb
	inc	cl
%OUT should check for 128 byte count overflow here
	jmp	short CpySz

CpyDn:
	mov	al,0Dh
	stosb
	mov	[ExecArgs],cl
DoSwapExec:
	movzx	ebx,cs:[loaderData.loader_arena]
	inc	ebx
	mov	eax,ebx
	shl	eax,4			; EAX is linear address of strt loader
	movzx	edx, word ptr [bp.Pushad_EDI]
	add	edx, [ds_base]		; edx is linear address of end of
					;   read in SYSTEM.INI
	sub	edx,eax 		; Size of loader
	add	edx,15			; Round up to next PARA
	shr	edx,4			; Current size of loader in PARAS
	push	es
	mov	es,bx
	mov	bx,dx
	mov	ax,4A00h		; Setblock (ignore failure)
	int	21h			; Shrink loader to make room for exec
	pop	es
	mov	bx,offset DGROUP:PermProgExec
	mov	dx,offset DGROUP:PermProgBuf
	mov	ax,4B00h
	int	21h
	mov	dx,offset DGROUP:NoSwapFile
	jc	short ExecFail
	mov	ax,4D00h
	int	21h
	mov	dx,offset DGROUP:SwapFileError
	or	ax,ax
	jz	short ExecOk
ExecFail:
	mov	ah, 9
	int	21h
	mov	dx, OFFSET DGROUP:PressToContinue
	mov	ah, 9
	int	21h
	mov	ah, 8
	int	21h
ExecOk:
	push	es
	mov	ax,cs:[loaderData.loader_arena]
	inc	ax
	mov	es,ax
	mov	bx,0FFFFh
	mov	ax,4A00h		; Setblock to get max grow size
	int	21h
	jnc	short NoPermSwapP
	mov	ax,4A00h		; Setblock to grow loader back
	int	21h
NoPermSwapP:
	pop	es
NoPermSwap:
	popad
	movzx	eax, bx
	mov	bx, di
	sub	di, ax			; bytes in ini
	dec	di			; don't count final termination NUL
	add	eax, [ds_base]		; eax is linear address of ini buffer
	mov	[initData.ini_ptr], eax
	mov	[initData.ini_size], di
	add	bx, 3
	and	bx, NOT 3		; next dword boundary
	mov	[dgroup_end], bx	; save first usable byte
	movzx	eax, bx
	mov	[initData.device_list], eax ; store just offset for now
	mov	dword ptr [bx], 0
	mov	ax, ds
	mov	es, ax

;------------------------------------------------------------------------------
;
; load kernel
;
					; bx = first usable byte after INI
	add	bx, MaxDevices * (SIZE Device_List_Entry) + 4
					; reserve space for device list
					; Device list is:
					;	linear addr to DDB    dword
					;	reference data	      dword
					;	Device ID	      word
					;   list terminator of 1 dword = 0
	call	InitDeviceLoading
	jnc	short DevLdOK
	Error	No_XMS_Memory_Avail

DevLdOK:
	mov	cx, ds
	mov	es, cx
	mov	ax, [Win386_file]

	xor	bx, bx			; load kernel & get entry point
	call	LoadDevice		; IN:  AX = file handle
					; OUT: AX = file handle, EBX = entry point
	mov	dword ptr cs:[image_entry], ebx
	jnc	short load_devices
	Error	Win386_badGen

;
; load chained devices	(devices named in INT 2F start up info chain)
;
load_devices:
	cmp	[info_chain], 0 	;Q: any entries in chain?
	je	load_ini_devices	;   N:
	les	di, [info_chain]
next_chain_entry:
	cmp	es:[di.SIS_Virt_Dev_File_Ptr], 0    ;Q: device named?
	je	no_device			    ;	N:
	push	ds
	mov	eax, dword ptr es:[di.SIS_Virt_Dev_File_Ptr]
	mov	[name_ptr], eax
	lds	dx, es:[di.SIS_Virt_Dev_File_Ptr]
	mov	ax, 3D00h
	int	21h			; AX is open file handle
	pop	ds
	push	es
	push	di
	jc	short dev_not_fnd

	mov	edx, es:[di.SIS_Reference_Data]
	mov	bx, ds
	mov	es, bx
	mov	bx, 1			; load device & get DDB address
	call	LoadDevice		; IN:  AX = file handle
					; OUT: AX = file handle, EBX = DDB adr
					;      CX = device ID, EDX = reference data

	pushf
	push	bx
	mov	bx, ax
	mov	ah, 3Eh
	int	21h			; close device's EXE file
	pop	bx
	popf
	jnc	short dev_loaded
	or	bl, bl			;Q: abort load?
	jz	short chk_next_entry	;   N:
	cmp	bl, 2
	je	dev_incompatible	; jump if bl = 2
	ja	dev_fatal		; jump if bl > 2

bad_file:				; fall thru if bl = 1
	Warning Device_File_Bad, name_ptr
	jmp	short chk_next_entry

dev_not_fnd:
	Warning Device_Not_FoundGen, name_ptr
	jmp	short chk_next_entry


dev_loaded:
	mov	eax, ebx
	mov	di, [dgroup_end]
	stosd				; record linear address of device DDB
	mov	eax, edx
	stosd				; record reference data
	mov	ax, cx
	stosw				; record device ID
.errnz SIZE Device_List_Entry - 10
	mov	[dgroup_end], di	; in device list
	mov	dword ptr [di], 0	; always null-terminate the list

chk_next_entry:
	pop	di
	pop	es

no_device:
	cmp	es:[di.SIS_Next_Ptr], 0 ;Q: another entry?
	je	short load_ini_devices	;   N:
	les	di, es:[di.SIS_Next_Ptr]
	jmp	next_chain_entry
;
; load all other INI named devices
;
load_ini_devices:
	mov	si, ds
	mov	es, si
	mov	si, [dgroup_end]	; save start of INI device list
	mov	[start_ini_list], si

	test	[loaderData.Exit_Flags],EF_IsPatQEMM ; Special QEMM Dev?
	jz	short NoQEMMDev 	; No.
	mov	dx,offset DGROUP:QEMMDevName
	jmp	short do_load

NoQEMMDev:
	call	GetDeviceSpec
	jnc	short do_load
	Error	SystemIni_Invalid

next_device:
	call	GetDeviceSpec
	jc	no_more_devices 	; jump if none found
do_load:				; else DS:DX points to file name
	mov	bx, dx
	cmp	byte ptr [bx], Child_Device_Identifier
	jne	SHORT normal_file
	call	FindChildDevice
	mov	cx, 2
	jmp	SHORT proceed

normal_file:
	mov	bx, OFFSET DGROUP:name_buf
	call	OpenFile
	mov	cx, 1

proceed:
	mov	word ptr [name_ptr+2], ds
	jnc	short device_file_open
	mov	word ptr [name_ptr], dx
	cmp	cx,1
	jne	short NormWarn
	pusha
	push	ds
	push	es
	mov	ax,5900h
	int	21h
	pop	es
	pop	ds
	mov	dx, OFFSET DGROUP:Device_Not_FoundFnF
	cmp	ax,2			; File Not found
	je	short ini_got_err3
	mov	dx, OFFSET DGROUP:Device_Not_FoundPnF
	cmp	ax,3			; Path Not found
	je	short ini_got_err3
	mov	dx, OFFSET DGROUP:Device_Not_FoundOF
	cmp	ax,4			; Too many open files
	je	short ini_got_err3
	mov	dx, OFFSET DGROUP:Device_Not_FoundAcc
	cmp	ax,5			; Access denied
	je	short ini_got_err3
	mov	dx, OFFSET DGROUP:Device_Not_FoundShr
	cmp	ax,32			; Sharing violation
	je	short ini_got_err3
	mov	dx, OFFSET DGROUP:Device_Not_FoundGen
ini_got_err3:
	mov	ah, 9
	int	21h
	mov	bx, OFFSET DGROUP:name_ptr
	call	show_dev_name
	mov	dx, OFFSET DGROUP:PressToContinue
	mov	ah, 9
	int	21h
	mov	ah, 8
	int	21h
	popa
	jmp	next_device

NormWarn:
	Warning Device_Not_FoundGen, name_ptr
	jmp	next_device

device_file_open:			; AX is open file handle positioned
					;    to start of old EXE hdr  (cx=1)
					; or child device # in Win386.EXE (cx=2)
	mov	word ptr [name_ptr], bx ; bx points to start of actual name
	mov	bx, cx			; load device & get DDB address
	xor	edx, edx
	call	LoadDevice		; IN:  AX = file handle
					; OUT: AX = file handle or 0 (child dev)
					;      EBX = DDB adr
					;      CX = device ID
					;      EDX = reference data
	pushf
	or	ax, ax
	jz	short no_close
	push	bx
	mov	bx, ax
	mov	ah, 3Eh
	int	21h			; close device's EXE file
	pop	bx
no_close:
	popf
	jnc	short load_ok
	or	bl, bl			;Q: abort load?
	jz	next_device		;   N:
	cmp	bl, 2
	jb	short bad_dev_file	; jump if bl = 1
	je	short dev_incompatible	; jump if bl = 2
dev_fatal:
	cmp	bl, 4
	jb	short dev_dup		; jump if bl = 3
	Error

dev_dup:
	Error	Device_Duplicate, name_ptr

dev_incompatible:
	Error	Device_Sys_Crash, name_ptr

bad_dev_file:
	Warning Device_File_Bad, name_ptr
	jmp	next_device

load_ok:
	mov	eax, ebx
	mov	di, [dgroup_end]
	stosd				; record linear address of device DDB
	mov	eax, edx
	stosd				; record reference data
	mov	ax, cx
	stosw				; record device ID
.errnz SIZE Device_List_Entry - 10
	mov	[dgroup_end], di	; in device list
	mov	dword ptr [di], 0	; always null-terminate the list

	jmp	next_device

no_more_devices:
	mov	di, [dgroup_end]
	xor	eax, eax		; terminate the device list
	stosd
	mov	[dgroup_end], di

	mov	bx, [Win386_file]	; close Win386.EXE
	mov	ah, 3Eh
	int	21h

;
; notify debugger to remove unloaded device symbols
;
	call	EndDeviceLoading

;
; setup a dummy INT 2F device info chain entry to point to device specified
; instance data
;
	mov	ebx, [info_chain]
	call	GetInstanceTablePtr	; get instance table from device info
	jc	short no_instance_table
	mov	[load_info.SIS_Instance_Data_Ptr], eax
	mov	eax, [info_chain]
	mov	[load_info.SIS_Next_Ptr], eax
    ;
    ; NOTE THAT THIS LIST ELEMENT is INSIDE the loader and must be processed
    ;	before any of the loader data is overlayed. This element must also
    ;	be on the FRONT of the info_chain so that the protected mode init
    ;	code can process it first.
    ;
	or	[initData.ExtraFlgs],Ldr_EF_HavVOLEnts
	inc	[initData.NumVOLEnts]
	mov	bx, ds
	shl	ebx, 16
	mov	bx, OFFSET DGROUP:load_info

no_instance_table:
	movzx	eax, bx
	xor	bx, bx
	shr	ebx, 12
	add	eax, ebx
	mov	[initData.info_chain_linear], eax
;
; check for protected mode operation. If we are still in virtual mode
;   but we don't have a VM_Switch_Call API entry point we can't load.
;
	smsw	ax
	test	ax, 00000001b		;Q: running in protected mode?
	jz	short not_VM		;  N: cont
	cmp	dword ptr cs:[VM_Switch_Call],0 ; OK to load in virtual mode?
	jnz	short not_VM		; Yes
	Error	In_Virtual_Mode

not_VM:
;
; Set up the UMB memory tables. This MUST BE DONE before the following
;  copy of the loaderData because it fills in some of the data in loaderData.
;
	call	AllocateUMBmem
;
; copy loaderData & ExitCode to upper memory, enable A20 and
; calculate linear address of GDT
;
; NOTE that since LoadDevice was the last thing called the CopyMem group
;	has been left set to the data group. So all of the following loads
;	get done into the VMM data segment.
;
	mov	eax, exitsize
	push	ds
	mov	bx, cs
	mov	ds, bx
	mov	bx, OFFSET _TEXT:loaderData
	call	CopyMem 		; edi = linear address of loaderData
	pop	ds
	mov	[loaderDataAdr], edi	; save linear address
	call	BumpToPage		; skip to next available page in
					; VMM data section

	call	PeekPages		; ax = 1st, bx = 2nd, cx = 3rd
	jnc	short pages_for_pts	; jump if at least 3 pages available
	Error	No_XMS_Memory_Avail

pages_for_pts:
;------------------------------------------------------------------------------
;
; Compute Last_Page
;
	push	eax
	push	edx
	push	edi
	push	es
	movzx	eax,[Limit_seg]
	shl	eax,4
	mov	edx,eax
	shr	eax,12			    ; Round down to page boundary
	dec	eax			    ; prev page is last page
	mov	[initData.last_page], ax
	inc	eax

    ; Check for ONE special case where InitData.Next_Arena is at the
    ;	 very end of page EAX. In this case we will INC last_page and
    ;	 set up the per VM wraith arena case for the DOSMGR device.

	mov	di,[InitData.Next_Arena]    ; Arena in last_page + 1?
	shr	di,8
	cmp	di,ax
	jne	short NoWraith		    ; No
	mov	di,[InitData.Next_Arena]    ; Arena at very end of page?
	and	di,00FFh
	cmp	di,00FFh
	jne	short NoWraith		    ; No
	inc	[initData.last_page]	    ; inc last_page
	jmp	short NoHighRound	    ; No high round

NoWraith:

    ; Set up Link of the high page round region (if any) into the DOS
    ;	mem list PROVIDED this page doesn't have the PRIVATE mark.

	and	dx,0FFFh
	jz	short NoHighRound
	push	ax
	les	di, [first_pg_table]
	shl	ax, 2			; offset to page's descriptor
	add	di, ax			; pointer to this entry
	mov	ax, word ptr es:[di]
	and	ax, PG_TYPE
	cmp	ax, PgT_PRIVATE
	pop	ax
	je	short NoHighRound

    ; change edx size in bytes to size in PARAS rounded down

	shr	dx,4
	or	dx,dx
	je	short NoHighRound	; High round less than a para in size
;;;;	    shl     eax,12		    ; Page number to Lin addr
;;;;	    shr     eax,4		    ; Lin addr to Seg
;;;; Combine above instructions
	shl	ax,8			; Page # to Seg
	mov	[HighRoundSeg],ax
	mov	[HighRoundSz],dx
NoHighRound:
	pop	es
	pop	edi
	pop	edx
	pop	eax

	call	CopyPageTables
	mov	[page_dir_phys], eax	; save physical address of page dir

;------------------------------------------------------------------------------
;
; calculate the linear address of the GDT copied up with loaderData
;
	mov	eax, [loaderDataAdr]
	add	eax, OFFSET _TEXT:GDTstart - loaderData
	mov	[gdt_base], eax 	; linear adr of GDT
;------------------------------------------------------------------------------
;
; Make sure none of the group regions overflowed
;
	call	ValidateOverflow
	jnc	short NoOverflow
%OUT BETTER ERROR MESSAGE FOR THIS. Actually more of an invalid SW config error
	Error	No_XMS_Memory_Avail

NoOverflow:
;------------------------------------------------------------------------------
;
; allocate DOS memory and build table of available blocks
; build a table of extended memory blocks
;
	mov	di, [dgroup_end]
	inc	di
	and	di, NOT 1		; word align for memory tables
	call	AllocateDOSandSetUMBmem
	call	BuildRegionList

;------------------------------------------------------------------------------
;
; enable A20
;
	CallXMS XMScontrol, LocalEnableA20 ; enable the A20 address line

;------------------------------------------------------------------------------
;
; jump into protected mode
;
	mov	eax, [ds_base]
	add	[initData.device_list], eax ; convert offset to linear addr
	mov	esi, OFFSET DGROUP:initData
	add	esi, eax		; esi points to initData
	mov	edi, [loaderDataAdr]	; edi points to high mem copy of
					; loader Data
	cli
	inc	cs:[Int2324PstLoad]	; Flag that we are POST load
	cmp	dword ptr [VM_Switch_Call],0
	jz	short NoDisabCall
	xor	ax,ax
	pushad
	push	ds
	push	es
;*******************************************************************
;
; HACK HACK HACK HACK
;
    ;
    ; Special cookie for 1.00 LOADHI VxD. As part of its instance
    ;	data analysis it looks at the old 3.00 InitData structure.
    ;	We wish to "fool" this code into thinking there is no
    ;	high instance data. The first check it does is that
    ;	the byte at offset 4Bh is == 1 (old location of NumVOLEnts).
    ;	We fool this check by pointing such that this byte is != 1
    ;	(we point at a 0 byte). Fix only needed for QEMM 5.x configured
    ;	NOEMS.
    ;
	test	cs:[loaderData.Exit_Flags],EF_QEMM5xHack
	jz	short NoOldLdHiVxD
	mov	edi, [ds_base]
	mov	esi, OFFSET DGROUP:LoadHi30Compat
	add	esi, edi		; esi points to compat byte
	sub	esi, 04Bh		; Back down by old NumVOLEnts offset
NoOldLdHiVxD:
;*******************************************************************
	call	[VM_Switch_Call]
	pop	es
	pop	ds
	popad
	jnc	short NoDisabCall

	CallXMS XMScontrol, LocalDisableA20 ; Undo our A20 enable

	jmp	error_exit

NoDisabCall:
    ;
    ; Undo the INT 21 hook if needed
    ;
	xor	eax,eax
	xchg	eax,cs:[PrevINT21Vect]
	or	eax,eax
	jz	short No21Reset
	push	ds
	xor	cx,cx
	mov	ds,cx
	mov	dword ptr ds:[(21h*4)],eax
	pop	ds
No21Reset:
	mov	eax, cr3
	and	eax, 000000FFFh
	mov	ecx, [page_dir_phys]
	and	ecx, 0FFFFF000h
	or	eax, ecx
	mov	cr3, eax

	mov	cx, ds
	mov	ax, cs
	sub	cx, ax			; cx is linear address of start of DGROUP
	shl	cx, 4			; within REAL_DSEL

	mov	edx, [gdt_base]
	db	66h			; need to use full 32 bit offset
	lgdt	[gdt_linear]		; not just 24
	lidt	[idt_linear]		; Don't need db 66h here because we
					; know this IDT is in the low 1Meg
	mov	eax, cr0
	or	eax, 80000001h		; enable PG and PE bits
	mov	cr0, eax
;==============================================================================
; now in protected mode!

; far jump to flush prefetch and get to loaded win386 image, the 32 bit
; entry point offset is read from the image file, and the code is modified
; to plug this offset value into the jump instruction!

	ASSUME CS:_TEXT, DS:_TEXT

	db	0EAh			; far jmp opcode
	dw	OFFSET _TEXT:start_prot
	dw	REAL_CSEL
start_prot:
	mov	ax, REAL_DSEL
	mov	ss, ax
	add	sp, cx			; temporarily point SP to the old DGROUP
	mov	ds, ax
	mov	fs, ax
	mov	gs, ax
	mov	ax, VMM_DSEL
	mov	es, ax
	mov	eax, edx		; linear address of GDT
	add	eax, GDT_SEL		; linear address of GDT_SEL entry
	mov	es:[eax.BASE_LOW], dx	; fill in base so that GDT_SEL points
	shr	edx, 16 		; to the GDT
	mov	es:[eax.BASE_HIGH], dl
	mov	es:[eax.BASE_XHI], dh
	jmp	fword ptr [image_entryPt]

Start	ENDP

image_entryPt	label	fword
image_entry	dd	0		; offset of entry point in image
		dw	VMM_CSEL	; code selector

_TEXT	ENDS

	END Start
