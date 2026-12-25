---
title: "BootDone (KERNEL)"
description: "BootDone is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2211) that performs a specific step of the subsystem it belongs to."
keywords:
  - "BootDone"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/bootdone-6a749c8a"
sidebar_label: "BootDone"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BootDone is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2211) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"BootDone (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"BootDone, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bootdone-6a749c8a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bootdone-6a749c8a\",\"name\":\"BootDone\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"BootDone\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# BootDone

BootDone is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2211) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM#L2211) |
| Lines | 2211-2398 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	BootDone,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	BootDone,<PUBLIC,NEAR>
cBegin	nogen

	SetKernelDS

if KDEBUG

; Get win.ini [Windows] DebugOptions
        GPI     szWindows, szDebugOptions, DebugOptions
; Get win.ini [Windows] DebugFilter
        GPI     szWindows, szDebugFilter, DebugFilter

; Now set various internal flags based on DebugOptions

        xor     ax,ax
        test    DebugOptions,DBO_CHECKHEAP
        jz      @F
        inc     ax
@@:
	mov	es,pGlobalHeap
	mov	es:[hi_check],ax

        test    DebugOptions,DBO_CHECKFREE
        jz      @F
	or	Kernel_flags,kf_check_free
@@:
ifdef DISABLE
        xor     ax,ax
        test    DebugOptions,DBO_LOADTRACE
        jz      @F
	mov	fLoadTrace, al
@@:
endif ; DISABLE
        test    DebugOptions,DBO_DISABLEGPTRAPPING
        jz      wants_trapping

	mov	ax,0203h		; Reset GP fault.
	mov	bl,0Dh
	mov	cx,prevInt0Dproc.sel
	mov	dx,prevInt0Dproc.off
	int	31h

	mov	ax,0203h		; Reset invalid op-code exception.
	mov	bl,06h
	mov	cx,prevIntx6proc.sel
	mov	dx,prevIntx6proc.off
	int	31h

	mov	ax,0203h		; Reset page fault.
	mov	bl,0Eh
	mov	cx,prevInt0Eproc.sel
	mov	dx,prevInt0Eproc.off
	int	31h
wants_trapping:

if SWAPPRO
	GPI	szKernel, szSwapPro, 1, nostore
	mov	fSwapPro, al

	mov	bx,TopPDB
	mov	ah,50h
	pushf
	cli
	call	prevInt21Proc

	lea	dx,szSwapFile
	xor	cx,cx
	mov	ah,3Ch
	pushf
	cli
	call	prevInt21Proc
	mov	hSwapPro,ax

	mov	bx,cur_dos_pdb
	mov	ah,50h
	pushf
	cli
	call	prevInt21Proc
endif
	GPI	szKernel, szChecksum, 1, nostore
	mov	fChkSum,al

	GPI	szKernel, sz80x87, 0, nostore
	or	ax,ax
	jz	wants_8087
	mov	f8087,0
	and     WinFlags,NOT WF1_80x87  ;Turn off corresponding WinFlags bit
wants_8087:
	GPI	szKernel, szFastFP, 1, nostore
	mov	fastFP, al

	GPI	szKernel, szSweepFreak, 500, nostore
else
	mov	ax, 500
endif	; KDEBUG

	or	ax,ax
	jz	nolrusweep

	test	WinFlags[1], WF1_PAGING
	jnz	short nolrusweep

	mov	bx,codeOffset lrusweep
	regptr	csbx,cs,bx
	xor	dx,dx
	cCall	pTimerProc,<dx,ax,csbx>
nolrusweep:

if SDEBUG
	GPI	szKernel, szEMSDebug, 0, nostore
	or	ax,ax
	jz	no_EMS_debug_wanted
	or	Kernel_flags,kf_EMS_debug
no_EMS_debug_wanted:
endif

if LDCHKSUM
	cCall	ValidateCodeSegments
endif

if KDEBUG
	mov	fCheckFree,0

ife PMODE32
	call	init_free_to_CCCC
endif

endif

; Get the shell name from SYSTEM.INI

	GPPS	BootSect, szgrab_386, szgrab_386, grab_name, 128, BootFile

	mov	es,curTDB		; ES = TDB of fake task
	push	es
	cCall	DeleteTask,<es> 	; Flush bogus task
	pop	es
	xor	dx,dx
	mov	es:[TDB_sig],dx 	; Clear signature word.
	mov	curTDB,dx		; Let someone else be current task

; switch to the temp stack since we're about to Realloc the present one away

	mov	ax, ss

	cli
	SetKernelDS	ss
	mov	sp,dataOffset gmove_stack
	sti

	cCall	free_sel,<ax>


; Shrink DGROUP down to its post initialization size

	mov	cx,dataOFFSET beg_emsdata	; don't need EMS data
need_EMS_data:

	cCall	IGlobalReAlloc,<ds,dx,cx,dx>	 ; Realloc DGROUP

	xor	dx,dx


; Now shrink the resident CODE segment

ife ROM
	mov	cx,codeOFFSET beg_emscode   ; dont need EMS code
need_EMS_code:

;	cCall	IGlobalReAlloc,<cs,dxcx,dx>
;	jmps	BootSchedule	      ; Jump to schedule first app

	push	cs		; Arguments to GlobalReAlloc
	push	dx
	push	cx
	push	dx
	push	cs		; Where GlobalReAlloc will eventually return
	mov	ax,codeOFFSET BootSchedule
	push	ax
	jmp	near ptr IGlobalReAlloc  ; Jump to GlobalReAlloc

else ;ROM

	jmp	BootSchedule
endif
	UnSetKernelDS	ss
	UnSetKernelDS
cEnd	nogen
```
## Description

- **Inferred:** 188 lines of masm-win assembly. The body contains 7 call/jump instructions and references 12 registers.
- Calls: ValidateCodeSegments, init_free_to_CCCC, DeleteTask, free_sel, IGlobalReAlloc, BootSchedule.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (4 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BL, BX, CS, CX, DS, DX, ES, SP, SS |
| Push / pop | 10 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2062 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2062
	cCall	GetExePtr,<ax>
	mov	hShell, ax
	jmp	bootdone

sb6:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2328 | call | confirmed |
| [init_free_to_CCCC](/functions/win31-core-kernel/init-free-to-cccc-5c3c631f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2335 | call | confirmed |
| [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2346 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2361 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2369 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2390 | tail-call | confirmed |
| [BootSchedule](/functions/win31-core-kernel/bootschedule-49766c6d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2394 | tail-call | confirmed |

## Related functions

- [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [new_code](/functions/win31-core-kernel/new-code-7371a3f7) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) — WIN31/CORE/KERNEL/LDBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
