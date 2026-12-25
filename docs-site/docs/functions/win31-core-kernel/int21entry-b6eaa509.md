---
title: "Int21Entry (KERNEL)"
description: "Int21Entry is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 234) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Int21Entry"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/int21entry-b6eaa509"
sidebar_label: "Int21Entry"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Int21Entry is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 234) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Int21Entry (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Int21Entry, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/int21entry-b6eaa509\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/int21entry-b6eaa509\",\"name\":\"Int21Entry\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Int21Entry\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Int21Entry

Int21Entry is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 234) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21ENTRY.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21ENTRY.ASM#L234) |
| Lines | 234-328 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Int21Entry,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	Int21Entry,<PUBLIC,NEAR>
cBegin nogen
	push	ds
	SetKernelDS
	cmp	fInt21, 0
	je	not_me
	pop	ds
	UnSetKernelDS
	inc	bp
	push	bp
	mov	bp, sp
	push	ds
	push	bx			; Will be exchanged later
	SetKernelDS
	cmp	ah,12h
	jbe	dont_reset_InDOS
	mov	Kernel_InDOS,0
	mov	Kernel_InINT24,0
dont_reset_InDOS:
	cmp	Kernel_InDOS,0
	jz	not_in_INT24
	mov	kernel_InINT24,1
not_in_INT24:

        ;** On every DOS call, the profile string buffers may become stale
        ;**     in case the app does a DOS call on the INI file.
        ;**     We set the stale profile file and on the next profile read
        ;**     or write, we will check to see if the file is dirty.
        ;**     27-Nov-1991 [JonT]
        mov     ds:[fProfileMaybeStale], 1

        ;** In a similar situation to the above, DOS calls done after
        ;**     profile string calls but before task switches may depend on
        ;**     the data being flushed to the INI file from the buffer.
        ;**     So, here we do a fast check to see if the profile buffers
        ;**     have unflushed information.  If they do, we flush them.
        ;**     Note that 2 is PROUNCLEAN taken from UP.C
        ;**     27-Nov-1991 [JonT]
        test    WinIniInfo.ProFlags, 2          ;Win.INI dirty?
        jnz     I21_Flush_It                    ;Yes, flush it
        test    PrivateProInfo.ProFlags, 2      ;Private profile dirty?
        jz      I21_Done_Flushing               ;No. Neither.

        ;** When writing out profiles we trash pretty much all the registers
        ;**     and since we can't do this for a DOS call, we save everything
I21_Flush_It:
        cmp     fWriteOutProfilesReenter, 0     ;Ignore if reentering
        jne     I21_Done_Flushing               ;  because of profile strings
        pusha
	push	es
if PMODE32
	.386
	push	fs
	push	gs
endif
	cCall	WriteOutProfiles
if PMODE32
	pop	gs
	pop	fs
	.286p
endif
        pop     es
        popa
I21_Done_Flushing:

	mov	bx, CODEOffset PassOnThrough
	cmp	ah,TableEnd			; Table is for call 0Eh to 6ch
	ja	let_it_go
	cmp	ah, 0Eh
	jb	let_it_go
	mov	bh, 0
	mov	bl, ah
	add	bx, bx				; Word index in bx
	mov	bx, word ptr DosTrap1[bx][-0Eh*2]
let_it_go:
	xchg	bx, [bp-4]			; 'pop bx' and push proc addr
	mov	ds, [bp-2]			; Restore DS
	UnSetKernelDS
if PMODE32
	push	ax
	pushf
	pop	ax
	test	ah, 2
	pop	ax
	jnz	short ints_are_enabled
endif
	sti
ints_are_enabled:
	ret
not_me:
	pop	ds
;;;	jmp	prevInt21Proc
	call	real_dos
	retf	2
cEnd nogen
```
## Description

- **Inferred:** 95 lines of masm-win assembly. The body contains 2 call/jump instructions and references 9 registers.
- Calls: WriteOutProfiles, real_dos.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AX, BH, BL, BP, BX, DS, ES, SP |
| Push / pop | 10 / 8 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [WriteOutProfiles](/functions/win31-core-kernel/writeoutprofiles-188e3445) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 289 | call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 326 | call | confirmed |

## Related functions

- [DosTrap1](/functions/win31-core-kernel/dostrap1-6f447f17) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [not_supported](/functions/win31-core-kernel/not-supported-c4f8fcb1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PrevROMInt21Proc](/functions/win31-core-kernel/prevromint21proc-7b99ac14) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [NoHookDOSCall](/functions/win31-core-kernel/nohookdoscall-5a75a551) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [DOS3CALL](/functions/win31-core-kernel/dos3call-0677a674) — WIN31/CORE/KERNEL/I21ENTRY.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
