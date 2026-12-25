---
title: "can_we_clear_this_space (KERNEL) (3GALLOC.ASM)"
description: "can_we_clear_this_space is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 683) that tests a condition and returns a boolean."
keywords:
  - "can_we_clear_this_space"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8"
sidebar_label: "can_we_clear_this_space"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"can_we_clear_this_space is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 683) that tests a condition and returns a boolean.\",\"headline\":\"can_we_clear_this_space (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"can_we_clear_this_space, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8\",\"name\":\"can_we_clear_this_space\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"can_we_clear_this_space\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# can_we_clear_this_space

can_we_clear_this_space is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 683) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L683) |
| Lines | 683-856 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	can_we_clear_this_space,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	can_we_clear_this_space,<PUBLIC,NEAR>
cBegin nogen
	CheckKernelDS	FS
	ReSetKernelDS	FS

	push	ecx
	push	esi
	cmp	di,[di].gi_free_count	; any free blocks?
	jz	short cwcts_fail
	mov	eax, esi		; Beginning of space we want.
	cmp	di,ds:[esi].pga_owner	; Is it free?
	jnz	short can_we_move_it
	mov	ecx,edx
	cmp	ecx,ds:[esi].pga_size
	ja	short asdf
	or	eax,eax			; return ZF = 0
cwcts_fail:
	pop	esi
	pop	ecx
	ret

asdf:	mov	esi,ds:[esi].pga_next

	public can_we_move_it
can_we_move_it:
	push	ebx
	push	ecx
	push	edx
	push	esi
	cmp	ds:[esi].pga_owner,GA_BOGUS_BLOCK
	jnz	short not_bogus
	xor	edx,edx
	call	gmarkfree
	jmp	restart
not_bogus:
	mov	ebx, ds:[eax].pga_address
	add	ebx, edx		; EBX is the end of the space we want
	mov	cx,[di].gi_free_count
	mov	edx,ds:[esi].pga_size	; Yes, try to find a place for the
	mov	esi,[di].phi_first	;  moveable block
look_loop:
	call	PreAllocArena		; Needed for gmovebusy or gsplice
	jz	couldnt_clear_it
	mov	esi,ds:[esi].pga_freenext
	push	esi
	mov	esi, ds:[esi].pga_address
	cmp	esi, ds:[eax].pga_address ; It defeats our purpose to move the
	jb	short check_this_out	  ;  block to a free space we want.
	cmp	esi, ebx
	jb	short is_there_hope
check_this_out:
	pop	esi
	push	eax
	call	gcheckfree
	push	ecx
	jb	short inopportune_free_space
	pop	ecx
	pop	eax

	pop	edx			; EDX = moveable block for gmovebusy
	mov	ebx,pga_next
	call	gmovebusy		; Move moveable block out of the way
	mov	esi,edx			; Replace the ESI on the stack,
					;  the free block may have grown
					;  downward with the gmovebusy.
	pop	edx
	pop	ecx
	pop	ebx
	pop	ecx			; WAS pop esi but esi set above now
	pop	ecx
	jmp	can_we_clear_this_space

inopportune_free_space:
	pop	ecx
	pop	eax
	loop	look_loop
	jmps	couldnt_clear_it

	public is_there_hope
is_there_hope:
	pop	esi
	push	eax
	push	ecx

	mov	ecx, ds:[esi].pga_address
	add	ecx, ds:[esi].pga_size		; ECX end of block

	mov	ax, [di].gi_disfence_hi
	shl	eax, 16
	mov	ax, [di].gi_disfence_lo		; EAX == fence

	sub	eax, ecx			; Fence - End
	jae	short below_reserved		; Block is below fence
	neg	eax				; End - Fence
	cmp	eax, ds:[di].gi_reserve
	jae	short below_reserved		; Block is above reserved
	sub	ecx, eax			; End - (End - Fence)
						; Gives Fence in ECX
below_reserved:
	sub	ecx, ebx			; Adjust size of free block
	jbe	inopportune_free_space		; No room here

overlap:
	cmp	ecx,edx				; Is it big enough?
	jbe	short inopportune_free_space

	mov	edx, ebx
	sub	edx, ds:[esi].pga_address	; Calculate overlap

	pop	ecx
	pop	eax

; cut off the first piece for the original alloc

	push	ds:[esi].pga_freeprev
	call	gdel_free
	call	gsplice

; DS:ESI = addr of block to mark as busy, FS:EDX = addr of block to mark as free

	mov	ds:[esi].pga_owner,GA_BOGUS_BLOCK
	mov	ds:[esi].pga_lruprev,edi
	mov	ds:[esi].pga_lrunext,edi
	mov	esi, edx
	pop	edx			; previous free block
	call	gmarkfree		; Free any extra space
restart:
	pop	edx			; WAS pop es
	pop	edx
	pop	ecx
	pop	ebx
	pop	esi
	pop	ecx
	jmp	can_we_clear_this_space

; If here then failure! see if we made a bogus block!

couldnt_clear_it:
	pop	esi			; recover block we wanted moved
check_again:
	mov	edx,ds:[esi].pga_next
	cmp	edx, ds:[edx].pga_next	  ; At end of arenas?
	je	short no_bogus_block	  ;   Yes, let's go
	cmp	ds:[edx].pga_address, ebx ; EBX points to where bogus block
	ja	short no_bogus_block	  ;   would be.
	je	short is_it_bogus
	mov	esi,edx
	jmps	check_again
is_it_bogus:
	cmp	ds:[esi].pga_owner,GA_BOGUS_BLOCK
	jnz	short no_bogus_block
	xor	edx,edx
	call	gmarkfree
no_bogus_block:

if KDEBUG
	mov	cx,[di].hi_count
	mov	esi,[di].phi_first
bogus_all:
	cmp	ds:[esi].pga_owner,GA_BOGUS_BLOCK
	jnz	short not_me
	int	3
not_me:	mov	esi,ds:[esi].pga_next
	loop	bogus_all
endif
	pop	edx
	pop	ecx
	pop	ebx
	pop	esi
	pop	ecx
	xor	eax,eax			; return ZF = 1
	ret
	UnSetKernelDS	FS
cEnd nogen
```
## Description

- **Inferred:** 174 lines of masm-win assembly. The body contains 9 call/jump instructions and references 11 registers.
- Calls: can_we_move_it, gmarkfree, PreallocArena, gcheckfree, gmovebusy, gdel_free, gsplice.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 22 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 22 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, CX, DI, DS, EAX, EBX, ECX, EDI, EDX, ES, ESI |
| Push / pop | 12 / 29 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 40 | import | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 882 | call | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 192 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 47 | import | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 854 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 40
externNP henum
externNP is_there_theoretically_enough_space
externNP can_we_clear_this_space

externNP get_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 882
	cmp	ax,dx
	jb	ragx
	call	can_we_clear_this_space
	jz	ragx
	pop	cx			; clear the stack
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 192
	pop	esi
	pop	cx
	call	can_we_clear_this_space
	jz	short anext1
	call	gcheckfree		; Yes, room for requested size?
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 47
externNP gnotify
externNP is_there_theoretically_enough_space
externNP can_we_clear_this_space

if ROM
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 854
	cmp	eax,edx
	jb	short ragx
	call	can_we_clear_this_space
	jz	short ragx
	cCall	alloc_data_sel,<ds:[esi].pga_address, edx>
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2e27f732) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 694 | tail-call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 715 | call | confirmed |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 724 | call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 736 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 744 | call | confirmed |
| [gdel_free](/functions/win31-core-kernel/gdel-free-c048adfa) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 798 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 799 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 808 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 835 | call | confirmed |

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_high](/functions/win31-core-kernel/alloc-high-11c1d4c3) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-b8b0f822) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-6e4b581a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-5b7cb5f8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [grow_heap](/functions/win31-core-kernel/grow-heap-434e6444) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-2cd65686) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2e27f732) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-e79695f1) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-7a550878) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
