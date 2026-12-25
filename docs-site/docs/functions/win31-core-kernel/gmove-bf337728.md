---
title: "gmove (KERNEL)"
description: "gmove is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 660) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gmove"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gmove-bf337728"
sidebar_label: "gmove"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gmove is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 660) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gmove (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gmove, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmove-bf337728\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmove-bf337728\",\"name\":\"gmove\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gmove\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gmove

gmove is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 660) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L660) |
| Lines | 660-856 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gmove,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gmove,<PUBLIC,NEAR>
cBegin nogen

	push	es
	pusha

	cCall	get_physical_address,<es>	; Destination arena address
	add	ax, 10h				; Destination is one paragraph
	adc	dx, 0				; past the arena header

	push	ax				; Save to update source
	push	dx				; selectors after the move

	push	ax				; Scribbled by SetSelectorBase
	push	dx
	SetKernelDS es
	cCall	SetSelectorBase,<kr2dsc,dx,ax>	; NOTE kr2dsc has SEG_RING set

				; While we have destination
				; address, see if move will
				; be up or down
	pop	cx
	pop	bx				; CX:BX has address of dest
	cCall	get_physical_address,<si>	; Source address
	cmp	dx, cx				; cmp src, dest
	jne	@F
	cmp	ax, bx
@@:
	mov	cx, 0			; move to preserve CARRY
	adc	ch, 0
	push	cx			; Save fUpDown, CL = 0

	mov	es, si			; ES:DI = arena header of source
	UnSetKernelDS es
	push	es:[di].ga_size		; Save #paragraphs
	mov	bx, es:[di].ga_handle	; BX = handle of source
	Handle_To_Sel	bl

if KDEBUG
	cCall	get_arena_pointer,<bx>
	cmp	ax, si
	je	@F
	INT3_ANCIENT
@@:
endif

	mov	si, bx			; SI = client data selector of source
	mov	cx, bx			; CX = client data selector of dest

	mov	ax, GN_MOVE
	call	gnotify			; Call global notify procedure
	pop	dx			; DX = #paragraphs to move
	pop	cx			; CH has fUpDown, CL = 0

	pop	bx			; Destination address in registers
	pop	di			; in case we switch stacks

	SetKernelDS es
	mov	fUpDown, ch
	mov	ax,ss			; Are we about to move the stack?
	cmp	ax,si
	jne	stack_no_move
	mov	cx, ax			; Selector does not change!
	call	Enter_gmove_stack	; switch to temporary stack
stack_no_move:
	mov	[fSwitchStacks],cl	; Remember if we switched

; Save DS value AFTER call to gnotify, as the master object might be the
; block we are moving and thus changed by the global heap notify proc.
; IRRELEVANT SINCE IT IS A SELECTOR!!!

	push	ds
	push	di			; Re-save destination address -
	push	bx			; we may be on different stack
	push	si			; Save source selector
	mov	di, kr2dsc		; DI = Destination selector array

	mov	bx, dx			; # paragraphs to copy
	xor	cx, cx
					; Calculate length
rept 4
	shl	bx, 1
	rcl	cx, 1
endm

	push	cx
	cCall	set_sel_limit,<di>	; Set destination selector array
	pop	cx

	sub	bx, 1			; Now turn into limit
	sbb	cl, 0			; CX has number of selectors - 1

;
; At this point, DX = # paragraphs to be moved, SI = source selector,
; DI = dest selector
;
	or	dx,dx			; just in case...
	jnz	@f
	jmps	all_moved
@@:
	mov	bx,dx			; bx = total # paras to move

	cld				; assume moving down
	mov	dx,__AHINCR		; dx = selector increment

	cmp	fUpDown,0		; Moving up or down?  Need to
	jz	start_move		;   adjust start descriptors if up

	assumes	es, nothing

	std

	; Moving data up.  Fudge the address so we copy
	; from the end of each segment.

	push	dx
	mov	ax, dx			; Selector increment
	mul	cx			; * (number of sels - 1)
	add	si, ax			; Get source and destination selecotors
	add	di, ax			; for last piece of copy
	pop	dx
	neg	dx			; Going backwards through the array

	mov	ds, si			; Set source and destination segments
	mov	es, di

	mov	cx, bx			; See if partial copy first
	and	cx, 0FFFh		; 64k-1 paragraphs
	jz	move_blk		; exact multiple, go for it
					; Not exact, set up first copy by hand
	sub	bx, cx			; This many paragraphs less
	shl	cx, 4			; byte count
	mov	si, cx
	shr	cx, 1			; word count
	jmps	move_up

start_move:
	mov	ds,si
	mov	es,di

move_blk:
	mov	cx,1000h		; 1000h paras = 64k bytes
	cmp	bx,cx
	jae	@f
	mov	cx,bx			; less than 64k left
@@:
	sub	bx,cx			; bx = # paras left to do
	shl	cx,3			; cx = # words to move this time

	xor	si,si			; assume going down
	cmp	dl,0			; really moving down?
	jg	@F			; yes, jmp, (yes, SIGNED!)
move_up:
	dec	si			; up: point to last word in segment
	dec	si
@@:
	mov	di,si
	rep movsw

	or	bx,bx			; more to do?
	jz	all_moved

		; Adjust source/dest selectors up/down by 64k

	mov	si,ds
	add	si,dx

	mov	di,es
	add	di,dx

	jmps	start_move		; go do the next block

all_moved:
	pop	si			; Source selector array

	pop	dx			; New address for source selectors
	pop	ax
if ALIASES
	cCall	check_for_alias,<si,dx,ax>
endif
	cCall	set_physical_address,<si>	; Update source selector array

	pop	ds			; Restore DS (it might be different)

	SetKernelDS es
	cmp	[fSwitchStacks], 0	; Switch to new stack if any
	je	move_exit
	call	Leave_gmove_stack
move_exit:

	popa
	pop	es
	UnSetKernelDS es

	cld			; Protect people like MarkCl from themselves
	ret
cEnd nogen
```
## Description

- **Inferred:** 197 lines of masm-win assembly. The body contains 10 call/jump instructions and references 13 registers.
- Calls: get_physical_address, SetSelectorBase, get_arena_pointer, gnotify, Enter_gmove_stack, set_sel_limit, check_for_alias, set_physical_address, Leave_gmove_stack.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 13 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 13 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CH, CL, CX, DI, DL, DS, DX, ES, SI, SS |
| Push / pop | 14 / 14 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 520 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1039 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 520
	mov	es, ax

	call	gmove

	pop	word ptr es:[di+14]	; "Copy" source arena to destination
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1039
	mov	es, ax				; ES is destination of copy

	call	gmove			; Move the client data
	mov	es, si
	xor	si,si
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 666 | call | confirmed |
| [SetSelectorBase](/functions/win31-core-kernel/setselectorbase-c5b1701d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 676 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 683 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 699 | call | confirmed |
| [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 710 | call | confirmed |
| [Enter_gmove_stack](/functions/win31-core-kernel/enter-gmove-stack-b114f283) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 723 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 746 | call | confirmed |
| [check_for_alias](/functions/win31-core-kernel/check-for-alias-00be67e7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 838 | call | confirmed |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 840 | call | confirmed |
| [Leave_gmove_stack](/functions/win31-core-kernel/leave-gmove-stack-07100ed0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 847 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
