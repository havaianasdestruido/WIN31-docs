%OUT There are still fixup types & page types not supported
%OUT	  - so far they aren't hit in any of our devices!!!!!!!!

PAGE 58,132
;******************************************************************************
TITLE loadexe.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	loadexe.asm -
;
;   Version:	1.00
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
;   26-Jan-1989 RAP
;
;==============================================================================
.386p

	Not_VxD EQU 1

	.xlist
	include vmm.inc
	include realseg.inc
	include loader.inc
	include xms.inc
	include ldxms.inc
	include exe386.inc
	include exew386.inc
	include wdeb386.inc
	include ldebug.inc
	.list


_DATA	SEGMENT

VMM_Base	EQU	80000000h
Code_Base	EQU	80000000h	; 2Mb for locked code & data
Data_Base	EQU	80200000h	; 512Kb reserved for data
ICode_Base	EQU	80280000h	; 1Mb for init code & data
IData_Base	EQU	80380000h	; 512Kb reserved for init data
Next_Avail	EQU	80400000h

file_buf	dd	0		; pointer to free segment after
					; end of data

; We setup a segment that points to a 64Kb block after the end of DGROUP for
; a work area.	The layout of this work area is:
;
;   0Kb  |-------------------|
;	 |		     |
;	 | new EXE header    |
;	 |-------------------|
;	 |		     |	up to 47Kb-(SIZE e32_exe) of additional EXE
;	 |		     |	tables can be read here (including fixups,
;	 |		     |	page directory, etc.)the current debug version
;	 |		     |	VMM.386 has around 39Kb of table information
;	 |		     |	for 364Kb of image data, so this should allow
;	 |		     |	for some growth
;  48Kb  |-------------------|
;	 | 4Kb work page for |
;	 | performing fixups |
;	 | on image pages    |
;	 | read from the EXE |
;	 |-------------------|
;	 |		     |	buffer area in case file page size is greater
;	 |		     |	than 4Kb
;	 |		     |
;  64Kb  |-------------------|

MaxLoaderInfo	equ 47 * 1024 - SIZE e32_exe
PageBufOffset	equ 48 * 1024
MaxObjects	equ 7		; code, data, icode, idata, lcode, ldata, rcode

Group_Info STRUC
grp_segment	dw	0	; selector for group
grp_alias	dw	0	; alias selector
grp_base	dd	0	; linear base for group
grp_linear	dd	0	; next available linear for group
save_linear	dd	0
last_handle	dw	0	; last XMS handle assigned to group
last_gpage	dd	0	; last physical page assigned to group
available	dw	0	; bytes still available in last page
Group_Info ENDS

; have to reserve the first page at 80000000h to mark as not present for the
; errata on the B1 stepping of the 80386 when used with an 80287 or 80387
code_group	Group_Info <VMM_CSEL, VMM_DSEL, Code_Base + P_SIZE, Code_Base + P_SIZE>
icode_group	Group_Info <VMM_CSEL, VMM_DSEL, ICode_Base, ICode_Base>
data_group	Group_Info <VMM_DSEL, VMM_CSEL, Data_Base, Data_Base>
idata_group	Group_Info <VMM_DSEL, VMM_CSEL, IData_Base, IData_Base>

Object_Info STRUC
group_ptr	dw	0	; pointer to group
obj_linear	dd	0	; linear address for start of object
obj_segment	dw	0	; copy of grp_segment
Object_Info ENDS

objects 	db (SIZE Object_Info) * MaxObjects DUP(?)

rmode_obj	dd	0
dup_dev_ptr	dw	0
page_linear	dd	0
last_phys_page	dd	0
ref_data	dd	0
last_phys_pgH	dw	0
available_bytes dw	0
object_size	dd	0
device_num	dw	0
entryPt_obj	dw	0
device_ID	dw	0
entryPt 	dd	0
child_directory dw	0
VMM_page_table	dd	0
	public	first_pg_table
first_pg_table	dd	0
instance_table	dd	0
instance_start	dw	0


Fixup_Struc STRUC
fx_type     db	?
fx_flags    db	?
fx_segment  dw	?
fx_offset   dd	?
Fixup_Struc ENDS

fixup		Fixup_Struc <>

seg_load_params D386_Device_Params <>
Win386_Sym_Name db 'Win386', 0


EXTRN	MoveBlkRec:BYTE
EXTRN	initData:BYTE
EXTRN	env_seg:WORD
EXTRN	Limit_seg:WORD
EXTRN	start_ini_list:WORD
EXTRN	Win386_file:WORD
EXTRN	Win386_File_Size:DWORD
EXTRN	Cache_File_Pointer:DWORD
EXTRN	Cache_XMS_Handle:WORD
EXTRN	Cache_Flags:BYTE
EXTRN	Cache_EB_Pointer:WORD
EXTRN	Cache_First_Page:DWORD
EXTRN	name_ptr:DWORD
EXTRN	XMScontrol:DWORD

APIBUFSZ	EQU	60

Buf1	db	APIBUFSZ dup(0)
Buf2	db	APIBUFSZ dup(0)

_DATA	ENDS


_TEXT	SEGMENT

ASSUME	CS:_TEXT, DS:DGROUP, ES:DGROUP

EXTRN	AllocPage:NEAR
EXTRN	CopyToExtMem:NEAR
EXTRN	InitPageTable:NEAR
EXTRN	InitFirstPageTable:NEAR
EXTRN	InitPageDir:NEAR
EXTRN	MarkPrivatePage:NEAR
EXTRN	MapVMMPage:NEAR
EXTRN	CallDebugger:NEAR
EXTRN	Get_Profile_String:NEAR
EXTRN	Get_Next_Profile_String:NEAR
EXTRN	Get_Profile_Boolean:NEAR
EXTRN	Get_Profile_Decimal_Int:NEAR
EXTRN	Get_Profile_Hex_Int:NEAR
EXTRN	Set_Ugly_TSR_Name:NEAR
EXTRN	loaderData:byte
IFDEF DEBUG
EXTRN	VxD_RM_Init_Break:byte
ENDIF


IFDEF DEBUG
WDEB_B_DevInit	db	"VxD RM Init to device "
WDEB_DevNm	db	"                                                         "
WDEB_DevNmSz	EQU	$-WDEB_DevNm
		db	13,10,0
ENDIF

;******************************************************************************
;
;   ReadStruc
;
;   DESCRIPTION:    Read cx bytes of a structure from the opened image file
;
;		    WARNING!  Uneven length reads will actually read one
;		    more byte past the end of the current read.
;
;
;   ENTRY:	    ds:bx points to structure buffer
;		    cx = size of structure (in bytes)
;		    bp = file handle
;
;
;   EXIT:	    AX and Carry set from DOS READ call
;
;
;   WARNING DANGER: Because the XMS moveblock function only moves WORDs, if
;		    entry CX is odd, this routine will tromp 1 extra byte
;		    past the end of the ds:bx buffer.
;
;   USES:	    ax, flags
;
;==============================================================================
PUBLIC ReadStruc
ReadStruc PROC	NEAR
	push	bx
	push	dx
	push	es
	mov	dx, bx
	mov	bx, bp
	mov	ax, _DATA
	mov	es, ax
	test	es:[Cache_Flags], CF_File_Read
	jz	SHORT RS_Read_From_DOS
	cmp	bx, es:[Win386_file]
	je	SHORT RS_Read_From_Cache
RS_Read_From_DOS:
	mov	ah, 3Fh
	int	21h
	pop	es
	pop	dx
	pop	bx
	ret


RS_Read_From_Cache:
	push	ecx
	push	esi
	push	edi

	mov	edi, es:[Cache_File_Pointer]	; EDI = Current file pos
	sub	edi, Combined_Header_Off	; Q: Below combined header?
	jb	RS_Cant_Use_Cache		;    Y: WEIRD!	Read from disk

	mov	si, es:[Cache_EB_Pointer]	; ES:SI -> 1st page in EB struc
	mov	esi, es:[si.EB_First]		; ESI = First page in block
	sub	esi, es:[Cache_First_Page]	; Subtract original first
	shl	esi, 12 			; * 4K
	cmp	edi, esi			; Q: Is pointer above that?
	jb	RS_Cant_Use_Cache		;    N: Read from disk

	movzx	ecx, cx
	lea	esi, [ecx+edi]
	sub	esi, es:[Win386_File_Size]
	jb	SHORT Read_Size_Fine
	sub	ecx, esi

Read_Size_Fine:
	lea	si, es:[MoveBlkRec]

	mov	es:[si.DstH], 0
	mov	WORD PTR es:[si.DstOff], dx
	mov	WORD PTR es:[si.DstOff+2], ds

	mov	dx, es:[Cache_XMS_Handle]
	mov	es:[si.SrcH], dx
	mov	es:[si.SrcOff], edi
	lea	edi, [edi+ecx+Combined_Header_Off]
	mov	es:[Cache_File_Pointer], edi

	push	ecx
	add	ecx, 1b 			; Round to word if last block
	and	ecx, NOT 1b
	mov	es:[si.Len], ecx

	push	ds
	mov	ax, es
	mov	ds, ax
	mov	ah, MoveMemory
	call	DWORD PTR [XMScontrol]
	pop	ds

	pop	eax
	clc

RS_Exit:
	pop	edi
	pop	esi
	pop	ecx
	pop	es
	pop	dx
	pop	bx
	ret

RS_Cant_Use_Cache:
	Trace_Out "Cache is invalid -- Rereading from disk"
	push	cx
	push	dx
	mov	ecx, es:[Cache_File_Pointer]
	mov	edx, ecx
	shr	ecx, 16
	mov	ax, 4200h
	int	21h
	pop	dx
	pop	cx
	mov	ah, 3Fh
	int	21h
	jmp	RS_Exit

ReadStruc ENDP


;******************************************************************************
;
;   Position_File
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

Position_File PROC NEAR

	push	si
	push	ds
	mov	si, _DATA
	mov	ds, si
	cmp	bx, [Win386_file]
	jne	PF_Reflect_Int
	test	[Cache_Flags], CF_File_Read
	jz	PF_Reflect_Int

;
;   Note that even if the cache data has been invalidated, we do not need to
;   call DOS at this point since the ReadStruc code will seek to the appropriate
;   file position automatically.  We can always just set the Cache_File_Pointer
;   and return.
;
	push	ecx
	shl	ecx, 16
	mov	cx, dx

	cmp	al, 1
	je	PF_Relative_Cur
	ja	PF_Relative_End
	mov	[Cache_File_Pointer], ecx
	jmp	PF_Success

PF_Relative_Cur:
	add	ecx, [Cache_File_Pointer]
	mov	[Cache_File_Pointer], ecx
	jmp	PF_Success

PF_Relative_End:
	add	ecx, [Win386_File_Size]
	mov	[Cache_File_Pointer], ecx

PF_Success:
	mov	eax, ecx
	mov	dx, ax
	shr	eax, 16
	pop	ecx
	pop	ds
	pop	si

	clc
	ret


PF_Reflect_Int:
	pop	ds
	pop	si
	int	21h
	ret

Position_File ENDP


;******************************************************************************
;
;   FindProgramSpec
;
;   DESCRIPTION:    search the environment for the loader's file name
;		    specification (path + name + extension)
;
;   ENTRY:	    DS = DGROUP
;
;   EXIT:	    [ES:DI] buffer to copy the name into
;		    BX = first char of name after path spec
;
;		    i.e.
;			    C:\WIN386\WIN386.EXE
;			    ^	      ^
;			    DI	      BX
;
;   USES:	    AX, BX, CX, ES, DI, SI, flags
;
;==============================================================================
PUBLIC FindProgramSpec
FindProgramSpec PROC NEAR

	mov	es, [env_seg]
	xor	di, di
	xor	al, al
	mov	cx, 0FFFFh
	cld
find_end:
	repne	scasb
	mov	bl, es:[di]
	or	bl, bl			;Q: end of environment?
	jnz	find_end		;   N:
	add	di, 3			;   Y: skip NUL & parameter cnt
					; es:di points to start of prog spec
	push	ds
	mov	si, es
	mov	ds, si
	mov	si, di
	xor	bx, bx
scan_name:
	lodsb
	cmp	al, '\'                 ;Q: separator?
	jne	short fps_1		;   N:
	mov	bx, si
fps_1:	or	al, al			;Q: end of prog spec?
	jnz	scan_name		;   N:
					; BX = first char of name after path spec
	pop	ds
	ret

FindProgramSpec ENDP


;******************************************************************************
;
;   InitDeviceLoading
;
;   DESCRIPTION:
;
;   ENTRY:	    BX first usable byte at end of DGROUP
;		    DS=ES=DGROUP
;
;   EXIT:	    Carry set
;			Insufficient Memory problem
;		    Carry clear
;			OK
;
;   USES:	    flags
;
;==============================================================================
PUBLIC	InitDeviceLoading
InitDeviceLoading PROC NEAR

;
; initialize a pointer to a buffer for file reads at the next segment boundry
; after the end of DGROUP
;
	push	ax
	push	cx

	inc	bx			; reserve space for Win386 Combined EXE
	and	bl, NOT 1		; directory
	mov	[child_directory], bx
	add	bx, W32_Hdr_Size
	jc	InitErr

	mov	ax, bx
	add	ax, 15
	shr	ax, 4
	mov	cx, ds
	add	cx, ax
	xor	ax, ax
	mov	word ptr [first_pg_table], ax	; first page is for first page table
	mov	word ptr [first_pg_table+2], cx
	add	cx, 100h		; next page is for VMM page table
	jc	InitErr
	mov	word ptr [VMM_page_table], ax
	mov	word ptr [VMM_page_table+2], cx
	add	cx, 100h		; next page starts exe load work space
	jc	InitErr
	mov	word ptr [file_buf], ax ; normalized ptr to buffer
	mov	word ptr [file_buf+2], cx
	add	cx, 1000h		; save 64Kb for work area
	jc	short InitErr
	mov	word ptr [instance_table], ax
	mov	word ptr [instance_table+2], cx
	dec	cx			; At least one para for instance table
	cmp	cx,[Limit_seg]
	jae	short InitErr

;
; initialize a page tables for the VMM and first 4Mb
;
	push	es
	push	di
	les	di, [instance_table]
	mov	ax, 0CBh		; far ret instruction
	cld
	stosb				; store ret instruction so that
					; real mode init code can do a short
					; ret to this far ret to get back to
					; the loader code
	inc	di			; word align
	mov	word ptr [instance_table], di	; new start for instance table
	mov	[instance_start], di

	les	di, [VMM_page_table]
	call	InitPageTable
	les	di, [first_pg_table]
	call	InitFirstPageTable
	pop	di
	pop	es

	mov	[initData.vmm_linear], Code_Base
	mov	[initData.vmm_pg_size], (ICode_Base - Code_Base) / P_SIZE
	mov	[initData.vmm_init_linear], ICode_Base
	mov	[initData.vmm_init_pg_size], (Next_Avail - ICode_Base) / P_SIZE

;
; setup ptr to Win386_Sym_Name in the device load struc for notifying debugger
;
	mov	dword ptr [seg_load_params.DD_sym_name], OFFSET DGROUP:Win386_Sym_Name
	mov	word ptr [seg_load_params.DD_sym_name+4], ds
	clc
InitDone:
	pop	cx
	pop	ax
	ret

InitErr:
	stc
	jmp short InitDone

InitDeviceLoading ENDP


;******************************************************************************
;
;   EndDeviceLoading
;
;   DESCRIPTION:    call debugger to have it remove unused device symbols
;
;   ENTRY:	    ES = DGROUP
;
;   EXIT:	    nothing
;
;   USES:	    AX, DI, Flags
;
;==============================================================================
PUBLIC EndDeviceLoading
EndDeviceLoading PROC NEAR

	mov	di, OFFSET DGROUP:Win386_Sym_Name
	mov	ah, 4Fh 		; remove unused Win386 group symbols
	call	CallDebugger
	ret

EndDeviceLoading ENDP


;******************************************************************************
;
;   FindChildDevice
;
;   DESCRIPTION:    Search child device directory read from Win386.EXE
;
;   ENTRY:	    DS:DX points to device name string to find in directory
;		    ES = DS = DGROUP
;
;   EXIT:	    Carry flag clear, if child found
;		    AX = device entry #
;		    BX points to file name that was actually opened
;
;   USES:	    AX, BX, Flags
;
;==============================================================================
PUBLIC FindChildDevice
FindChildDevice PROC NEAR

	push	bp
	push	cx
	push	si
	push	di

	inc	dx

	mov	bp, 1
	mov	bx, [child_directory]
	or	bx, bx
	jz	short no_child_dir
	mov	cx, word ptr [bx.w32_devices]

	cld
	add	bx, SIZE Win386_Combined_EXE_Header
cmp_device:
	lea	di, [bx.w32_device_name]
	mov	si, dx

	push	cx
	mov	cx, 8
next_char:
	lodsb
	or	al, al
	jz	short end_of_name
	cmp	al, 'a'
	jb	short not_lower
	cmp	al, 'z'
	ja	short not_lower
	and	al, NOT ('a' - 'A')
not_lower:
	cmp	al, [di]
	jne	short next_entry
	inc	di
	loop	next_char
	jmp	short found_device

end_of_name:
	cmp	byte ptr [di], ' '
	je	short found_device

next_entry:
	pop	cx
	add	bx, SIZE Win386_Combined_EXE_Entry
	inc	bp
	loop	cmp_device
no_child_dir:
	stc
	jmp	short fcd_exit

found_device:
	pop	cx
	mov	ax, bp
	mov	bx, dx
	clc

fcd_exit:
	pop	di
	pop	si
	pop	cx
	pop	bp
	ret

FindChildDevice ENDP


;******************************************************************************
;
;   Do_Fixup
;
;   DESCRIPTION:
;
;   ENTRY:	    DS:BX points to page
;		    EDI page offset
;		    ES=SS=DGROUP
;
;   EXIT:	    nothing
;
;   USES:	    flags
;
;==============================================================================
PUBLIC Do_Fixup
Do_Fixup PROC NEAR

	push	eax
	push	si
	movzx	si, es:[fixup.fx_type]
	and	si, NRSTYP
	shl	si, 1
	jmp	cs:[si+Fixup_Types]

Fixup_Types label word
	dw	offset _TEXT:low_byte	      ; [0]
	dw	offset _TEXT:bad_fixup	      ; [1]
	dw	offset _TEXT:seg16	      ; [2]
	dw	offset _TEXT:ptr16	      ; [3]
	dw	offset _TEXT:bad_fixup	      ; [4]
	dw	offset _TEXT:offset16	      ; [5]
	dw	offset _TEXT:ptr32	      ; [6]
	dw	offset _TEXT:offset32	      ; [7]
	dw	offset _TEXT:reloff32	      ; [8]
	dw	offset _TEXT:bad_fixup	      ; [9]
	dw	offset _TEXT:bad_fixup	      ; [10]
	dw	offset _TEXT:bad_fixup	      ; [11]
	dw	offset _TEXT:bad_fixup	      ; [12]
	dw	offset _TEXT:bad_fixup	      ; [13]
	dw	offset _TEXT:bad_fixup	      ; [14]
	dw	offset _TEXT:bad_fixup	      ; [15]

offset32:
	mov	eax, es:[fixup.fx_offset]
	mov	dword ptr [bx+di], eax
IFDEF DEBUG_page_crossing_fixups
	cmp	di, 0			;Q: fixup offset < 0?
	jge	short chk_high_limit	;   N:
	debug_out "Fixup crosses start of page"
	mov	ax, 0FFFFh		; visual clue in debugger that
					; fixup underflows page
	jmp	short fixup_done
chk_high_limit:
	cmp	di, 1000h - 4		;Q: fixup overlaps page boundary?
	jb	short fixup_done	;   N:
	debug_out "Fixup crosses end of page"
	mov	ax, 0FFFh		; visual clue in debugger that
					; fixup overflows page
ENDIF
	jmp	DEBFAR fixup_done

reloff32:
	mov	eax, es:[fixup.fx_offset]   ; offset = target - page linear -
	sub	eax, es:[page_linear]	    ;	       page offset - 4
	sub	eax, edi
	sub	eax, 4
	mov	dword ptr [bx+di], eax
IFDEF DEBUG_page_crossing_fixups
	cmp	di, 0			;Q: fixup offset < 0?
	jge	short chk_high_limit2	;   N:
	debug_out "Fixup crosses start of page"
	mov	ax, 0FFFFh		; visual clue in debugger that
					; fixup underflows page
	jmp	short fixup_done
chk_high_limit2:
	cmp	di, 1000h - 4		;Q: fixup overlaps page boundary?
	jb	short fixup_done	;   N:
	debug_out "Fixup crosses end of page"
	mov	ax, 0FFFh		; visual clue in debugger that
					; fixup overflows page
ENDIF
	jmp	DEBFAR fixup_done

ptr32:
	debug_out "debug ptr32 fixup"
	mov	eax, es:[fixup.fx_offset]
	mov	dword ptr [bx+di], eax
	mov	ax, es:[fixup.fx_segment]
	mov	word ptr [bx+di+4], ax
	jmp	DEBFAR fixup_done

;
; we shouldn't ever hit these types of fixups in 386 devices, so in debug
; version display message, in retail version, just ignore
;
low_byte:
IFDEF DEBUG
	debug_out "low byte fixup"
	jmp	fixup_done
ENDIF
seg16:
IFDEF DEBUG
	debug_out "segment fixup"
	jmp	short fixup_done
ENDIF
ptr16:
IFDEF DEBUG
	debug_out "ptr 16 fixup"
	jmp	short fixup_done
ENDIF
offset16:
IFDEF DEBUG
	debug_out "offset 16 fixup"
	jmp	short fixup_done
ENDIF

bad_fixup:
	debug_out "bad fixup"

fixup_done:
	pop	si
	pop	eax
	ret

Do_Fixup ENDP

;******************************************************************************
;
;   Do_Fixups
;
;   DESCRIPTION:
;
;   ENTRY:	    DS:EBX points to page data
;		    EDI points to first fixup
;		    EDX ending position in fixup table (quit when edi=edx)
;		    ES=SS=DGROUP
;
;   EXIT:	    EDI = EDX
;		    Carry set, if fixup error (fixup target in real mode seg)
;
;   USES:	    CX, Flags
;
;==============================================================================
PUBLIC Do_Fixups
Do_Fixups PROC NEAR

	push	esi
	mov	esi, edi
	jmp	fixup_while

fixup_loop:
	push	edx
	push	bx
	lodsw				; get type & flags
	mov	word ptr es:[fixup.fx_type], ax
	mov	dx, ax			; dh = flags, dl = type

;
; load source offset or chain length
;
	test	dl, NRCHAIN		;Q: chained fixup?
	jz	short src_off		;   N:
	lodsb
	xor	ah, ah
	jmp	short src_read
src_off:				;   Y:
	lodsw				; get source (offset into page)
src_read:
	movsx	edi, ax 		; edi is chain length, or offset into pg

;
; load target object #
;
	test	dh, NR16OBJMOD		;Q: 8 or 16 bit object #?
	jz	short _8bitobj		;   8 bit:
	lodsw				;   16 bit:
	jmp	short obj_read
_8bitobj:
	lodsb				; get low byte of object #
	xor	ah, ah
obj_read:
	mov	bx, ax			; bx = object #

;
; load target offset
;
	test	dh, NR32BITOFF		;Q: 16 or 32 bit offset?
	jz	short _16bitoff 	;   16 bit:
	lodsd				;   32 bit:
	jmp	short off_read
_16bitoff:
	xor	eax, eax
	lodsw				; get low word
off_read:
	dec	bx
	shl	bx, 3
	cmp	es:[bx+objects.group_ptr], 0FFFFh ;Q: fixup target in real mode seg?
	je	short fixup_error
	add	eax, es:[bx+objects.obj_linear]
	mov	es:[fixup.fx_offset], eax
	mov	ax, es:[bx+objects.obj_segment]
	mov	es:[fixup.fx_segment], ax
	pop	bx			; restore ptr to page
	mov	cx, 1			; assume non-chained
	test	dl, NRCHAIN		;Q: chained fixup?
	jz	short not_chained	;   N: just do the loop once
	mov	cx, di			;   Y: cx gets chain length
next_chain_source:
	lodsw				;      load chained source offset
	movsx	edi, ax
not_chained:
	call	Do_Fixup		; bx is ptr to page, di is page offset
	loop	next_chain_source

	pop	edx
fixup_while:
	cmp	esi, edx		;Q: end of fixups for current page?
	jb	fixup_loop		;   N:
	mov	edi, esi		;   Y: return final position
	pop	esi
	clc
	ret

fixup_error:
	pop	bx
	pop	edx
	pop	esi
	stc
	ret

Do_Fixups ENDP

;******************************************************************************
;
;   CopyData
;
;   DESCRIPTION:    copy page data up to high memory
;
;   ENTRY:	    EAX = byte length
;		    DS:BX = low memory address to copy from
;		    CX = destination's XMS handle
;		    EDX = destination's physical page #
;		    DI = destination's offset into physical page
;		    ES=SS=DGROUP
;
;   EXIT:	    nothing
;
;   USES:	    flags
;
;==============================================================================
PUBLIC CopyData
CopyData PROC NEAR

	push	eax
	mov	word ptr es:[MoveBlkRec.SrcOff], bx
	mov	word ptr es:[MoveBlkRec.SrcOff+2], ds
	push	ds
	push	si
	mov	si, es
	mov	ds, si
	inc	eax			; make sure count is even
	and	eax, NOT 1
	mov	[MoveBlkRec.Len], eax
	mov	[MoveBlkRec.SrcH], 0
	mov	[MoveBlkRec.DstH], cx
	push	eax
	mov	eax, edx
	shl	eax, 12 		; convert page # to physical addr
	mov	[MoveBlkRec.DstOff], eax
	pop	eax
	add	word ptr [MoveBlkRec.DstOff], di
	adc	word ptr [MoveBlkRec.DstOff+2], 0
	lea	si, [MoveBlkRec]
	call	CopyToExtMem
	pop	si
	pop	ds
	pop	eax
	ret

CopyData ENDP


;******************************************************************************
;
;   BumpToPage
;
;   DESCRIPTION:    Bump next available VMM location to the next page
;		    boundary.  This is used to align the page tables and
;		    page directory to page boundaries in the VMM data section
;		    after devices have been loaded, and loaderData has been
;		    copied to upper memory.
;
;   ENTRY:	    ES=SS=DGROUP
;
;   EXIT:	    nothing
;
;   USES:	    flags
;
;==============================================================================
PUBLIC	BumpToPage
BumpToPage PROC NEAR

	push	eax
	mov	eax, es:[page_linear]
	add	eax, P_SIZE - 1
	and	eax, NOT (P_SIZE - 1)	; round up to next page boundary
	mov	es:[page_linear], eax
	mov	es:[available_bytes], 0 ; indicate that there are no available
					; bytes in the current physical page,
					; so that a new one will be allocated
					; during the next CopyMem call.
	pop	eax
	ret

BumpToPage ENDP

;******************************************************************************
;
;   ReserveMem
;
;   DESCRIPTION:
;
;   ENTRY:	    AX = # of bytes to reserve
;		    DX = 0, if bytes are to be reserved
;		       != 0, if CopyData is to be called to copy from
;			     DS:BX into reserved bytes
;		    DS:BX points to source block (IF DX != 0)
;		    ES=SS=DGROUP
;
;   EXIT:	    EDI = resulting linear address of block copied
;
;   USES:	    ECX, EDI, Flags
;
;==============================================================================
PUBLIC	ReserveMem
ReserveMem PROC NEAR

	push	bp
	mov	bp, sp
	push	dx
	push	es:[page_linear]	; push resulting linear address
	push	eax
	push	bx
	push	si
	mov	si, ax			; si = # of bytes to copy

copy_into_available:
	movzx	eax, es:[available_bytes]
	or	ax, ax			;Q: any free space?
	jz	short get_nxt_pg	;   N:

	mov	di, ax			; calculate dst offset into blk
	neg	di
	add	di, P_SIZE
	mov	cx, es:[last_phys_pgH]	; get XMS handle
	mov	edx, es:[last_phys_page];   & page #
	jmp	short do_copy

get_nxt_pg:
	push	ds
	push	es
	push	bx
	mov	bx, es
	mov	ds, bx
	call	AllocPage
	mov	[last_phys_pgH], ax
	mov	[last_phys_page], ebx
	mov	ecx, [page_linear]
	sub	ecx, VMM_Base		; offset from start of VMM region
	les	di, [VMM_page_table]
	call	MapVMMPage
	mov	cx, ax
	mov	edx, ebx
	xor	di, di			; offset = start of page
	mov	eax, P_SIZE		; whole page is available
	mov	[available_bytes], ax
	pop	bx
	pop	es
	pop	ds

do_copy:
	cmp	ax, si			;Q: enough free space for rest of copy?
	jbe	short copy_all		;   N: copy into what is available
	mov	ax, si			;   Y: copy the rest of the object
copy_all:
	cmp	byte ptr [bp-2], 0
	je	short no_copy
	call	CopyData
no_copy:
	sub	es:[available_bytes], ax; dec available, by # of bytes used
	add	bx, ax			; offset of next byte to copy
	add	es:[page_linear], eax
	sub	si, ax			; # of bytes left to copy
	jnz	copy_into_available	; jump if more to copy
	pop	si			; restore ptr to hdr
	pop	bx
	pop	eax
	pop	edi			; return linear address of result
	pop	dx
	pop	bp
	ret

ReserveMem ENDP

;******************************************************************************
;
;   CopyMem
;
;   DESCRIPTION:
;
;   ENTRY:	    AX = # of bytes to copy
;		    DS:BX points to source block
;		    ES=SS=DGROUP
;
;   EXIT:	    EDI = resulting linear address of block copied
;
;   USES:	    ECX, DX, EDI
;
;==============================================================================
PUBLIC	CopyMem
CopyMem PROC NEAR

	mov	dx, 1
	jmp	ReserveMem

CopyMem ENDP


;******************************************************************************
;
;   CopyPage
;
;   DESCRIPTION:    Setup to call CopyMem, to copy the fixed-uped page to
;		    upper memory and map any newly allocated upper memory
;		    pages into the current VMM section (code, data, icode,
;		    or idata)
;
;   ENTRY:	    DS:SI points to new EXE header
;		    DS:BX points to page buffer
;		    DX = 0, if bytes are just to be reserved
;		       != 0, if the page buffer (DS:BX) should be copied
;		    ES=SS=DGROUP
;
;   EXIT:	    nothing
;
;   USES:	    EAX, flags
;
;==============================================================================
PUBLIC CopyPage
CopyPage PROC NEAR

	push	ecx
	push	edi
	mov	eax, [si.e32_pagesize]
	cmp	eax, es:[object_size]	;Q: less than a file page left?
	jbe	short copy_file_pg	;   N:
	mov	eax, es:[object_size]
copy_file_pg:

	call	ReserveMem
	sub	es:[object_size], eax	; dec object size, by # of bytes copied
	pop	edi
	pop	ecx
	ret

CopyPage ENDP

;******************************************************************************
;
;   ReadPage
;
;   DESCRIPTION:
;
;   ENTRY:	    EAX = page #
;		    BX = buffer offset in DS
;		    BP = file handle
;		    DS:SI points to object info from EXE
;
;   EXIT:
;		Carry set if problem
;		Else
;		    EAX = page # - 1
;
;   USES:	    CX, EDX, DI, flags
;
;==============================================================================
PUBLIC ReadPage
ReadPage PROC NEAR

	dec	eax
	push	eax			; page #-1
	push	bx
	mov	edx, [si.e32_pagesize]
	mul	edx
	add	eax, [si.e32_datapage]	; file offset to desired page
	mov	dx, ax
	shr	eax, 16
	mov	cx, ax
	mov	ax, 4200h		; position file
	mov	bx, bp
	call	Position_File

	pop	bx
	jc	short not_partial
	mov	ecx, [si.e32_pagesize]
	call	ReadStruc		; read a data page
	jc	short not_partial

	pop	eax			; get page #-1
	push	eax
	inc	eax
	cmp	eax, [si.e32_mpages]	;Q: last page?
	jb	short not_partialOK	;   N:
	mov	eax, [si.e32_lastpagesize]
	mov	di, bx
	add	di, ax			;
	sub	cx, ax			;      # of bytes to clear
	add	cx, 3
	shr	cx, 2			;      # of dwords to clear (it doesn't
	xor	eax, eax		;      matter if we go too far!)
	push	es
	mov	dx, ds
	mov	es, dx
	rep	stosd
	pop	es
not_partialOK:
	clc
not_partial:
	pop	eax
	ret

ReadPage ENDP


;******************************************************************************
;
;   LoadObject
;
;   DESCRIPTION:
;
;   ENTRY:	    BX is index into object info array
;		    ECX is linear address of object
;		    DS:SI points to new EXE header
;		    DS:EDI points to object rec in EXE file
;		    ES=SS=DGROUP
;
;   EXIT:	    Carry set if load aborted
;
;   USES:
;
;==============================================================================
PUBLIC LoadObject
LoadObject PROC NEAR

	pushad
	mov	es:[page_linear], ecx
	mov	ax, bx
	mov	bx, es:[bx+objects.group_ptr]
	mov	cx, es:[bx.last_handle] ; copy last page info
	mov	es:[last_phys_pgH], cx	;	XMS handle
	mov	ecx, es:[bx.last_gpage] ;	page #
	mov	es:[last_phys_page], ecx
	mov	cx, es:[bx.available]	;	available bytes
	mov	es:[available_bytes], cx

;
; notify debugger of segment loading, if debugger loaded
;
	cmp	word ptr es:[initData.initIDT+4], 0 ;Debugger loaded?
	je	short no_debugger		    ;	N:
	pushad
	shr	ax, 3
	inc	ax			; ax = object #
	mov	edx, [edi.o32_size]	; byte count of object to load
	mov	di, OFFSET DGROUP:seg_load_params
	mov	es:[di.DD_length], edx		    ; fill params record
	mov	es:[di.DD_logical_seg], ax
	mov	cx, es:[bx.grp_segment]
	mov	es:[di.DD_actual_sel], cx
	mov	cx, es:[bx.grp_alias]
	mov	es:[di.DD_alias_sel], cx
	mov	edx, es:[page_linear]
	mov	es:[di.DD_base], edx
	mov	edx, [si.e32_restab]
	inc	edx			; skip length byte
	mov	dword ptr es:[di.DD_name], edx
	mov	word ptr es:[di.DD_name+4], ds

	mov	ah, D386_Load_Segment
	mov	al, ST_device_code
	cmp	cx, VMM_CSEL		;Q: code segment?
	je	short code_loading	;   Y:
	inc	al			;   N: indicate that data is loading
code_loading:
	call	CallDebugger
	popad
no_debugger:

	mov	eax, [edi.o32_size]	; byte count of object to load
	mov	es:[object_size], eax
	add	eax, [si.e32_pagesize]
	dec	eax
	xor	edx, edx
	div	[si.e32_pagesize]	; eax = # of pages in object

	mov	ecx, [edi.o32_mapsize]
	sub	eax, ecx
	push	ax
	mov	eax, [edi.o32_pagemap]

	mov	edi, [si.e32_objmap]
	dec	eax
	shl	eax, 2
	add	edi, eax		; edi points to first entry for object
next_page:
	push	ecx
	push	edi
	movzx	ax, byte ptr [di]	; read the page table entry
	shl	eax, 16
	mov	ah, [di+1]
	mov	al, [di+2]
	mov	bx, PageBufOffset	; buffer offset for working page
	cmp	byte ptr [di+3], ZEROED
	ja	short invalid_page_type
	je	short zero_filled
	cmp	byte ptr [di+3], ITERDATA
	jb	short load_phys_page
	je	short iterated_data
.errnz VALID
.errnz ITERDATA-1
.errnz INVALID-2
.errnz ZEROED-3

invalid_page_type:

iterated_data:
	Debug_Out "iterated_data page"

invalid_page:
	xor	dx, dx
	jmp	short copy_page

zero_filled:
	push	es
	push	eax
	mov	di, ds
	mov	es, di
	xor	eax, eax
	mov	cx, word ptr [si.e32_pagesize]
	shr	cx, 2
	mov	di, bx
	cld
	rep	stosd
	pop	eax
	pop	es
	mov	dl, 1
	jmp	short copy_page

load_phys_page:
	call	ReadPage
	jc	abort_obj_load

	shl	eax, 2
	add	eax, [si.e32_fpagetab]	; si points to index of first fixup
	mov	edx, [eax+4]		; index of next page's first fixup
	mov	edi, [eax]		; edi = index of first fixup
	add	edi, [si.e32_frectab]	; edi points to first fixup
	add	edx, [si.e32_frectab]	; edx points to first fixup of next page
	call	Do_Fixups
	jc	abort_obj_load
	mov	dl, 1

copy_page:
	call	CopyPage

	pop	edi
	add	edi, 4			; next page entry
	pop	ecx
IFDEF DEBUG
	dec	cx
	or	cx, cx
	jnz	next_page
ELSE
	loop	next_page
ENDIF

	pop	cx			; # of pages left to alloc to object
	jcxz	short no_extra_pages	; jump if none
	xor	dx, dx
alloc_extra_page:
	call	CopyPage
	loop	alloc_extra_page

no_extra_pages:
	popad

	push	bx
	mov	bx, es:[bx+objects.group_ptr]
	mov	cx, es:[last_phys_pgH]	; record last page info
	mov	es:[bx.last_handle], cx ;	XMS handle
	mov	ecx, es:[last_phys_page];	page #
	mov	es:[bx.last_gpage], ecx
	mov	cx, es:[available_bytes];	available bytes
	and	cx, NOT 3		; we want the next dword boundary, so
					; reduce the available appropriately
	mov	es:[bx.available], cx
	pop	bx
	clc
	ret

abort_obj_load:
	Debug_Out "Aborted object load"
	add	esp, 0Ah	; Pop EDI, ECX, and AX from stack
	popad
	ret

LoadObject ENDP


;******************************************************************************
;
;   Check_Dup_ID
;
;   DESCRIPTION:    Search the list of loaded devices for device ID duplication
;
;   ENTRY:	    AX = device ID of device to load
;
;   EXIT:	    nothing
;
;   USES:	    flags
;
;==============================================================================
PUBLIC Check_Dup_ID
Check_Dup_ID PROC FAR

	push	si
	push	ds

	mov	si, ss
	mov	ds, si
	mov	[dup_dev_ptr], 0
	cmp	ax, Undefined_Device_ID ;Q: undefined id?
	je	short cdi_exit		;   Y: duplicates okay!
	mov	si, word ptr [initData.device_list]
cdi_lp:
	cmp	[si.DLE_DDB_linear], 0	;Q: end of list?
	je	short cdi_exit		;   Y: no dup found
	cmp	[si.DLE_device_ID], ax	;Q: duplicate device ID?
	je	short cdi_dup		;   Y: yes record list index
	add	si, SIZE Device_List_Entry ;N: check next entry
	jmp	cdi_lp

cdi_dup:
	mov	[dup_dev_ptr], si

cdi_exit:
	pop	ds
	pop	si
	ret
Check_Dup_ID ENDP


;******************************************************************************
;
;   exec_rmode
;
;   DESCRIPTION:    Load the real mode portion of a device driver and
;		    execute it
;
;   ENTRY:	    DS:EDI points to object record of real mode object
;		    ES = DGROUP
;
;   EXIT:	    EDX is reference data
;		    IF Carry clear THEN
;			load protected mode portion of this device & continue
;		    ELSE
;			IF Z flag set THEN
;			    BL = 2, abort load with incompatible device message
;			    BL = 4, abort load with no message
;			ELSE
;			    don't load a protected mode portion, but continue
;			    loading other devices
;
;
;   USES:	    EAX, EBX, ECX, EDX, EDI, Flags
;
;==============================================================================
PUBLIC exec_rmode
exec_rmode PROC FAR

	mov	ecx, [edi.o32_size]	; byte count of object to load
	cmp	ecx, 10000h - PageBufOffset
	ja	rcode_failed		; jump if rmode init too big

	mov	eax, edi
	sub	eax, [si.e32_objtab]
	xor	dx, dx
	mov	cx, SIZE o32_obj
	div	cx
	inc	ax
	xor	dx, dx			; assume 0, is entry point
	cmp	ax, word ptr [si.e32_startobj] ;Q: entry point in rcode object?
	jne	short no_rcode_entry	       ;   N:
	mov	dx, word ptr [si.e32_eip]      ;   Y: use specified entry pt
no_rcode_entry:
	push	dx

	mov	ecx, [edi.o32_mapsize]
	mov	eax, [edi.o32_pagemap]

	push	fs
	mov	bx, PageBufOffset	; buffer offset for working page
	mov	fs, bx			; use fs to temporarily hold page buf adr

	mov	edi, [si.e32_objmap]
	dec	eax
	shl	eax, 2
	add	edi, eax		; edi points to first entry for object
rcode_page:
	push	ecx
	push	edi
	movzx	ax, byte ptr [di]	; read the page table entry
	shl	eax, 16
	mov	ah, [di+1]
	mov	al, [di+2]
	mov	bl, [di+3]
	or	bl, bl
	jz	short load_phys_rcode_page ; jump if physical page
	Debug_Out "loading non-physical page in rcode"
	mov	bx, fs			; buffer offset for working page
	mov	ecx, [si.e32_pagesize]
	jmp	short next_rcode_page

load_phys_rcode_page:
	mov	bx, fs			; buffer offset for working page
	call	ReadPage
	jnc	short next_rcode_page
	pop	edi
	pop	ecx
	pop	fs
	pop	di
	jmp	rcode_failedR

next_rcode_page:
	add	bx, cx
	mov	fs, bx
	pop	edi
	add	edi, 4			; next page entry
	pop	ecx
	loop	rcode_page
	pop	fs
	pop	di			; rcode entry pt

	mov	bx, PageBufOffset	; buffer offset for working page
	shr	bx, 4
	mov	ax, ds
	add	ax, bx			; ax = code seg for rcode
	push	bp			; save file handle
	push	esi
	push	ds
	push	es
	push	ax			; save real mode portion segment
	mov	si, es:[env_seg]
;*******************************************************************
;
; HACK HACK HACK HACK
;
    ;
    ; For QEMM 5.x configured NOEMS with old LoadHi VxD, do not call its
    ;	real mode init, just load it. With 5.x QEMM, the LoadHi real mode
    ;	init doesn't do anything other than the version bind to 3.00 that
    ;	we don't want.
    ;
	test	cs:[loaderData.Exit_Flags],EF_QEMM5xHack
	jz	short NotOldLdHiVxD
	cmp	es:[device_ID],VDD2_Device_ID
	jne	short NotOldLdHiVxD
	mov	edx, es:[ref_data]	; reference data unchanged
	xor	bx,bx
	xor	si,si
	xor	ax,ax			; Device load OK return
IFDEF DEBUG
	jmp	rmode_ret
ELSE
	jmp	short rmode_ret
ENDIF

NotOldLdHiVxD:
;*******************************************************************
	push	cs			; push far ret to "rmode_ret"
	push	OFFSET _TEXT:rmode_ret
	push	10000h - PageBufOffset	; push short return to a far ret ins.
	push	ax			; cs for real mode init code
	push	di			; rcode entry pt
	mov	edx, es:[ref_data]	; initialize reference data
	xor	bx, bx			; flags = 0
	mov	cx, es:[dup_dev_ptr]
	jcxz	short no_dup		; jump if no device ID duplicates
	or	bx, Duplicate_Device_ID
	cmp	es:[start_ini_list], 0	;Q: any INI devices loaded?
	je	short er_int2F_dup	;   N: dup from INT 2F list
	cmp	cx, es:[start_ini_list] ;Q: duplicate part of INT 2F list?
	jae	short er_ini_dup	;   N:
er_int2F_dup:
	or	bx, Duplicate_From_INT2F
er_ini_dup:
no_dup: cmp	es:[start_ini_list], 0	;Q: any INI devices loaded?
	jne	short er_ini_device	;   Y:
	or	bx, Loading_From_INT2F	;   N: flag as an INT 2F device
er_ini_device:
	mov	cx,SEG _TEXT
	shl	ecx,16
	mov	cx,offset _TEXT:rmode_ini_sevice_API
	mov	ds, ax			; point data seg regs to new cs
	mov	es, ax
	mov	ax, DDK_version
	cld				; Make sure direction and int happy for
	sti				;   STUPID guys who forget to set it
IFDEF DEBUG
	pushfd
	cmp	cs:[VxD_RM_Init_Break],0
	je	short NoDevRMD
	pushad
	push	es
	push	ds
	mov	ax,cs
	mov	es,ax
	mov	ax,SEG DGROUP
	mov	ds,ax
	lds	si,ds:[name_ptr]
	mov	di,offset WDEB_DevNm
	mov	cx,WDEB_DevNmSz
	cld
CpDevNm:
	lodsb
	or	al,al
	jz	short NmEnd
	stosb
	loop	CpDevNm
	jmp	short NmDn

NmEnd:
	mov	al," "
	rep	stosb
NmDn:
	mov	si,offset _TEXT:WDEB_B_DevInit
IFNDEF Out_String
EXTRN Out_String:NEAR
ENDIF
	call	Out_String
	pop	ds
	pop	es
	popad
	int	1
NoDevRMD:
	popfd
ENDIF
	ret				; jmp to real mode init code

rmode_ret:				; it will return to here!!!
	cld				; Make sure direction and ints happy
	sti				;   for STUPID loader who might forget
	pop	ds			; make sure DS still points to the
					; real mode portion
	pop	es			; restore DGROUP seg
	push	es

	mov	cx, ax
	and	cx, NOT No_Fail_Message
	jz	short load_ok		; jump if device load should continue
					;	(C = 0 = Device_Load_Ok)
.errnz Device_Load_Ok
	cmp	cx, Abort_Win386_Load	;Q: abort Win386 load?
	jne	short abort_device	;   N:
	mov	bl, 2
	test	ax, No_Fail_Message	;Q: display message?
	jz	short fail_w_msg	;   Y: return bl = 2
	add	bl, 2			;   N: return bl = 4
fail_w_msg:
	xor	cl, cl
	stc				;      return C set & Z set
	jmp	rmode_exit2

abort_device:
	test	ax, No_Fail_Message	;Q: display warning message?
	jnz	short no_fail_msg	;   N:
	push	ds			; save ds
	push	es
	pop	ds			; ds=es
	Warning Device_Not_Loaded, name_ptr
	pop	ds			; restore ds

no_fail_msg:
	or	cl, 1			; make sure Z clear
	stc				; C set & Z clear & check for
					; instance data and exclusion table

load_ok:
	mov	es:[ref_data], edx	; save returned reference data

	pushf
	or	si, si			;Q: instance table?
	jz	short no_instance	;   N:
	push	es
	push	ecx
	push	edx
	movzx	ecx,es:[Limit_seg]
	shl	ecx,4
	les	di, es:[instance_table]
	mov	dx,es
	movzx	edx,dx
	shl	edx,4
	movzx	edi,di
	add	edx,edi
	cld
copy_instance:
	lodsd				; get instance address
	or	eax, eax		;Q: end of list?
	jz	short instance_end	;   N:
	add	edx,4
	cmp	edx,ecx
	ja	short rcode_failed2
	stosd
	lodsw				; get length word
	add	edx,2
	cmp	edx,ecx
	ja	short rcode_failed2
	stosw				; store in new table
	jmp	copy_instance

instance_end:
	add	edx,4
	cmp	edx,ecx
	ja	short rcode_failed2

	pop	edx
	pop	ecx
	pop	es
	mov	word ptr es:[instance_table], di

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;; Bug #1766
;;; these lines can't be here, because ES has already been restored so the
;;; stosd isn't valid - removing them leaves the list unterminated, but
;;; GetInstanceTablePtr null terminates the list before we pass it up to
;;; protected mode.   RAP  5/14/90
;;;	   xor	   eax, eax
;;;	   stosd			   ; always make sure that the table is
;;;					   ; null terminated
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

no_instance:
	or	bx, bx			;Q: pages to exclude?
	jz	short rmode_exit	;   N:

	les	di, es:[first_pg_table]
	mov	si, bx
exclude_pages:
	lodsw
	or	ax, ax			;Q: end of list?
	jz	short rmode_exit	;   Y:
	call	MarkPrivatePage
	jmp	exclude_pages

rmode_exit:
	popf
rmode_exit2:
	pop	es
	pop	ds
	pop	esi
	pop	bp
	ret

rcode_failed2:
	Debug_Out "Real mode portion defined too much instance data"
	pop	edx
	pop	ecx
	pop	es
	popf
	or	cl, 1
	stc				; C set & Z clear
	jmp	short rmode_exit2

rcode_failedR:
	debug_out "Error reading Real mode portion"
IFDEF DEBUG
	jmp	short rcode_failedX
ENDIF
rcode_failed:
	debug_out "Real mode portion too large"
rcode_failedX:
	or	cl, 1
	stc				; C set & Z clear
	ret

exec_rmode ENDP

;******************************************************************************
;
;   Save_Group_Linears
;
;   DESCRIPTION:    Save the current linear address for each group, in case
;		    the device load is aborted by the real mode portion.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================
PUBLIC Save_Group_Linears
Save_Group_Linears PROC NEAR

	push	eax
	push	bx
	push	cx
	push	ds
	mov	cx, es
	mov	ds, cx
	mov	bx, OFFSET DGROUP:code_group
	mov	cx, 4
save_all:
	mov	eax, [bx.grp_linear]
	mov	[bx.save_linear], eax
	add	bx, SIZE Group_Info
	loop	save_all
	pop	ds
	pop	cx
	pop	bx
	pop	eax
	ret

Save_Group_Linears ENDP

;******************************************************************************
;
;   Restore_Group_Linears
;
;   DESCRIPTION:    Restore the linear address for each group as saved with
;		    Save_Group_Linears, called when the device load is aborted
;		    by the real mode portion.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================
PUBLIC Restore_Group_Linears
Restore_Group_Linears PROC NEAR

	push	eax
	push	bx
	push	cx
	push	ds
	mov	cx, es
	mov	ds, cx
	mov	bx, OFFSET DGROUP:code_group
	mov	cx, 4
restore_all:
	mov	eax, [bx.save_linear]
	mov	[bx.grp_linear], eax
	add	bx, SIZE Group_Info
	loop	restore_all
	pop	ds
	pop	cx
	pop	bx
	pop	eax
	ret

Restore_Group_Linears ENDP


;******************************************************************************
;
;   LoadDevice
;
;   DESCRIPTION:    Load a device driver into high memory, performing
;		    fix-ups and relocation
;
;   ENTRY:	    AX is open file handle
;		       file is positioned to start of old EXE hdr
;		    BX = 0, if loading VMM kernel, and entry point should be
;			    returned
;		    BX = 1, if loading a device, and DDB address should be
;			    returned
;		    BX = 2, if loading a child device from Win386.EXE, and
;			    DDB address should be returned
;		    EDX = initial reference data (0, if from INI file, else
;			  what was specified in response to INT 2F broadcast)
;		    DS=ES=SS=DGROUP
;
;   EXIT:	    IF Carry clear
;		      device loaded
;		      AX is still the open file handle
;		      EBX is entry point
;		      CX is device ID
;		      EDX is reference data
;		    ELSE
;		      load failed
;		      BL = 0, continue load process
;		      BL = 1, invalid EXE format
;		      BL = 2, abort load with incompatible device message
;		      BL = 3, abort load with duplicate device message
;		      BL = 4, abort load with no message
;
;   NOTE:	    This routine always leavs the CopyXXX group pointers
;		    for copying things up to the VMM region set to the
;		    current end of the data_group.
;
;   USES:	    EBX, ECX, EDX, EDI, ESI, flags
;
;==============================================================================
PUBLIC	LoadDevice
LoadDevice PROC NEAR

	mov	[device_num], 0
	push	eax
	cmp	bl, 2			;Q: load child device?
	jne	short file_load 	;   N:
	pop	[device_num]		;   Y: save device # passed in ax
	push	0			;      0 ax value stored on stack
	mov	ax, [Win386_file]	;      set ax to master file handle
file_load:
	push	bp
	push	ds
	mov	bp, ax

	mov	[ref_data], edx
	mov	[entryPt_obj], bx	; save entry point type
	lds	bx, [file_buf]
	je	DEBFAR get_child_position; jmp if loading child device
	%OUT IF VMM JUMP TO CODE THAT SEEK TO CONSTANT Combined_Header_Off
	mov	cx, SIZE EXE_HDR
	call	ReadStruc		; read old exe header
	jc	short bad_fileD
	cmp	ax,cx
	jne	short bad_fileD
	cmp	[bx.e_magic], old_magic ;Q: valid EXE file?
	je	old_exe_ok		;   Y:
bad_fileD:
	Debug_Out "invalid EXE file for device"
bad_file:
	mov	bl, 1
	jmp	load_abort_error

check_combined_hdr:
	cmp	es:[entryPt_obj], 0	;Q: loading VMM?
	jne	bad_file		;   N: only VMM can be combined

.errnz w32_magic - e32_magic
	cmp	word ptr [bx.w32_magic], W32MAGIC ;Q: combined EXE file?
	jne	bad_file			  ;   N:
	cmp	[bx.w32_version], DDK_version	  ;Q: valid DDK version in WIN386.EXE?
	jne	bad_file			  ;   N:

	mov	dx, -(SIZE e32_exe)	; backup to start of new header
	or	cx, -1
	mov	ax, 4201h
	mov	bx, bp
	call	Position_File
	jc	bad_file
	push	ds			; read directory
	mov	cx, es
	mov	ds, cx
	mov	bx, es:[child_directory]
	mov	cx, W32_Hdr_Size
	call	ReadStruc
	mov	[device_num], 1 	; VMM is always first entry
	pop	ds
	jc	bad_file
	cmp	ax,cx
	jne	bad_file
	add	bx, SIZE Win386_Combined_EXE_Header
	jmp	short read_child_hdr	; read VMM linear EXE hdr

get_child_position:
	mov	bx, es:[device_num]
	dec	bx
	shl	bx, 4
.errnz (SIZE Win386_Combined_EXE_Entry) - 16
	add	bx, SIZE Win386_Combined_EXE_Header
	add	bx, es:[child_directory]
read_child_hdr:
	mov	dx, word ptr es:[bx.w32_filepos]
	mov	cx, word ptr es:[bx.w32_filepos+2]
	mov	ax, 4200h		; position at start of new header
	xchg	bx, bp
	call	Position_File
	xchg	bx, bp
	jc	bad_file
	mov	cx, word ptr es:[bx.w32_hdrsize]  ; read header & loader info
	cmp	cx, MaxLoaderInfo	;Q: enough buffer for table info?
	jbe	short continue_load	;   Y:
	debug_out "too much table information in device file"
	mov	bl, 2
	jmp	load_abort_error	; jump if Win386 load should be aborted

old_exe_ok:
	mov	dx, word ptr [bx.e_lfanew]
	mov	cx, word ptr [bx.e_lfanew+2]
	mov	ax, 4200h		; position at start of new header
	mov	bx, bp
	call	Position_File
	jc	bad_file

	mov	cx, SIZE e32_exe
continue_load:
	mov	bx, word ptr es:[file_buf]
	call	ReadStruc		; read new exe header
	jc	bad_file
	cmp	ax,cx
	jne	bad_file

	cmp	word ptr [bx.e32_magic], E32MAGIC ;Q: valid EXE file?
	jne	check_combined_hdr

	cmp	[bx.e32_os], DEV386	;Q: 386 device driver?
	jne	bad_file		;   N:

	cmp	[bx.e32_cpu], E32CPU386 ;Q: for 386 or upward compatible?
	jb	bad_file		;   N:

	test	[bx.e32_mflags], E32NOTP ;Q: designated as a LIBRARY?
	jz	bad_file		;   N:

	cmp	[bx.Dev386_DDK_Version], DDK_version ;Q: valid DDK version?
	ja	bad_file		;   N:

	cmp	[bx.Dev386_DDK_Version], 300h ;Q: valid DDK version?
	jb	bad_file		;   N:
;
; at this point we're reasonably sure that the file is a device driver that
; we can load
;

	mov	ax, [bx.Dev386_Device_ID]
	cmp	es:[entryPt_obj], 0	;Q: loading VMM?
	je	short loading_VMM
	cmp	ax, VMM_Device_ID	;Q: same device ID as VMM?
	jne	short chk_dup		;   N:
	mov	bl, 3			;   Y: fail with duplicate device msg
	jmp	load_abort_error

chk_dup:
	call	Check_Dup_ID
loading_VMM:
	mov	es:[device_ID], ax

	mov	si, bx			; ds:si points to header record

	cmp	es:[device_num], 0	;Q: loading child device?
	jne	short tables_read	;   Y: we already read the tables

	mov	ax, 4201h		; get current position
	xor	dx, dx
	xor	cx, cx
	mov	bx, bp
	call	Position_File
	jc	bad_file

	shl	edx, 16
	mov	dx, ax			; edx = current position in file
	mov	ecx, [si.e32_datapage]	; offset to first data page in file
	sub	ecx, edx		; bytes between here and there
	cmp	ecx, MaxLoaderInfo	;Q: enough buffer for table info?
	jbe	short read_tables	;   Y:
	debug_out "too much table information in device file"
	mov	bl, 2
	jmp	load_abort_error	; jump if Win386 load should be aborted

read_tables:
	mov	bx, si
	add	bx, SIZE e32_exe
	call	ReadStruc
	jc	bad_file
	cmp	ax,cx
	jne	bad_file

tables_read:
;
; calculate entry point
;
	cmp	es:[entryPt_obj], 0	;Q: looking for DDB address?
	jne	short find_DDB		;   Y:
	mov	bx, word ptr [si.e32_startobj]
	mov	eax, [si.e32_eip]
	or	bx, bx			;Q: entry point defined?
	jnz	DEBFAR entry_defined	;   Y: bx:eax = entrypt obj:offset
	Debug_Out "no entry point for VMM"
	jmp	load_error		;   N:

find_DDB:   ; we assume that the DDB export is ordinal 1, if not, then device
	    ; is illegal, but we don't validate it here!

	mov	ebx, [si.e32_enttab]
	cmp	[ebx.b32_cnt], 0	;Q: any exports?
IFDEF DEBUG
	jne	short bad_DDB_D00
	Debug_Out "no DDB export in device"
	jmp	load_error
bad_DDB_D00:
ELSE
	je	load_error		;   N:
ENDIF
	mov	al, [ebx.b32_type]
	and	al, NOT TYPEINFO
	cmp	al, ENTRY32		;Q: 32 bit entry?
IFDEF DEBUG
	je	short bad_DDB_D01
	Debug_Out "non-32-bit DDB export in device"
	jmp	load_error
bad_DDB_D01:
ELSE
	jne	load_error		;   N:
ENDIF
	mov	cx, [ebx.b32_obj]	; get ORD 1 object #
	add	ebx, SIZE b32_bundle	; point ebx to first export in bundle
	mov	eax, [ebx.e32_offset]	; get ORD 1 offset
	mov	bx, cx			; bx:eax = ORD 1 obj:offset

entry_defined:
	dec	bx			; convert bx to offset into object table
	shl	bx, 3
	mov	es:[entryPt_obj], bx
	mov	es:[entryPt], eax

;
; determine object order in EXE file
;
	mov	es:[rmode_obj], 0	; assume no real mode section
	call	Save_Group_Linears

	mov	cx, word ptr [si.e32_objcnt]
	cmp	cx, MaxObjects		;Q: too many objects?
IFDEF DEBUG
	jbe	short obj_cnt_ok
	Debug_Out "too many objects in device"
	jmp	load_error
obj_cnt_ok:
ELSE
	ja	load_error		;   Y:
ENDIF
	mov	bx, OFFSET DGROUP:objects
	mov	edi, [si.e32_objtab]	; object 1 in EXE table

scan_objects:
	mov	eax, [edi.o32_flags]	; get object flags
	test	eax, OBJEXEC		;Q: executable object?
	jz	short load_data_object	;   N:
	mov	edx, OFFSET code_group	; assume code object
	test	eax, OBJBIGDEF		;Q: 32 bit code?
	jnz	DEBFAR chk_discardable	;   Y: part of pmode driver
	mov	es:[bx.group_ptr], 0FFFFh ;   N: rmode segment for driver
	mov	es:[rmode_obj], edi	;      save ptr to object data
	jmp	DEBFAR chk_next_object

load_data_object:
	test	eax, OBJSHARED		;Q: shared object?
IFDEF DEBUG
	jnz	SHORT shared_obj
	Debug_Out "not shared object in device"
	jmp	load_error_w_restore	;   N: bad object
shared_obj:
ELSE
	jz	load_error_w_restore	;   N: bad object
ENDIF
	test	eax, OBJBIGDEF		;Q: 32 bit object?
IFDEF DEBUG
	jnz	SHORT not_32_bit
	Debug_Out "not 32-bit object in device"
	jmp	load_error_w_restore	;   N: bad object
not_32_bit:
ELSE
	jz	load_error_w_restore	;   N: bad object
ENDIF
	mov	edx, OFFSET data_group	; assume code object

chk_discardable:
	test	eax, OBJDISCARD 	;Q: I- object (ICODE & IDATA are discardable)?
	jz	short object_identified ;   N: must be CODE or DATA object
	add	dx, SIZE Group_Info	;   Y: point to I- group

object_identified:
%OUT add in handling of pagable groups
	mov	es:[bx.group_ptr], dx	; dx = ptr to group
	mov	ax, es:[edx.grp_segment]
	mov	es:[bx.obj_segment], ax ; obj_segment = grp_segment
	mov	eax, es:[edx.grp_linear]
	mov	es:[bx.obj_linear], eax ; obj_linear = grp_linear
	add	eax, [edi.o32_size]
	add	eax, 3
	and	ax, NOT 3		; eax = next dword boundary in group
					;	after object is loaded
	mov	es:[edx.grp_linear], eax ; update group linear
chk_next_object:
	add	edi, SIZE o32_obj
	add	bx, SIZE Object_Info
IFDEF DEBUG
	dec	cx
	or	cx, cx
	jnz	scan_objects
ELSE
	loop	scan_objects
ENDIF

	xor	edx, edx		; clear reference data
	mov	edi, es:[rmode_obj]
	or	di, di			;Q: real mode section found?
	jz	short no_rmode_obj	;   N:
	call	exec_rmode		;   Y: load & execute real mode portion
	jnc	load_pmode_segs 	; jump if continue loading this device
	jz	load_abort_error	; jump if Win386 load should be aborted
load_error_w_restore:
	call	Restore_Group_Linears	; nothing loaded, so linears can change
	jmp	load_error

no_rmode_obj:
	mov	cx, es:[dup_dev_ptr]
	jcxz	short load_pmode_segs
	cmp	es:[start_ini_list], 0	;Q: any INI devices loaded?
	je	short int2F_dup 	;   N: dup from INT 2F list - FATAL
	cmp	cx, es:[start_ini_list] ;Q: duplicate part of INT 2F list?
	jae	short ini_dup		;   N: dup from INI list - FATAL
	Debug_Out "warning INI duplicate of INT 2F loaded device"
	call	Restore_Group_Linears	; nothing loaded, so linears can change
	jmp	load_error
ini_dup:
int2F_dup:
	mov	bl, 3
	jmp	load_abort_error	;   N:

;
; load the objects of the EXE
;
load_pmode_segs:
	mov	cx, word ptr [si.e32_objcnt]
	xor	bx, bx
	mov	edi, [si.e32_objtab]	; object 1 in EXE table

load_objects:
	cmp	es:[bx+objects.group_ptr], 0FFFFh ;Q: rmode segment for driver?
	je	short skip_obj_load	;   Y: don't load it
	push	cx			; save loop cnt
	mov	ecx, es:[bx+objects.obj_linear]; current base linear address
	cmp	bx, es:[entryPt_obj]	;Q: object of entry pt?
	jne	short not_entry_obj	;   N:
	add	es:[entryPt], ecx	;   Y: add object base to entry point
not_entry_obj:
	call	LoadObject
	pop	cx			; restore loop cnt
IFDEF DEBUG
	jnc	short skip_obj_load
	Debug_Out "LoadObject failed due to fixup failure"
	jmp	short load_error
ELSE
	jc	short load_error
ENDIF

skip_obj_load:
	add	edi, SIZE o32_obj
	add	bx, SIZE Object_Info
	loop	load_objects

	pop	ds
	pop	bp

;
; setup global variables for copying exitcode, loaderdata and page tables into
; the VMM data area
;
	lea	bx, [code_group]
	mov	ecx, [bx.grp_linear]	; current base linear address
	mov	[page_linear], ecx
	mov	cx, [bx.last_handle]	; copy last page info
	mov	[last_phys_pgH], cx	;	XMS handle
	mov	ecx, [bx.last_gpage]	;	page #
	mov	[last_phys_page], ecx
	mov	cx, [bx.available]	;	available bytes
	mov	[available_bytes], cx

	mov	ebx, [entryPt]		; ebx = device's entry point or DDB
	mov	cx, [device_ID] 	; cx = device's claimed ID
	mov	edx, [ref_data] 	; edx = reference data
	pop	eax			; return with AX still = file handle
	clc
	ret

load_error:
	xor	bl, bl
load_abort_error:
	pop	ds
	pop	bp
	pop	eax
	stc
	ret

LoadDevice ENDP


;******************************************************************************
;
;   GetInstanceTablePtr
;
;   DESCRIPTION:    Return ptr to the instance data table built while loading
;		    devices.  Devices that have real mode init portions can
;		    return a table of instance data, if they do, then the
;		    loader copies the device table into a combined table to
;		    pass to the Win386 mmgr
;
;   ENTRY:
;
;   EXIT:	    EAX = segment * 10000h + offset
;
;   USES:
;
;==============================================================================
PUBLIC GetInstanceTablePtr
GetInstanceTablePtr PROC NEAR

	push	di
	push	es
	les	di, [instance_table]
	cmp	di, [instance_start]	;Q: anything stored?
	je	short no_table		;   N:
	mov	dword ptr es:[di], 0	; null terminate
	mov	eax, [instance_table]
	mov	ax, [instance_start]
	clc
	jmp	short gitp_exit

no_table:
	xor	eax, eax
	stc

gitp_exit:
	pop	es
	pop	di
	ret

GetInstanceTablePtr ENDP

;******************************************************************************
;
;   ValidateOverflow
;
;   DESCRIPTION:    Validate that we have not overflowed any of the groups
;		    during load
;
;   ENTRY:
;
;   EXIT:	    Carry Set
;			Error, overflowed a group region
;		    Carry Clear
;			OK
;
;   USES:	    flags
;
;==============================================================================
PUBLIC	ValidateOverflow
ValidateOverflow	PROC NEAR
	push	eax
	cmp	[data_group.grp_linear],Data_Base   ;Q: anything loaded in data group?
	je	short vo_001			    ;	N:
	cmp	[page_linear], Data_Base	    ;	Y: check overflow into data
	ja	short OverflowErrLD
	cmp	[code_group.grp_linear],Data_Base
	ja	short OverflowErrLC
	cmp	[data_group.grp_linear],ICode_Base  ;
	ja	short OverflowErrLD
	jmp	short vo_002
vo_001:
	cmp	[page_linear], ICode_Base
	ja	short OverflowErrLD
	cmp	[code_group.grp_linear],ICode_Base  ; check overflow into icode
	ja	short OverflowErrLC
vo_002:
	cmp	[icode_group.grp_linear],IData_Base
	ja	DEBFAR OverflowErrIC
	cmp	[idata_group.grp_linear],Next_Avail
	ja	DEBFAR OverflowErrID
	clc
OverDone:
	pop	eax
	ret

OverflowErrLD:
IFDEF DEBUG
	debug_out "Overflowed Data group"
	jmp	OverflowErr
ENDIF
OverflowErrLC:
IFDEF DEBUG
	debug_out "Overflowed Code group"
	jmp	OverflowErr
ENDIF
OverflowErrIC:
IFDEF DEBUG
	debug_out "Overflowed Init Code group"
	jmp	short OverflowErr
ENDIF
OverflowErrID:
	debug_out "Overflowed Init Data group"
OverflowErr:
	stc
	jmp	DEBFAR OverDone

ValidateOverflow	ENDP


;******************************************************************************
;
;   CopyPageTables
;
;   DESCRIPTION:    LoadDevice and all CopyMem calls have mapped upper memory
;		    pages into a VMM page table
;
;   ENTRY:	    EAX = 1st page #
;		    EBX = 2nd page #
;		    ECX = 3rd page #
;
;   EXIT:	    EAX = physical address of page dir
;		    EDI = resulting linear address of block copied
;
;   USES:	    EDI, flags
;
;==============================================================================
PUBLIC	CopyPageTables
CopyPageTables PROC NEAR

	shl	eax, 12 		; physical address for page dir
	push	eax

	push	ebx
	push	ecx
	push	dx
	push	ds

	push	di
	push	es
	les	di, [file_buf]
	mov	eax, ebx
	shl	eax, 12 		; physical address for vm1 pt
	mov	ebx, ecx
	shl	ebx, 12 		; physical address for vmm pt
	call	InitPageDir
	pop	es
	pop	di

	mov	ax, P_SIZE
	lds	bx, [file_buf]
	call	CopyMem 		; map page into vmm pt & copy
	push	edi
	mov	es:[initData.pgdir_linear], edi
	lds	bx, es:[first_pg_table]
	call	CopyMem 		; map page into vmm pt & copy
	mov	es:[initData.vm1pt_linear], edi
	lds	bx, es:[VMM_page_table] ; map page into vmm pt & copy
	call	CopyMem
	mov	es:[initData.vmmpt_linear], edi
	pop	edi			; return linear address of page dir

	pop	ds
	pop	dx
	pop	ecx
	pop	ebx
	pop	eax			; return physical address of page dir
	ret

CopyPageTables ENDP

;******************************************************************************
;
;   rmode_ini_sevice_API
;
;   DESCRIPTION:    This is a service entry point who's address is passed to
;		    devices real mode init routines and lets them gain access
;		    to various services.
;
;   ENTRY:
;	AX = Service code
;
;   EXIT:
;	Per service
;
;   USES:
;	Per service
;
;==============================================================================
PUBLIC rmode_ini_sevice_API
rmode_ini_sevice_API PROC FAR
ASSUME	DS:NOTHING, ES:NOTHING, SS:NOTHING

	push	ds
	push	es
	pushad
	mov	bp,sp

Push_es equ word ptr [bp.(SIZE Pushad_Struc)+0]
Push_ds equ word ptr [bp.(SIZE Pushad_Struc)+2]

	push	(SEG DGROUP)
	pop	es
ASSUME	ES:DGROUP
	cmp	ax,0003h	; Get_Profile_Boolean
	je	short GetPro
	cmp	ax,0004h	; Get_Profile_Decimal_Int
	je	short GetPro
	cmp	ax,0005h	; Get_Profile_Hex_Int
	je	short GetPro
	or	ax,ax
	jnz	short NotGetPro
GetPro:
	mov	bx,si
	or	si,si
	jz	short DefProgStrng
	mov	di,offset DGROUP:Buf1
	mov	bx,di
	mov	cx,APIBUFSZ
	cld
CpProgStr:
	lodsb
	stosb
	or	al,al
	jz	short DefProgStrng
	loop	CpProgStr
	mov	byte ptr es:[di-1],0
DefProgStrng:
	mov	si,word ptr [bp.Pushad_EDI]
	mov	di,offset DGROUP:Buf2
	mov	cx,APIBUFSZ
	cld
CpKeyStr:
	lodsb
	stosb
	or	al,al
	jz	short GotKeyStrng
	loop	CpKeyStr
	mov	byte ptr es:[di-1],0
GotKeyStrng:
	mov	si,bx
	mov	di,offset DGROUP:Buf2
	push	es
	pop	ds
	cmp	word ptr [bp.Pushad_EAX],0
	je	short IsGetProStr
	mov	eax,[bp.Pushad_ECX]
	cmp	word ptr [bp.Pushad_EAX],0003h
	je	short IsGetProBool
	cmp	word ptr [bp.Pushad_EAX],0004h
	je	short IsGetProDec
	call	Get_Profile_Hex_Int
	jmp	short ProcRet

IsGetProDec:
	call	Get_Profile_Decimal_Int
	jmp	short ProcRet

IsGetProBool:
	call	Get_Profile_Boolean
ProcRet:
	mov	[bp.Pushad_ECX],eax
	jmp	short ServDone

IsGetProStr:
	call	Get_Profile_String
	jc	short ServDone
	jmp	short ServDoneOKSetProRet

NotGetPro:
	cmp	ax,0001h
	jne	short NotGetProNext
GetProNext:
	cmp	Push_es,SEG DGROUP
	jne	short NotGetProNext
	mov	si,di
	mov	di,offset DGROUP:Buf2
	mov	cx,APIBUFSZ
	cld
CpKeyStr2:
	lodsb
	stosb
	or	al,al
	jz	short GotKeyStrng2
	loop	CpKeyStr2
	mov	byte ptr es:[di-1],0
GotKeyStrng2:
	push	es
	pop	ds
	mov	di,offset DGROUP:Buf2
	mov	dx,word ptr [bp.Pushad_EDX]
	call	Get_Next_Profile_String
	jc	short ServDone
	jmp	short ServDoneOKSetProRet

NotGetProNext:
	cmp	ax,0002h
	jne	short NotSetUglyTSR
SetUglyTSR:
	call	Set_Ugly_TSR_Name
	jmp	short ServDone

ServDoneOKSetProRet:
	mov	Push_es,ds
	mov	word ptr [bp.Pushad_EDX],dx
	clc
ServDone:
	popad
	pop	es
	pop	ds
	ret

NotSetUglyTSR:
	stc
	jmp	short ServDone

rmode_ini_sevice_API ENDP


_TEXT	ENDS

END
