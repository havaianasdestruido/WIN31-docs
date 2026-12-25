---
title: "Leave_gmove_stack (KERNEL)"
description: "Leave_gmove_stack is an assembly entry point in WIN31/CORE/KERNEL/STACK.ASM (line 71) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Leave_gmove_stack"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/leave-gmove-stack-07100ed0"
sidebar_label: "Leave_gmove_stack"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Leave_gmove_stack is an assembly entry point in WIN31/CORE/KERNEL/STACK.ASM (line 71) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Leave_gmove_stack (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Leave_gmove_stack, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/leave-gmove-stack-07100ed0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/leave-gmove-stack-07100ed0\",\"name\":\"Leave_gmove_stack\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Leave_gmove_stack\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Leave_gmove_stack

Leave_gmove_stack is an assembly entry point in WIN31/CORE/KERNEL/STACK.ASM (line 71) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/STACK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/STACK.ASM#L71) |
| Lines | 71-119 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Leave_gmove_stack,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	Leave_gmove_stack,<PUBLIC,NEAR>
cBegin	nogen
	mov	ax,ds
	SetKernelDS
	cmp	prev_gmove_SS,0
	je	gs_fail
if KDEBUG
	push	ax
	push	cx
	push	es
	push	di
	lea	di, gmove_stack_sig
	smov	es, ss
	mov	ax, STACK_SIGNATURE
	mov	cx, 16
	cld
	repe	scasw
	pop	di
	pop	es
	pop	cx
	pop	ax
	jne	gs_fail
	cmp	sp,dataOffset gmove_stack
	jne	gs_fail
endif

;;;if PMODE
;;;externNP get_physical_address
;;;externNP set_physical_address
;;;	push	ax
;;;	push	dx
;;;	cCall	get_physical_address,<prev_gmove_SS>
;;;	cCall	set_physical_address,<ss_sel>
;;;	pop	dx
;;;	pop	ax
;;;  cli
;;;	mov	ss,ss_sel
;;;else

    cli
	mov	ss,prev_gmove_SS
;;;endif
	mov	sp,prev_gmove_SP
	push	gmove_stack
	mov	prev_gmove_SS,0
    sti
	mov	ds,ax
	ret
cEnd	nogen
```
## Description

- **Inferred:** 49 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (1 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, CX, DI, DS, DX, ES, SP, SS |
| Push / pop | 5 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 39 | import | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 847 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 45 | import | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-8656e537) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 536 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 39
externNP gnotify
externNP Enter_gmove_stack
externNP Leave_gmove_stack

if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 847
	cmp	[fSwitchStacks], 0	; Switch to new stack if any
	je	move_exit
	call	Leave_gmove_stack
move_exit:
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 45
externNP gleave
externNP Enter_gmove_stack
externNP Leave_gmove_stack

if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 536
	cmp	fSwitchStacks,cl	; Switch to new stack if any
	je	short move_exit
	call	Leave_gmove_stack
move_exit:
	pop	gs
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Enter_gmove_stack](/functions/win31-core-kernel/enter-gmove-stack-b114f283) — WIN31/CORE/KERNEL/STACK.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
