---
title: "lrusweep (KERNEL) (3GLRU.ASM)"
description: "lrusweep is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 77) that performs a specific step of the subsystem it belongs to."
keywords:
  - "lrusweep"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lrusweep-c293e7a7"
sidebar_label: "lrusweep"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"lrusweep is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 77) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"lrusweep (KERNEL) (3GLRU.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"lrusweep, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrusweep-c293e7a7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrusweep-c293e7a7\",\"name\":\"lrusweep\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"lrusweep\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# lrusweep

lrusweep is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 77) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM#L77) |
| Lines | 77-181 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	lrusweep,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	lrusweep,<PUBLIC,FAR>
cBegin nogen

	push	edx
	push	edi
	push	esi
	push	ds
	push	es
	push	fs
	xor	edx,edx
	xor	edi,edi
	SetKernelDS	fs

; [notes from code review 4/91, added by donc 4/16/91
;   1) should check WinFlags1 for WF_PAGING,
;   2) insist on direct LDT access
;   3) try assembling without DPMI
;   4) have LRUSweepFreq= setting in .ini file to control update rate
; ]
					;  Excuses not to do the sweep:
	cmp	kernel_InDOS,0		; SMARTDrive and EMS may be present
	jnz	short dont_do_it	;  => disk buffers over the code segs
	cmp	di,loadTDB		; Ignore interrupt if loading task
	jnz	short dont_do_it
	mov	ds,pGlobalHeap
	cmp	di,ds:[di].gi_lrulock	; Ignore interrupt if inside memory
	jz	short do_it		;  manager

dont_do_it:
	jmp	sweepdone

do_it:
	mov	cx, ds:[di].gi_lrucount
	jcxz	dont_do_it
	mov	esi, ds:[di].gi_lruchain

	mov	bx, gdtdsc
	or	bx, bx	  		; See if we can poke at the LDT
	jz	short sweep_loop_dpmi	;  no, must use DPMI calls
	mov	es, bx		     	;  yes, ES points to the LDT


					; Direct LDT access loop
sweep_loop:
	mov	esi, [esi].pga_lrunext
	mov	bx, [esi].pga_handle

	sel_check bx

if KDEBUG
	test	es:[bx].dsc_hlimit, DSC_DISCARDABLE ; Ensure it really is discardable
	jnz	short sweep_ok
	Debug_Out "lrusweep: Bad lru entry"
sweep_ok:
endif

	btr	word ptr es:[bx].dsc_access, 0	; Test and reset accessed bit
.errnz DSC_ACCESSED-1
	jnc	short sweep_next

	call	glrutop		; Accessed objects are most recently used

sweep_next:
	loop	sweep_loop
	jmps	sweepdone


					; DPMI loop
sweep_loop_dpmi:
	mov	esi, [esi].pga_lrunext
	mov	bx, [esi].pga_handle
	lar	edx, ebx
	shr	edx, 8			; Access bits in DX

if KDEBUG
	test	dh, DSC_DISCARDABLE	; Ensure it really is discardable
	jnz	short sweep_ok_dpmi
	Debug_Out "lrusweep: Bad lru entry"
sweep_ok_dpmi:
endif

	btr	dx, 0		; Segment accessed?
.errnz DSC_ACCESSED-1
	jnc	short sweep_next_dpmi ;  no, leave it where it is on LRU list

	push	cx
	mov	cx, dx
	DPMICALL 0009h		; Set access word
	pop	cx

	call	glrutop		; Accessed objects are most recently used

sweep_next_dpmi:
	loop	sweep_loop_dpmi

sweepdone:
	pop	fs
	pop	es
	pop	ds
	pop	esi
	pop	edi
	pop	edx
	ret
	UnSetKernelDS	fs
cEnd nogen
```
## Description

- **Inferred:** 105 lines of masm-win assembly. The body contains 2 call/jump instructions and references 11 registers.
- Calls: glrutop.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 11 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 11 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | BX, CX, DH, DI, DS, DX, EBX, EDI, EDX, ES, ESI |
| Push / pop | 7 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 75 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 75
externFP LoadModule
externFP IOpenFile
externFP lrusweep
externFP GetExePtr
externFP GetProfileInt
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 137 | call | confirmed |
| [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 167 | call | confirmed |

## Related functions

- [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-07528d95) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) — WIN31/CORE/KERNEL/3GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) — WIN31/CORE/KERNEL/3GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
