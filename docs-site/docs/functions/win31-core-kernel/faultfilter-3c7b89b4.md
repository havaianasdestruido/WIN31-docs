---
title: "FaultFilter (KERNEL)"
description: "FaultFilter is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 429) that performs a specific step of the subsystem it belongs to."
keywords:
  - "FaultFilter"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/faultfilter-3c7b89b4"
sidebar_label: "FaultFilter"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FaultFilter is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 429) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"FaultFilter (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FaultFilter, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/faultfilter-3c7b89b4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/faultfilter-3c7b89b4\",\"name\":\"FaultFilter\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FaultFilter\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FaultFilter

FaultFilter is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 429) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDINT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDINT.ASM#L429) |
| Lines | 429-489 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
FaultFilter	proc	near
```
## Full definition

```nasm
FaultFilter	proc	near
	mov	al,byte ptr [bp].fsf_faulting_CS
	and	al, SEG_RING_MASK		; Check it was Ring 3, LDT
	cmp	al, SEG_RING

	je	@F
;
; The faulting CS's ring bits do not match up.  We will not handle
; this fault, because we assume it happened in the DPMI provider,
; and is a Real Bad one.  Since the default handler is going to
; abort here, it would be nice to let the user down real easy.
; Restoring the display to text mode would be nice, at the very
; minimum.
;
	cCall	TextMode
	ret					; Hypocrite!
@@:
	pop	ax				; toss chain return
	push	codeOffset EH_ret		; use "handled it" return

	mov	si,word ptr FaultHandler	; SI = Handler
	push	si
	mov	word ptr FaultHandler,codeOffset NestedFault

if KDEBUG
	test	byte ptr [bp].fsf_flags+1,2	; IF set in faulting frame?
	jnz	@F
	Trace_Out "Fault with interrupts disabled!"
@@:
endif
	cmp	[bp].fsf_SP,128d
	jb	ff_stack

	cCall	HasGPHandler, <[bp].fsf_faulting_CS, [bp].fsf_faulting_IP>
	or	ax, ax
	jz	ff_real_fault
	mov	ds, [bp].fsf_SS
	mov	bx, [bp].fsf_SP
	sub	[bp].fsf_SP, 4
	mov	cx, [bp].fsf_err_code		; put error code on stack
	mov	[bx-2],cx
	mov	dx, [bp].fsf_faulting_IP
	mov	[bx-4],dx			; and faulting IP
	mov	[bp].fsf_faulting_IP, ax	; continue at gp fault handler
	jmps	ff_ret

ff_real_fault:
if	SHERLOCK
	cCall	GPContinue			; We know BP points to
	or	ax, ax				; the fault frame!
	jnz	ff_ret
endif

ff_stack:
	call	si				; call our fault handler

ff_ret:
	SetKernelDS
	pop	FaultHandler
	ret
FaultFilter	endp
```
## Description

- **Inferred:** 61 lines of masm-win assembly. The body contains 3 call/jump instructions and references 9 registers.
- Calls: TextMode, HasGPHandler, GPContinue.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: near, PUBLIC |
| Attributes | near, PUBLIC |
| Registers referenced | AL, AX, BP, BX, CS, CX, DS, DX, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ExceptionHandlerProc](/functions/win31-core-kernel/exceptionhandlerproc-b755123f) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 714 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 714
	push	es
EH_Popup:
	call	FaultFilter
EH_Chain:
	pop	es
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [TextMode](/functions/win31-core-kernel/textmode-b73d8b57) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 443 | call | confirmed |
| [HasGPHandler](/functions/win31-core-kernel/hasgphandler-e6673c4f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 462 | call | confirmed |
| [GPContinue](/functions/win31-core-kernel/gpcontinue-61857d6e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 477 | call | confirmed |

## Related functions

- [Display_Box_of_Doom](/functions/win31-core-kernel/display-box-of-doom-66b22bdc) — WIN31/CORE/KERNEL/LDINT.ASM
- [IFatalAppExit](/functions/win31-core-kernel/ifatalappexit-6bcdb88a) — WIN31/CORE/KERNEL/LDINT.ASM
- [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) — WIN31/CORE/KERNEL/LDINT.ASM
- [CurApName](/functions/win31-core-kernel/curapname-77ccfa4e) — WIN31/CORE/KERNEL/LDINT.ASM
- [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) — WIN31/CORE/KERNEL/LDINT.ASM
- [KillApp](/functions/win31-core-kernel/killapp-f938aa19) — WIN31/CORE/KERNEL/LDINT.ASM
- [Set_GO_BP](/functions/win31-core-kernel/set-go-bp-02d451d0) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExitFault](/functions/win31-core-kernel/exitfault-83da21da) — WIN31/CORE/KERNEL/LDINT.ASM
- [BUNNY_351](/functions/win31-core-kernel/bunny-351-3fc3cf69) — WIN31/CORE/KERNEL/LDINT.ASM
- [MY_RETF](/functions/win31-core-kernel/my-retf-2f2191a1) — WIN31/CORE/KERNEL/LDINT.ASM
- [NestedFault](/functions/win31-core-kernel/nestedfault-19fdfd0a) — WIN31/CORE/KERNEL/LDINT.ASM
- [HandleFault](/functions/win31-core-kernel/handlefault-c8d4378f) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExceptionHandlerProc](/functions/win31-core-kernel/exceptionhandlerproc-b755123f) — WIN31/CORE/KERNEL/LDINT.ASM
- [SegLoaderFailure](/functions/win31-core-kernel/segloaderfailure-ab56f823) — WIN31/CORE/KERNEL/LDINT.ASM
- [default_sig_handler](/functions/win31-core-kernel/default-sig-handler-49ed2010) — WIN31/CORE/KERNEL/LDINT.ASM
- [Panic](/functions/win31-core-kernel/panic-e11a2826) — WIN31/CORE/KERNEL/LDINT.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
