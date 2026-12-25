---
title: "gcompact (KERNEL) (3GCOMPAC.ASM)"
description: "gcompact is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 99) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gcompact"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gcompact-cb41606a"
sidebar_label: "gcompact"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gcompact is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 99) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gcompact (KERNEL) (3GCOMPAC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gcompact, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcompact-cb41606a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcompact-cb41606a\",\"name\":\"gcompact\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gcompact\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gcompact

gcompact is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 99) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L99) |
| Lines | 99-207 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gcompact,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gcompact,<PUBLIC,NEAR>
cBegin nogen

	CheckKernelDS	fs
	ReSetKernelDS	fs
	push	esi
	smov	es,40h
	mov	ax,es:[6Ch]		; get the BIOS ticker count
	sub	gcompact_timer.lo,ax
	or	Kernel_Flags[1],kf1_MEMORYMOVED

	mov	si, [di].gi_cmpflags
	push	si
	push	si
	test	WinFlags[1], WF1_PAGING
	jz	short @F
		      				; First time:
	or	[di].gi_cmpflags, GA_NOCOMPACT	;  No movement
@@:
gcompactl:
if KDEBUG
	call	ValidateFreeSpaces
endif
	push	edx			; Save requested size
ife ROM
	cmp	[di].gi_reserve,edi	; Is there a reserve swap area?
	je	short gcompact1 	; No, then dont compact lower heap
endif
	mov	esi,[di].phi_first	; Yes, compact lower heap
	mov	ebx,pga_next
	call	gcmpheap
gcompact1:
	mov	esi,[di].phi_last	; Compact upper heap
	mov	ebx,pga_prev
	call	gcmpheap
	pop	edx			; Get requested size
	mov	esi,eax			; ES points to largest free block
	or	eax,eax			; Did we find a free block?
	jz	short gcompact2		; No, try discarding
	call	gcheckfree		; Yes, see if block big enough
	jae	short gcompactxx	; Yes, all done
gcompact2:				; Discarding allowed?
	cmp	[di].hi_freeze,di	; Heap frozen?
	jne	short gcompactxx	; Yes, return
	test	[di].gi_cmpflags,GA_NODISCARD
	jnz	short gcompactx		; No, return
	test	WinFlags[1], WF1_PAGING
	jnz	short @F
	test	[di].gi_cmpflags, GA_NOCOMPACT	; Ignore flag if paging
	jnz	short gcompactx
@@:
	push	esi
	call	gdiscard		; No, try discarding
	pop	ecx			; Saved ESI may be bogus if gdiscard
					; discarded anything...
	jnz	short gcompactl		; Compact again if anything discarded
	mov	esi, ecx		; Nothing discarded so ES OK.

gcompactx:
	test	WinFlags[1], WF1_PAGING
	jz	short gcompactxx
	pop	si			; Original flags
	mov	[di].gi_cmpflags, si
	or	si, GA_NOCOMPACT+GA_NODISCARD
	push	si			; Abort next time
	test	[di].gi_cmpflags, GA_NOCOMPACT
	jz	short gcompactl

gcompactxx:
	add	sp,2			; Toss working flags
	push	ax
	push	dx
	push	es
	mov	ax,40h
	mov	es,ax
	mov	ax,es:[6Ch]
	mov	si,ax
	cmp	pPostMessage.sel,0	; is there a USER around yet?
	jz	short tock
	add	gcompact_timer.lo,ax
	sub	ax,gcompact_start.lo
	cmp	ax,546			; 30 secs X 18.2 tics/second
	jb	short tock
	cmp	ax,1092 		; 60 secs
	ja	short tick
	mov	cx,gcompact_timer.lo	; poor resolution of timer!
	jcxz	short tick
	xchg	ax,cx
	xor	dx,dx
	xchg	ah,al			; shl 8 DX:AX
	xchg	dl,al
	div	cx
	cmp	ax,32			; < 12.5% ?
	jb	short tick
	mov	ah,al
	mov	bx,-1			; broadcast
	mov	cx,WM_COMPACTING
	xor	dx,dx
	cCall	pPostMessage,<bx, cx, ax, dx, dx>
tick:	mov	gcompact_start.lo,si
	mov	gcompact_timer.lo,0
tock:	pop	es
	pop	dx
	pop	ax
	pop	[di].gi_cmpflags
	pop	esi			; Restore SI
	ret
	UnSetKernelDS	fs
cEnd nogen
```
## Description

- **Inferred:** 109 lines of masm-win assembly. The body contains 5 call/jump instructions and references 17 registers.
- Calls: ValidateFreeSpaces, gcmpheap, gcheckfree, gdiscard.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 16 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 16 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CX, DI, DL, DX, EAX, EBX, ECX, EDI, EDX, ES, ESI, SI, SP |
| Push / pop | 9 / 7 |
| Stack adjustment | 2 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ValidateFreeSpaces](/functions/win31-core-kernel/validatefreespaces-bb1425c1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 120 | call | confirmed |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 129 | call | confirmed |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 133 | call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 138 | call | confirmed |
| [gdiscard](/functions/win31-core-kernel/gdiscard-d5ada713) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 151 | call | confirmed |

## Related functions

- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-cd9ad729) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-8656e537) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-d5ada713) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [ShrinkHeap](/functions/win31-core-kernel/shrinkheap-3f5f73a2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [InnerShrinkHeap](/functions/win31-core-kernel/innershrinkheap-8ebda59a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardFreeBlocks](/functions/win31-core-kernel/discardfreeblocks-b535bd37) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [guc_findfree](/functions/win31-core-kernel/guc-findfree-eef9c51f) — WIN31/CORE/KERNEL/3GCOMPAC.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
