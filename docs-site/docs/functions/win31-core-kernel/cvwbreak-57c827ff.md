---
title: "CVWBreak (KERNEL)"
description: "CVWBreak is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 716) that performs a specific step of the subsystem it belongs to."
keywords:
  - "CVWBreak"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/cvwbreak-57c827ff"
sidebar_label: "CVWBreak"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CVWBreak is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 716) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"CVWBreak (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CVWBreak, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cvwbreak-57c827ff\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cvwbreak-57c827ff\",\"name\":\"CVWBreak\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CVWBreak\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CVWBreak

CVWBreak is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 716) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDDEBUG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDDEBUG.ASM#L716) |
| Lines | 716-780 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CVWBreak,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	CVWBreak,<PUBLIC,FAR>
cBegin nogen

	push	ax
	push	di
	push	ds
	SetKernelDS
	test	Kernel_flags[2],KF2_PTRACE
	jz	short call_WDEB
	cmp	Kernel_InDOS,0		; not in DOS we don't
	jnz	short TVC15_exit
if pmode32
	.386p
	push	fs			; save current FS for debuggers
	.286p
endif
	call	genter			; sets FS to kernel data seg
	UnSetKernelDS
if pmode32
	.386p
	pop	fs
	.286p
endif
	dec	[di].gi_lrulock
	jz	short call_PTrace
	or	[di].gi_flags,GIF_INT2
	jmps	TVC15_exit

call_PTrace:
	SetKernelDS
	cmp	ptrace_DLL_entry.sel,0
	jnz	short yes_CVW

        ;** This is the only case where WINDEBUG gets first dibs something.
        ;*      Since we have no way of knowing if TOOLHELP wants the
        ;**     CtlAltSysRq, we always give it to CVW if it's there.
        test    Kernel_Flags[2],KF2_TOOLHELP
        jz      SHORT call_WDEB
        mov     ax,SDM_INT2             ;Notification number
        call    lpfnToolHelpProc        ;Give it to TOOLHELP
        jmp     SHORT TVC15_exit

        ;** Give it to the kernel debugger
call_WDEB:
	pop	ds
	UnSetKernelDS
	pop	di
	pop	ax

	int	1
	iret

        ;** Give it to CVW
yes_CVW:
	ReSetKernelDS
	mov	ax,SDM_INT2
	call	ptrace_DLL_entry
TVC15_exit:
	pop	ds
	UnSetKernelDS
	pop	di
	pop	ax
	iret

cEnd nogen
```
## Description

- **Inferred:** 65 lines of masm assembly. The body contains 1 call/jump instructions and references 3 registers.
- Calls: genter.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, DI, DS |
| Push / pop | 4 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 47 | import | confirmed |
| [gleave](/functions/win31-core-kernel/gleave-3493ee9c) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 124 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 47
externNP get_arena_pointer
externNP GetAccessWord
externFP CVWBreak

if LDCHKSUM
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 124
	and	ds:[gi_flags],NOT GIF_INT2
	pushf
	call	CVWBreak
gl_ret: ret
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [genter](/functions/win31-core-kernel/genter-fd4a2bd4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 732 | call | confirmed |

## Related functions

- [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSysReq](/functions/win31-core-kernel/debugsysreq-fb18754b) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Get_Register](/functions/win31-core-kernel/get-register-90848544) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_Near_Label](/functions/win31-core-kernel/show-near-label-8c64d5f2) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_String](/functions/win31-core-kernel/show-string-858f10c9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugMovedSegment](/functions/win31-core-kernel/debugmovedsegment-b1a379e5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSwitchOut](/functions/win31-core-kernel/debugswitchout-c49c7659) — WIN31/CORE/KERNEL/LDDEBUG.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
