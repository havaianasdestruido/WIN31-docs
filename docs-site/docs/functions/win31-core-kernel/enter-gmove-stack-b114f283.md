---
title: "Enter_gmove_stack (KERNEL)"
description: "Enter_gmove_stack is an assembly entry point in WIN31/CORE/KERNEL/STACK.ASM (line 41) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Enter_gmove_stack"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/enter-gmove-stack-b114f283"
sidebar_label: "Enter_gmove_stack"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Enter_gmove_stack is an assembly entry point in WIN31/CORE/KERNEL/STACK.ASM (line 41) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Enter_gmove_stack (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Enter_gmove_stack, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/enter-gmove-stack-b114f283\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/enter-gmove-stack-b114f283\",\"name\":\"Enter_gmove_stack\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Enter_gmove_stack\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Enter_gmove_stack

Enter_gmove_stack is an assembly entry point in WIN31/CORE/KERNEL/STACK.ASM (line 41) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/STACK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/STACK.ASM#L41) |
| Lines | 41-62 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Enter_gmove_stack,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	Enter_gmove_stack,<PUBLIC,NEAR>
cBegin	nogen
	mov	ax,ds
	SetKernelDS
	cmp	prev_gmove_SS,0
	jne	gs_fail
    cli
	pop	gmove_stack
;;;if PMODE
;;;	mov	ss_sel,ss
;;;endif
	mov	prev_gmove_SS,cx
	mov	prev_gmove_SP,sp
if KDEBUG
	mov	gmove_stack_sig,STACK_SIGNATURE
endif
	smov	ss,ds
	mov	sp,dataOffset gmove_stack
    sti
	mov	ds,ax
	ret
cEnd	nogen
```
## Description

- **Inferred:** 22 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (1 `cli` instruction found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, CX, DS, SP, SS |
| Push / pop | 0 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 38 | import | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 723 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 44 | import | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-8656e537) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 496 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 87 | import | confirmed |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 551 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 38
externNP gdel_free
externNP gnotify
externNP Enter_gmove_stack
externNP Leave_gmove_stack
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 723
	jne	stack_no_move
	mov	cx, ax			; Selector does not change!
	call	Enter_gmove_stack	; switch to temporary stack
stack_no_move:
	mov	[fSwitchStacks],cl	; Remember if we switched
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 44
externNP genter
externNP gleave
externNP Enter_gmove_stack
externNP Leave_gmove_stack
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 496
	jne	short stack_no_move
	mov	cx, ax			; Selector does not change!
	call	Enter_gmove_stack	; switch to temporary stack
stack_no_move:
	mov	fSwitchStacks,cl	; Remember if we switched
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 87

externNP real_DOS
externNP Enter_gmove_stack
externNP TerminatePDB
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 551
; get on a stack that's not in EMS land

	call	Enter_gmove_stack

	cCall	DisableKernel
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Leave_gmove_stack](/functions/win31-core-kernel/leave-gmove-stack-07100ed0) — WIN31/CORE/KERNEL/STACK.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
