---
title: "gmovebusy (KERNEL) (3GCOMPAC.ASM)"
description: "gmovebusy is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 697) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gmovebusy"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gmovebusy-2e4c94d2"
sidebar_label: "gmovebusy"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gmovebusy is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 697) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gmovebusy (KERNEL) (3GCOMPAC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gmovebusy, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmovebusy-2e4c94d2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmovebusy-2e4c94d2\",\"name\":\"gmovebusy\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gmovebusy\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gmovebusy

gmovebusy is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 697) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L697) |
| Lines | 697-795 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gmovebusy,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gmovebusy,<PUBLIC,NEAR>
cBegin nogen
if KDEBUG
	cmp	ds:[esi].pga_owner, GA_NOT_THERE
	jne	short @F
AAARRRGGGHHH:
	int 3
	int 3
@@:
	cmp	ds:[edx].pga_owner, GA_NOT_THERE
	je	AAARRRGGGHHH
endif

	push	ecx
	mov	ecx,ds:[edx].pga_size	; ECX = size of source
	cmp	ds:[esi].pga_owner,di	; Is destination busy?
	jne	gmbexactfit		; Yes, then don't create extra block
	mov	eax, ds:[esi].pga_freeprev
	call	gdel_free		; Take off free list now!
	cmp	ecx,ds:[esi].pga_size	; No, source and destination same size?
	je	short gmbexactfit	; Yes, then don't create extra block
	jb	short gmbsplice		; Destination is larger, split it

if KDEBUG
					; MUST BE ADJACENT IF DESTINATION
	cmp	ds:[esi+ebx], edx	; SMALLER THAN SOURCE!!!
	je	short gmb_adjust
	int 3
	int 3
gmb_adjust:
endif
	push	ecx			; source length
	push	ds:[esi].pga_size	; destination length
	cmp	bl, pga_next
	je	short gmb_down
					; Moving busy block up
	mov	eax, ds:[edx].pga_address	; Correct destination address
	add	eax, ds:[esi].pga_size
	mov	ds:[esi].pga_address, eax
	call	gmb_gmove
	jmps	gmb_adjusted

gmb_down:				; Moving busy block down
	call	gmb_gmove
	mov	ecx, ds:[esi].pga_address	; Correct new free block address
	add	ecx, ds:[edx].pga_size
	mov	ds:[edx].pga_address, ecx

gmb_adjusted:
	pop	ds:[edx].pga_size	; Swap sizes
	pop	ds:[esi].pga_size
	jmps	gmb_moved

gmbsplice:
	push	ecx
	push	edx
	mov	edx, ecx		; # bytes in block to make
	cmp	bl, pga_prev
	je	short gmb_backward
	call	gsplice			; Split the block
	jmps	gmb_spliced

gmb_backward:
	neg	edx
	add	edx, ds:[esi].pga_size	; Second block will be used
	call	gsplice
	xchg	esi, edx

gmb_spliced:
	mov	ds:[esi].pga_owner,1	; Mark new block busy
	push	esi			; New free block
	mov	esi, edx		; Block to free
	mov	edx, eax
	call	gmarkfree
	pop	esi			; New free block
	pop	edx			; Source for copy
	pop	ecx

gmbexactfit:
	call	gmb_gmove

gmb_moved:
	mov	eax, esi
	mov	esi, edx
	xor	edx, edx
	call	gmarkfree		; Free old block
	mov	ecx,esi			; New free block
	mov	esi,eax			; New block
	or	dx,dx
	jz	short gmb1
	mov	ds:[esi].pga_handle,dx	; Set back link to handle in new block
	cCall	AssociateSelector32,<dx,esi>	; Associate with new arena
	xor	dx,dx			; Set Z flag
gmb1:
	mov	edx,ecx
gmbexit:
	pop	ecx
	ret
cEnd nogen
```
## Description

- **Inferred:** 99 lines of masm-win assembly. The body contains 9 call/jump instructions and references 9 registers.
- Calls: gdel_free, gmb_gmove, gsplice, gmarkfree, AssociateSelector32.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 12 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 12 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BL, DI, DS, DX, EAX, EBX, ECX, EDX, ESI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gslide](/functions/win31-core-kernel/gslide-cd9ad729) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 402 | call | confirmed |
| [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 621 | call | confirmed |
| [guncompact](/functions/win31-core-kernel/guncompact-8c5eb459) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1528 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 402
	pop	esi
	jz	short gslide_no_move
	call	gmovebusy		; Handle exact fits etc!!
	call	gpagingcandidate
if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 621
gbffound:
	xchg	edx, esi		; Source of move
	call	gmovebusy		; Yes, move it into free block
	mov	NextCandidate, -1
	call	gpagingcandidate
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1528
    push    eax
    xchg    edx, esi
    call    gmovebusy				; move it
    xchg    edx, esi
    pop     edx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 715 | call | confirmed |
| [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 736 | call | confirmed |
| [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 740 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 756 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 762 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 770 | call | confirmed |
| [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 776 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 782 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 788 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-cd9ad729) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-8656e537) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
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
