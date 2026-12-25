---
title: "BootStrap (KERNEL)"
description: "BootStrap is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 384) that performs a specific step of the subsystem it belongs to."
keywords:
  - "BootStrap"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/bootstrap-6945a8e1"
sidebar_label: "BootStrap"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BootStrap is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 384) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"BootStrap (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"BootStrap, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bootstrap-6945a8e1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bootstrap-6945a8e1\",\"name\":\"BootStrap\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"BootStrap\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# BootStrap

BootStrap is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 384) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM#L384) |
| Lines | 384-1635 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	BootStrap,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	BootStrap,<PUBLIC,NEAR>
cBegin	nogen

if KDEBUG
	jmp short Hello_WDEB_End
Hello_WDEB:
	db	'Windows Kernel Entry',13,10,0
Hello_WDEB_End:
	push	ax
	push	es
	push	si
	xor	ax, ax
	mov	es, ax
	mov	ax, es:[68h*4]
	or	ax, es:[68h*4+2]
	jz	@F
	mov	ax,cs
	mov	es,ax
	lea	si,Hello_WDEB
	mov	ah,47h
	int	68h
@@:
	pop	si
	pop	es
	pop	ax
endif
	BootTrace	'a'

if ROM
	call	ROMInit 	; BX -> LDT, DS -> RAM DGROUP, SI -> start mem

else

	cmp	ax, "KO"	; OK to boot; set by kernstub.asm
	je	@F
	xor	ax, ax
	retf
@@:

; Set up addressibility to our code & data segments

	mov	MyCSSeg, cs
	mov	MyDSSeg, ds
endif	;ROM

ife ROM
	BootTrace	'b'
	call	SwitchToPMODE	; BX -> LDT, DS -> CS(DS), SI start of memory
	BootTrace	'c'
endif
	ReSetKernelDS

	mov	BaseDsc,si
	call	LDT_Init
	BootTrace	'd'

if SDEBUG

; In protected mode, initialize the debugger interface NOW.  Only real mode
; needs to wait until the global heap is initialized.

	cCall	DebugInit

; In protected mode, define where our temp Code & Data segments are

	mov	ax,codeOffset szModName
	cCall	DebugDefineSegment,<cs,ax,0,cs,0,0>

	mov	ax,codeOffset szModName
	cCall	DebugDefineSegment,<cs,ax,3,ds,0,1>
endif
	BootTrace	'e'

if ROM

; In the ROM version, the DS selector doesn't change from now on, so we
; can tell the debugger where the special kernel data is now.

	cCall	DebugDebug
endif

	BootTrace	'f'

; InitDosVarP just records a few variables, it does no hooking.
;  It does dos version checking and other fun stuff that
;  must be done as soon as possible.

	call	InitDosVarP
	or	ax,ax
	jnz	inited_ok
	Debug_Out "KERNEL: InitDosVarP failed"
	mov	ax,4CFFh		; Goodbye!
	INT21
inited_ok:
	BootTrace	'g'

	push	bx

	mov	bx, WinFlags
ifndef	JAPAN	; should be removed because of IBM dependent code.
		; InitFwdRef routine will set 80x87 status bit in WinFlags
		; and exported location #178.

; Determine if there is a co-processor present.

	int	11h			; get equipment word
	test	al,2			; this is the IBM approved method
	jz	no_80x87		;   to check for an 8087
	or	bh,WF1_80x87
no_80x87:
endif	;NOT JAPAN
	mov	WinFlags,bx

	pop	bx

; Determine if running under Windows/386 or the 286 DOS Extender

	push	bx
	mov	ax,(MultWin386 SHL 8) OR MW3_ReqInstall ; Win/386 install check
	int	2Fh
	BootTrace	'h'
	cmp	al,MW3_ReqInstall_Ret_4 	; Under WIN386 in pmode?
	jnz	NotUnderWin386

	or	Kernel_flags[1],kf1_Win386
	or	byte ptr WinFlags,WF_PMODE or WF_ENHANCED
	jmps	InstallChkDone

NotUnderWin386:
	or	Kernel_flags[2],KF2_DOSX
	or	byte ptr WinFlags,WF_PMODE or WF_STANDARD

InstallChkDone:
	BootTrace	'i'
	pop	bx

	push	cx
	push	di
	push	si
	cld
	mov	cx,8
	smov	es,ds
	mov	di,dataOffset WOAName
	mov	si,dataOffset woa_286
	test	Kernel_flags[2],KF2_DOSX
	jnz	@F
	mov	si,dataOffset woa_386
@@:	rep	movsb
	pop	si
	pop	di
	pop	cx
	BootTrace	'j'

ife ROM 	;--------------------------------------------------------

	mov	ax,cx
	mov	cl,4
	shr	ax,cl
	mov	cpShrunk,ax

; Compute paragraph address of new EXE header from SS:SP

	mov	bx,sp			; SS:SP -> new EXE header

	cCall	get_physical_address,<ss>
	add	ax,bx
	adc	dx,0
	BootTrace	'k'
    if PMODE32
	cCall	alloc_data_sel,<dx,ax,0,0FFFFh>
    else
	cCall	alloc_data_sel,<dx,ax,1000h>
    endif
	BootTrace	'l'

else  ; ROM	---------------------------------------------------------

; Setup selector to ROM Table of Contents

	mov	ax,word ptr [MyLmaROMTOC]
	mov	dx,word ptr [MyLmaROMTOC+2]
	cCall	alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif
	mov	selROMTOC,ax

; Setup another selector to the ROM prototype LDT

	mov	es,ax
	assumes es,nothing

	mov	ax,word ptr es:[lmaROMLDT]
	mov	dx,word ptr es:[lmaROMLDT+2]
	cCall	alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif
	mov	selROMLDT,ax

	mov	ax,es:[FirstROMsel]
	shr	ax,3
	add	ax,es:[cROMsels]
	shl	ax,3			; ax = 1st non-ROM selector
	mov	sel1stAvail,ax

; Setup selector to KERNEL EXE header in ROM.  **ASSUMES KERNEL is 1st
; module in ROM TOC**

	mov	ax,word ptr es:[ModEntries+lmaExeHdr]
	mov	dx,word ptr es:[ModEntries+lmaExeHdr+2]
	cCall	alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif

endif ; ROM	---------------------------------------------------------

	mov	segLoadBlock,ax		; hinitexe:0 -> new EXE header

; calculate the TDB bias

	mov	bx,dataOffset boottdb
	mov	initTDBbias,bx

; calculate the SS bias

	mov	bx,dataOffset stackbottom
	mov	initSSbias,bx

; calculate the initial SP

	mov	si,dataOffset stacktop
	sub	si,dataOffset stackbottom
	mov	initSP,si

	cCall	get_physical_address,<ds>
	add	ax,bx
	adc	dx,0
	BootTrace	'm'
if ROM
	cCall	alloc_data_sel16,<dx,ax,1000h>
	cli
else
	cli
	mov	prev_gmove_SS, ss	; Switch stack while we set up new SS
	smov	ss, ds
	mov	sp, dataOFFSET gmove_stack
	cCall	set_physical_address,<prev_gmove_SS>
	xor	ax, ax
	xchg	ax, prev_gmove_SS
endif
	BootTrace	'n'
	mov	ss,ax			; switch to new stack
	mov	sp,si
	sti

	xor	bp,bp			; zero terminate BP chain.
	sub	si,BOOTSTACKSIZE
	mov	ss:[pStackBot],sp
	mov	ss:[pStackMin],sp
	mov	ss:[pStackTop],si

	cld
	mov	es,topPDB

externB szNoGlobalInit
if ROM	;----------------------------------------------------------------

; In the ROM Windows version, the "allocated" block in the global heap is
; the kernel data segment, not the code segments

	mov	bx,ds			; kernel DS is first busy block
	lsl	bx,bx			; pass its size to GlobalInit
	inc	bx

	cCall	GlobalInit,<MASTER_OBJECT_SIZE,bx,BaseDsc,es:[PDB_block_len]>
	jnc	mem_init_ok

if KDEBUG
	Debug_Out "GlobalInit failed!"
else
	mov	dx, codeoffset szNoGlobalInit
	smov	ds, cs
	mov	ah, 9
	int	21h			; Whine
	mov	ax, 4CFFh
	int	21h			; And exit
;NoGlobalInit	db	"KERNEL: Unable to initialise heap",13,10,'$'
endif

mem_init_ok:

if KDEBUG
	cCall	CheckGlobalHeap
endif

else ;ROM	---------------------------------------------------------

	BootTrace	'o'
	mov	ax, BaseDsc		; Free memory starts after this
	mov	bx,segLoadBlock 	; Make boot image be first busy block
	mov	cx,es:[PDB_block_len]	; cx is end of memory
	mov	dx,MASTER_OBJECT_SIZE
	cCall	GlobalInit,<dx,bx,ax,cx>

	jc	@F			; passed through from ginit
	or	ax,ax
	jnz	mem_init_ok
@@:
	mov	dx, codeoffset szNoGlobalInit
	smov	ds, cs
	mov	ah, 9
	int	21h			; Whine
	mov	ax, 4CFFh
	int	21h			; And exit
;NoGlobalInit	db	"KERNEL: Unable to initialise heap",13,10,'$'

mem_init_ok:
	mov	hLoadBlock,ax		; Save handle to first busy block

endif ;ROM	---------------------------------------------------------
	BootTrace	'p'

	mov	pExitProc.sel,cs
	mov	pExitProc.off,codeOffset ExitKernel

; Find out where we live, and where win.com lives.

	mov	ds,topPDB
	UnSetKernelDS
	mov	bx,ds
	mov	ds,ds:[PDB_environ]
	xor	si,si
	cld
envloop1:
	lodsb
	or	al,al			; end of item?
	jnz	envloop1
	lodsb
	or	al,al			; end of environment?
	jnz	envloop1
	lodsw				; ignore argc, DS:SI -> kernel path

	call	get_windir		; on return, DS:DI -> windir= value

	smov	es,ds

; Record where to find the 'windows' directory.
	BootTrace	'q'

	SetKernelDS
	or	di,di
	jz	no_win_dir_yet
	mov	lpWindowsDir.sel,es
	mov	lpWindowsDir.off,di
	mov	cBytesWinDir,cx
					; Now set pointer to WIN.INI to be
					; in the Windows directory
	push	si
	push	es
	smov	es, ds
	mov	si, dataoffset szUserPro+6
	mov	di, si
	inc	cx
	add	di, cx			; Move up the string WIN.INI
	std
	mov	cx, 4
	rep	movsw
					; Now copy Windows directory
	cld
	mov	cx, cBytesWinDir
	mov	di, dataoffset szUserPro
	lds	si, lpWindowsDir
	UnSetKernelDS
	rep	movsb
	mov	byte ptr es:[di], '\'
	pop	es
	pop	si
	SetKernelDS
	BootTrace	'r'
no_win_dir_yet:

if ROM	;----------------------------------------------------------------

; 'Load' the kernel exe header from ROM.

	mov	si,dataOffset ROMKRNL
	cCall	LKExeHeader,<segLoadBlock,ds,si>
	or	ax,ax
	jnz	hdr_ok
	jmp	bootfail
hdr_ok:

else ;ROM	---------------------------------------------------------

	sub	sp,SIZE OPENSTRUC + 127
	mov	di,sp
	regptr	ssdi,ss,di
	mov	bx,OF_EXIST
	cCall	IOpenFile,<essi,ssdi,bx>
	BootTrace	's'
	inc	ax			; Test for -1
	jnz	opn1			; Continue if success
	mov	dx, codeoffset NoOpenFile
fail1:
	push    dx                      ; Save string pointer
	call    textmode                ; Switch to text mode
	pop     dx
	smov	ds, cs
	mov	ah, 9
	int	21h			; Tell user why we're bailing out
	mov	ax,4CFFh		; Goodbye!
	INT21
opn1:

; Now simulate loading ourselves from memory

; Load new EXE header for KERNEL.EXE from memory

	cCall	LKExeHeader,<segLoadBlock,ssdi>
	BootTrace	't'
	add	sp,SIZE OPENSTRUC + 127
	or	ax,ax
	jnz     @F
	mov	dx, codeoffset NoLoadHeader
	jmp     SHORT fail1
@@:

endif ;ROM	---------------------------------------------------------

	mov	hExeHead,ax
	mov	es,ax

; Record where to find the 'system' directory.

if ROM	;----------------------------------------------------------------

	push	es
	mov	es,selROMTOC		; ROM system dir @ selROMTOC:offSysDir
	mov	di,es:offSysDir
	mov	lpSystemDir.sel,es
	mov	lpSystemDir.off,di
	xor	ax,ax
	mov	cx,-1
	cld
	repne scasb
	not	cx
	dec	cx
	mov	cBytesSysDir,cx
	pop	es

else ;ROM	---------------------------------------------------------

	mov	di,es:[ne_pfileinfo]
	lea	di,es:[di].opFile
	mov	lpSystemDir.sel,es
	mov	lpSystemDir.off,di
	mov	dx,di
	call	GetPureName
	sub	di,dx
	dec	di
	mov	cBytesSysDir,di

endif ;ROM	---------------------------------------------------------
	BootTrace	'u'


; Make room at end of kernel data segment for stack--NOTE:  DGROUP is
; assumed to be segment 4!

	mov	bx,es:[ne_segtab]
ife ROM
	add	es:[bx+(3*size NEW_SEG1)].ns_minalloc,EXTRASTACKSIZE
endif


; Determine size of kernel's largest discardable code segment

	xor	ax,ax				; No max yet.
	mov	cx,es:[ne_cseg]
get_largest_loop:
	test	es:[bx].ns_flags,NSDATA		; Code segment?
	jnz	not_disc_code
	.errnz	NSCODE
	test	es:[bx].ns_flags,NSDISCARD	; Discardable?
	jz	not_disc_code			; No, ignore.
	mov	dx,es:[bx].ns_minalloc		; Yes, get size
	add	dx,0Fh				; in paragraphs
	shr	dx,1
	shr	dx,1
	shr	dx,1
	shr	dx,1
	cmp	ax,dx			; Biggest NR Seg?
	jae	not_disc_code
	mov	ax,dx
not_disc_code:
	add	bx,SIZE NEW_SEG1
	loop	get_largest_loop
no_NR_segments:
	cmp	ax,es:[ne_swaparea]
	jbe	leave_it_be
	mov	es:[ne_swaparea],ax
leave_it_be:
	BootTrace	'v'


ife ROM ;----------------------------------------------------------------

; Allocate memory for kernel segments

	cCall	LKAllocSegs,<es>
	mov	oNRSeg,ax
	mov	oMSeg, bx		; Misc segment
	mov	es,hExeHead


; If this is a pMode debug version, the code and data segments have already
; been defined to the debugger once.  We're about to LoadSegment and define
; these segments again in their final location.  Use a special form of
; DebugFreeSegment to force the debugger to pull out any breakpoints in these
; segments.  If we don't do this, any existing breakpoints become INT 3's
; in the new copy of the segment and the code has to be patched by hand.
; If only the debugger was smart enough to 'move' the breakpoints when it
; saw a second define for an already loaded segment...

if SDEBUG

	cCall	DebugFreeSegment,<cs,-1>
	cCall	DebugFreeSegment,<MyCSDS,-1>
endif

; Load kernel code segment 1 (resident code)

	mov	si,1
	mov	ax,-1			; Indicate loading from memory
	cCall	LoadSegment,<es,si,cs,ax>
	or	ax,ax
	jnz	ll1
fail2:	jmp	bootfail
ll1:
	mov	segNewCS,ax		; Save new CS value


; Load kernel data segment (segment 4)

	mov	si,4
	mov	ax,-1
	cCall	LoadSegment,<hExeHead,si,ds,ax>
	or	ax,ax
	jz	fail2

	BootTrace	'w'


; locate the stack in the new segment

	mov	bx,ax
	mov	si,initSP
	add	si,EXTRASTACKSIZE

else ;ROM	---------------------------------------------------------

	cCall	SetOwner,<ds,hExeHead>	  ;Who owns ya baby?
	cCall	SetROMOwner,<cs,hExeHead> ;IGROUP isn't loaded, but needs owner

; locate the stack at the end of the data segment

	mov	ax, ds
	mov	bx, ax
	mov	si, initSP
	add	si, ROMEXTRASTACKSZ

endif ;ROM	---------------------------------------------------------


	cCall	get_physical_address,<ax>
	add	ax,initSSbias
	adc	dx,0
	sub	ax,10h
	sbb	dx,0
	or	ax,10h
	cli
	mov	prev_gmove_SS, ss	; Switch stack while we set up new SS
	smov	ss, ds
	mov	sp, OFFSET gmove_stack
	cCall	set_physical_address,<prev_gmove_SS>
	push	bx
	mov	bx, si
	xor	cx, cx			; cx:bx=stack len (for set_sel_limit)
	cCall	set_sel_limit,<prev_gmove_SS>
	pop	bx
	xor	ax, ax
	xchg	ax, prev_gmove_SS
	mov	ss,ax			; Switch to new stack location
	mov	sp,si
	sti
	mov	ax,bx


; zero the new TDB

	push	ax

	cCall	get_physical_address,<ax>
	add	ax,initTDBbias
	adc	dx,0
    if PMODE32
YAH_WELL =	(SIZE TDB+15) and NOT 15
	cCall	alloc_data_sel,<dx,ax,0,YAH_WELL>
    else
YAH_WELL =	(SIZE TDB+15)/16
	cCall	alloc_data_sel,<dx,ax,YAH_WELL>
    endif
	mov	es,ax
	xor	ax,ax
	mov	di,ax
	mov	cx,SIZE TDB
	cld
	rep	stosb
	pop	ax

; put the limits in the stack

	xor	bp,bp				; zero terminate BP chain.
	mov	ss:[pStackBot],sp
	mov	ss:[pStackMin],sp
	mov	ss:[pStackTop],10h
	mov	ss:[0],bp		; To mark this stack as NOT linked
	mov	ss:[2],bp		;  to another, see PatchStack.
	mov	ss:[4],bp

; initialize the new TDB

	sub	sp,SIZE TASK_REGS
	mov	es:[TDB_taskSS],ss
	mov	es:[TDB_taskSP],sp
	mov	cx,topPDB
	mov	es:[TDB_PDB],cx			; save new PDB
	mov	es:[TDB_DTA].off,80h		; set initial DTA
	mov	es:[TDB_DTA].sel,cx
	mov	bx,1				; BX = 1
	mov	es:[TDB_nEvents],bx		; Start this guy up!
	mov	es:[TDB_pModule],-1		; EMS requires -1
	mov	bx,winVer
	mov	es:[TDB_ExpWinVer],bx		; Windows Version #
	mov	es:[TDB_sig],TDB_SIGNATURE	; Set signature word.

; initialize the task BP and DS

	push	es
	les	bx,dword ptr es:[TDB_taskSP]
	mov	es:[bx].TASK_BP,bp		; initial BP = 0
	mov	es:[bx].TASK_DS,bp		; initial DS = 0
	pop	es

ife ROM  ;---------------------------------------------------------------

	mov	ds,ax			; switch to new DS segment
	mov	ax,segNewCS		; recover new CS value

	push	cs			; to free the selector

; do a far return to the new code segment

	push	ax
	mov	ax,codeOffset new_code
	push	ax
	ret_far				; FAR return to new code segment

	public new_code
new_code:

	pop	ax
	push	es
	cCall	free_sel,<ax>			; Free old CS selector
	cCall	IPrestoChangoSelector,<cs,MyCSAlias>	; Change our CS Alias

	mov	es,MyCSAlias			; Change MyCSDS to new DS
	assumes es,CODE
	mov	ax,ds
	xchg	ax,es:MyCSDS
	assumes es,nothing
	cCall	free_sel,<ax>			; Free old DS selector

	call	DebugDebug		; do after MyCSDS changes

	mov	pExitProc.sel,cs	; reset this!!

;;;	pusha
;;;	cCall	get_physical_address,<cs>
;;;	add	ax, codeOffset end_page_locked
;;;	adc	dx, 0
;;;	mov	bx, dx
;;;	mov	cx, ax
;;;	mov	di, cs
;;;	lsl	di, di
;;;	sub	di, codeOffset end_page_locked
;;;	xor	si, si
;;;	mov	ax, 0601h
;;;	int	31h    			; Unlock some of Kernel!
;;;	popa

	cCall	SelToSeg,<ds>		; Save DS segment value
	mov	MyDSSeg,ax

	cCall	SelToSeg,<cs>		; Set segment equivalent
	mov	MyCSSeg, ax

; calculate the maximum amount that we will allow SetSwapAreaSize to set

	mov	ax,-1			; They can only harm themselves.


else ;ROM	---------------------------------------------------------

	push	es			; code below expects this on stack

	mov	ax,-1			; They can only harm themselves.

endif ;ROM	---------------------------------------------------------

	mov	MaxCodeSwapArea,ax

; Allocate a handle for WIN.INI

	xor	ax,ax
	mov	bx,GA_SHAREABLE shl 8 OR GA_MOVEABLE
	cCall	IGlobalAlloc,<bx,ax,ax>
	mov	[WinIniInfo.hBuffer], ax
	or	ax,ax
	jz	nowinini
	mov	bx,ax			; put handle into base register
	mov	ax,hExeHead
	mov	es,ax
	call	set_discarded_sel_owner
					; Set up the filename
	mov	word ptr [WinIniInfo.lpProFile], dataoffset szUserPro
	mov	word ptr [WinIniInfo.lpProFile][2], ds
nowinini:

; Allocate a handle for Private Profiles

	xor	ax,ax
	mov	bx,GA_SHAREABLE shl 8 OR GA_MOVEABLE
	cCall	IGlobalAlloc,<bx,ax,ax>
	mov	[PrivateProInfo.hBuffer],ax
	or	ax,ax
	jz	noprivate
	mov	bx,ax			; put handle into base register
	mov	ax,hExeHead
	mov	es,ax
	call	set_discarded_sel_owner
noprivate:


ife ROM ;----------------------------------------------------------------

; Now shrink off exe header and segment 1 of KERNEL.EXE

	mov	si,2			; Segment number
	xor	ax,ax
	xchg	oNRSeg,ax
nofastboot:
	sub	ax,cpShrunk
	mov	cpShrink,ax		; Amount to shrink by
	cCall	MyLock,<hLoadBlock>
	mov	bx,ax
	xchg	segLoadBlock,ax
	cCall	get_physical_address,<ax>
	mov	cx,dx
	xchg	bx,ax
	cCall	get_physical_address,<ax>
	sub	bx,ax
	sbb	cx,dx
	REPT	4
	shr	cx,1
	rcr	bx,1
	ENDM
	mov	ax,bx
	add	cpShrink,ax
	push	ax
	cCall	Shrink
	pop	ax
	sub	cpShrunk,ax

; Load kernel code segment 2 (non-resident code)

	cCall	MyLock,<hLoadBlock>
	mov	bx,-1			; Indicate loading from memory
	cCall	LoadSegment,<hExeHead,si,ax,bx>
	or	ax,ax
	jnz	ll2
	pop	es
	jmp	bootfail
ll2:

	inc	si			; On to segment 3
	xor	ax, ax
	xchg	ax, oMSeg		; Once back only!
	or	ax, ax
	jnz	nofastboot

else ;ROM	---------------------------------------------------------

; The ROM kernel 'loads' the other two kernel segments now.  Currently
; LoadSegment does little more than define the segment to the debugger
; which has already been done for the primary code & data segments.

	cCall	LoadSegment,<hExeHead,2,0,-1>
	cCall	SetROMOwner,<ax,hExeHead>

	cCall	LoadSegment,<hExeHead,3,0,-1>
	cCall	SetROMOwner,<ax,hExeHead>

endif ;ROM	---------------------------------------------------------

	pop	es

	call	genter
	smov	ds, es
	UnSetKernelDS
	SetKernelDS	es
     ;;;mov	ax,EMScurPID	       ; In case an EMS fast boot is going down.
     ;;;mov	ds:[TDB_EMSPID],ax

     ;;;mov	ax,ds:[TDB_EMSPID]
     ;;;mov	PID_for_fake,ax
     ;;;mov	EMScurPID,ax
	mov	curTDB,ds
	mov	headTDB,ds
	push	es

					; vectors
SaveVec	MACRO	vec
	mov	ax, 35&vec
	DOSCALL
	mov	[di.off], bx
	mov	[di.sel], es
	add	di, 4
	ENDM

	push	di
	mov	di, TDB_INTVECS
	SaveVec	00h
	SaveVec	02h
	SaveVec	04h
	SaveVec 06h
	SaveVec	07h
	SaveVec	3Eh
	SaveVec	75h
	pop	di


	cCall	SaveState,<ds>
	pop	es
	mov	ds,pGlobalHeap
	call	gleave
	UnSetKernelDS	es

	mov	ax, 32			; Kernel wants a big handle table
	cCall	SetHandleCount,<ax>

	SetKernelDS

;
; The following variable initialization is done here to avoid having
; relocations in Kernel's data segment.
;
	mov	lpInt21.off,codeOFFSET Int21Handler
	mov	lpInt21.sel,cs

;
; Before we hook exception handlers, make sure the DPMI exception
; handler stack is set up the way Windows likes it.
;
	mov	bl,6
	mov	ax,0202h		; DPMI get exception handler vector
	int	31h
	push	cx
	push	dx

	mov	cx,cs
	lea	dx,fixing_stack
	mov	bl,6
	mov	ax,0203h		; DPMI set exception handler vector
	int	31h

	pop	dx
	pop	cx
;
; Generate an invalid opcode exception fault.  This causes DPMI to call
; our "exception handler."
;
	db	0fh,0ffh
fixing_stack:
	push	bp
	mov	bp,sp		; BP -> BP RETIP RETCS EC IP CS FL SP SS
;
; Restore the previous invalid exception handler vector.
;
	mov	bl,6
	mov	ax,0203h
	int	31h
;
; Replace the return address on the DPMI fault handler routine with
; our exit code.
;
	lea	ax,done_fixing_stack
	mov	[bp+8],ax
	mov	[bp+10],cs

	lea	ax,[bp+16]
	mov	ss:[pStackBot],ax
	mov	ss:[pStackMin],sp
	mov	ss:[pStackTop],offset pStackBot + 150

	mov	sp,bp
	pop	bp
	retf

done_fixing_stack:

ife ROM
	mov	es, MyCSAlias
	assumes es, CODE
endif


; Hook not present fault for segment reloader.

	mov	ax,0202h		; Record old not present fault.
	mov	bl,0Bh
	int	31h
	mov	prevInt3Fproc.off,dx
	mov	prevInt3Fproc.sel,cx

	mov	ax,0203h		; Hook not present fault.
	mov	cx,cs
	mov	dx,codeOffset SegmentNotPresentFault
	int	31h

; Hook GP fault in order to terminate app.

	mov	bl, 0Dh			; GP Fault
	mov	ax, 0202h
	int	31h
	mov	prevInt0Dproc.off, dx
	mov	prevInt0Dproc.sel, cx

	mov	ax, 0203h
	mov	cx, cs
	mov	dx, codeOffset GPFault
	int	31h

; Hook invalid op-code in order to terminate app.

	mov	bl, 06h 		; invalid op-code
	mov	ax, 0202h
	int	31h
	mov	prevIntx6proc.off, dx
	mov	prevIntx6proc.sel, cx

	mov	ax, 0203h
	mov	cx, cs
	mov	dx, codeOffset invalid_op_code_exception
	int	31h

; Hook stack fault in order to terminate app.

	mov	bl, 0Ch 		; stack fault
	mov	ax, 0202h
	int	31h
	mov	prevInt0Cproc.off, dx
	mov	prevInt0Cproc.sel, cx

	mov	ax, 0203h
	mov	cx, cs
	mov	dx, codeOffset StackFault
	int	31h

; Hook bad page fault in order to terminate app.

	mov	bl, 0Eh 		; page fault
	mov	ax, 0202h
	int	31h
	mov	prevInt0Eproc.off, dx
	mov	prevInt0Eproc.sel, cx

	mov	ax, 0203h
	mov	cx, cs
	mov	dx, codeOffset page_fault
	int	31h

	assumes es, nothing

; Do a slimy fix-up of __WinFlags containing processor and protect mode flags

	xor	ax,ax
	mov	dx,178
	cCall	GetProcAddress,<hExeHead,ax,dx>
	mov	ax,WinFlags
	mov	es:[bx],ax

ife ROM ;--------------------------------

; Can't do slimy fix-ups in ROM--already done by ROM Image Builder

; Do a very slimy fix-up of the runtime constant __0000h

	cCall	GetProcAddress,<hExeHead,0,183>
	mov	si,bx
	mov	bx,00000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __0040h

	cCall	GetProcAddress,<hExeHead,0,193>
	mov	si,bx
	mov	bx,00040h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __ROMBIOS

	cCall	GetProcAddress,<hExeHead,0,173>
	mov	si,bx
	mov	bx,0F000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __F000h

	cCall	GetProcAddress,<hExeHead,0,194>
	mov	si,bx
	mov	bx,0F000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __A000h

	cCall	GetProcAddress,<hExeHead,0,174>
	mov	si,bx
	mov	bx,0A000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __B000h

	cCall	GetProcAddress,<hExeHead,0,181>
	mov	si,bx
	mov	bx,0B000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __B800h

	cCall	GetProcAddress,<hExeHead,0,182>
	mov	si,bx
	mov	bx,0B800h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __C000h

	cCall	GetProcAddress,<hExeHead,0,195>
	mov	si,bx
	mov	bx,0C000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __D000h

	cCall	GetProcAddress,<hExeHead,0,179>
	mov	si,bx
	mov	bx,0D000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

; Do a very slimy fix-up of the runtime constant __E000h

	cCall	GetProcAddress,<hExeHead,0,190>
	mov	si,bx
	mov	bx,0E000h
	mov	ax,2
	int	31h
	mov	es:[si],ax

endif	;ROM	-------------------------

	cCall	SetUserPro		; Get WIN.INI filename from environment

	CheckKernelDS

; Free high memory copy of KERNEL.EXE

ife ROM
	cCall	IGlobalFree,<hLoadBlock>
	mov	hLoadBlock,ax
else
	xor	ax, ax
endif

if PMODE32
		.386
	mov	fs, ax
	mov	gs, ax
		.286p
endif

	cmp	lpWindowsDir.sel,ax
	jnz	got_win_dir
	mov	si,dataOffset szUserPro
	mov	di,dataOffset [WinIniInfo.ProBuf]
	cCall	IOpenFile,<dssi,dsdi,OF_PARSE>
	lea	di,[di].opfile
	mov	lpWindowsDir.sel,ds
	mov	lpWindowsDir.off,di
	mov	dx,di
	call	GetPureName
	sub	di,dx
	dec	di
	mov	cBytesWinDir,di
got_win_dir:


; Under win 2.11 we allowed the ":" syntax to replace the shell.
;  We no longer allow this, however to avoid messing up people
;  with batch files that have ":" in them we will strip the
;  ":" out of the command line.  But we retain the :: syntax
;  for the OS/2 VM!!

; We also do the check for the /b switch here.  This puts us in "diagnostic
;  mode and we set a flag to say this.  Later, we will call the DiagInit()
;  function to open the log file, etc.

	push	ds
	cld
	mov	ds,topPDB
	UnSetKernelDS
	push	ds
	pop	es
	mov	si,80h
	xor	ax,ax
	lodsb
	or	al,al
	jz	no_colon
	mov	cx,ax
@@:	lodsb
	cmp	al,' '
	loopz	@B
	cmp	al,':'
	jnz	no_colon
	cmp	byte ptr [si],':'
	jz	no_colon
	mov	byte ptr [si][-1],' '
no_colon:
        cmp     al,'/'                  ;Switch character?
        je      CheckSwitch             ;Yes
        cmp     al,'-'                  ;Other switch character?
        jne     NoSwitch                ;Nope.
CheckSwitch:
        lodsb                           ;Get next char
        or      al,32                   ;Convert to lowercase if necessary
        cmp     al,'b'                  ;Diagnostic mode?
        jnz     NoSwitch                ;Nope
        cCall   DiagInit                ;Initialize diagnostic mode
        mov     WORD PTR [si-2],2020h   ;Blank out the switch
NoSwitch:
	pop	ds
	ReSetKernelDS

        ;** We want to grow the SFT *before* loading the modules,
        ;**     not after, like was the case previous to win3.1
	call	GrowSFTToMax		;add to SFT chain in p mode

if 1
; old ldinit.c

	cld
	push	ds
	smov	es,ds
	xor	ax,ax
	xor	cx,cx
	mov	ds,topPDB
	UnSetKernelDS
	mov	si,80h
	lodsb
	or	al,al
	jz	gwaphics_done
	mov	cl,al
	lodsb
	cmp	al,' '
	mov	al,ah
	jnz	gwaphics_done
	lodsb
	cmp	al,':'
	mov	al,ah
	jnz	gwaphics_done
	lodsb
	cmp	al,':'
	mov	al,ah
	jnz	gwaphics_done

	mov	di,dataOffset app_name

find_delineator:
	lodsb
	stosb
	cmp	al,' '
	ja	find_delineator
	mov	es:[di][-1],ah
	mov	ds:[80h],ah		; assume no arguments
	jnz	gwaphics_done

	add	cx,82h
	sub	cx,si
	smov	es,ds
	mov	di,80h
	mov	al,cl
	stosb
	rep	movsb

gwaphics_done:
	pop	ds
	ReSetKernelDS
	or	ax,ax
	jz	@F
	mov	graphics,0
@@:
else
	cld
	xor	ax,ax
	xor	bx,bx
endif
	jmps	SlowBoot


bootfail:
	mov	al,1
	cCall	ExitKernel,<ax>
cEnd nogen
```
## Description

- **Inferred:** 1252 lines of masm-win assembly. The body contains 72 call/jump instructions and references 17 registers.
- Calls: ROMInit, SwitchToPMODE, LDT_Init, DebugInit, DebugDefineSegment, DebugDebug, InitDosVarP, get_physical_address, alloc_data_sel, alloc_data_sel16.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 45 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (3 `cli` instructions found).

### Complexity

**Inferred:** 45 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BH, BL, BP, BX, CL, CS, CX, DI, DS, DX, ES, SI, SP, SS |
| Push / pop | 29 / 27 |
| Stack adjustment | SIZE, SIZE, SIZE |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ROMInit](/functions/win31-core-kernel/rominit-7bb9cabb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 413 | call | confirmed |
| [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 431 | call | confirmed |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 437 | call | confirmed |
| [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 445 | call | confirmed |
| [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 450 | call | confirmed |
| [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 453 | call | confirmed |
| [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 462 | call | confirmed |
| [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 471 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 548 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 553 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 555 | call | confirmed |
| [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 565 | call | confirmed |
| [HocusROMBase](/functions/win31-core-kernel/hocusrombase-61545ab5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 567 | call | confirmed |
| [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 578 | call | confirmed |
| [HocusROMBase](/functions/win31-core-kernel/hocusrombase-61545ab5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 580 | call | confirmed |
| [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 595 | call | confirmed |
| [HocusROMBase](/functions/win31-core-kernel/hocusrombase-61545ab5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 597 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 620 | call | confirmed |
| [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 625 | call | confirmed |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 632 | call | confirmed |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 660 | call | confirmed |
| [CheckGlobalHeap](/functions/win31-core-kernel/checkglobalheap-8a7c055f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 678 | call | confirmed |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 688 | call | confirmed |
| [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 728 | call | confirmed |
| [LKExeHeader](/functions/win31-core-kernel/lkexeheader-c2f6c232) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 772 | call | confirmed |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 784 | call | confirmed |
| [TextMode](/functions/win31-core-kernel/textmode-b73d8b57) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 791 | call | confirmed |
| [LKExeHeader](/functions/win31-core-kernel/lkexeheader-c2f6c232) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 804 | call | confirmed |
| [GetPureName](/functions/win31-core-kernel/getpurename-d520c12f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 843 | call | confirmed |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 895 | call | confirmed |
| [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 912 | call | confirmed |
| [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 913 | call | confirmed |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 920 | call | confirmed |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 932 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 947 | call | confirmed |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-d92b630a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 948 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 960 | call | confirmed |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 970 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 974 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 988 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 993 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 996 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1059 | call | confirmed |
| [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1060 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1067 | call | confirmed |
| [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1069 | call | confirmed |
| [SelToSeg](/functions/win31-core-kernel/seltoseg-61bbce82) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1087 | call | confirmed |
| [SelToSeg](/functions/win31-core-kernel/seltoseg-61bbce82) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1090 | call | confirmed |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1112 | call | confirmed |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1119 | call | confirmed |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1129 | call | confirmed |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1136 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1150 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1153 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1156 | call | confirmed |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1166 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1172 | call | confirmed |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1174 | call | confirmed |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1193 | call | confirmed |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-d92b630a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1194 | call | confirmed |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1196 | call | confirmed |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-d92b630a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1197 | call | confirmed |
| [genter](/functions/win31-core-kernel/genter-fd4a2bd4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1203 | call | confirmed |
| [SaveState](/functions/win31-core-kernel/savestate-11572fb1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1238 | call | confirmed |
| [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1241 | call | confirmed |
| [SetUserPro](/functions/win31-core-kernel/setuserpro-d72af397) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1484 | call | confirmed |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1491 | call | confirmed |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1508 | call | confirmed |
| [GetPureName](/functions/win31-core-kernel/getpurename-d520c12f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1513 | call | confirmed |
| [DiagInit](/functions/win31-core-kernel/diaginit-30178edb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1560 | call | confirmed |
| [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1568 | call | confirmed |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1634 | call | confirmed |

## Related functions

- [new_code](/functions/win31-core-kernel/new-code-7371a3f7) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) — WIN31/CORE/KERNEL/LDBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
