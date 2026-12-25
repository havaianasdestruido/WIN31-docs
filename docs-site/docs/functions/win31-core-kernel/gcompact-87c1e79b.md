---
title: "gcompact (KERNEL)"
description: "gcompact is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 99) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gcompact"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gcompact-87c1e79b"
sidebar_label: "gcompact"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gcompact is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 99) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gcompact (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gcompact, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcompact-87c1e79b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcompact-87c1e79b\",\"name\":\"gcompact\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gcompact\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gcompact

gcompact is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 99) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L99) |
| Lines | 99-185 |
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

	push	si
	mov	ax,40h
	mov	es,ax
	mov	ax,es:[6Ch]		; get the BIOS ticker count
	SetKernelDS	es
	sub	gcompact_timer.lo,ax
gcompactl:
if KDEBUG
	call	ValidateFreeSpaces
endif
	push	dx			; Save requested size
	cmp	[di].gi_reserve,di	; Is there a reserve swap area?
	je	gcompact1		; No, then dont compact lower heap
	mov	es,[di].hi_first	; Yes, compact lower heap
	mov	bx,ga_next
	call	gcmpheap
gcompact1:
	test	[di].gi_cmpflags,BOOT_COMPACT
	jz	gcompact1a
	pop	dx
	jmps	gcompactx
gcompact1a:
	mov	es,[di].hi_last 	; Compact upper heap
	mov	bx,ga_prev
	call	gcmpheap
	pop	dx			; Get requested size
	mov	es,ax			; ES points to largest free block
	or	ax,ax			; Did we find a free block?
	jz	gcompact2		; No, try discarding
	call	gcheckfree		; Yes, see if block big enough
	jae	gcompactx		; Yes, all done
gcompact2:				; Discarding allowed?
	test	[di].gi_cmpflags,GA_NODISCARD+GA_NOCOMPACT
	jnz	gcompactx		; No, return
	cmp	[di].hi_freeze,di	; Heap frozen?
	jne	gcompactx		; Yes, return

	push	es
	call	gdiscard		; No, try discarding
	pop	cx			; Saved ES may be bogus if gdiscard
					; discarded anything...
	jnz	gcompactl		; Compact again if anything discarded
	mov	es, cx			; Nothing discarded so ES OK.
gcompactx:
	push	ax
	push	dx
	push	es
	mov	ax,40h
	mov	es,ax
	mov	ax,es:[6Ch]
	mov	si,ax
	SetKernelDS	es
	cmp	pPostMessage.sel,0	; is there a USER around yet?
	jz	tock
	add	gcompact_timer.lo,ax
	sub	ax,gcompact_start.lo
	cmp	ax,546			; 30 secs X 18.2 tics/second
	jb	tock
	cmp	ax,1092 		; 60 secs
	ja	tick
	mov	cx,gcompact_timer.lo	; poor resolution of timer!
	jcxz	tick
	xchg	ax,cx
	xor	dx,dx
	xchg	ah,al			; shl 8 DX:AX
	xchg	dl,al
	div	cx
	cmp	ax,32			; < 12.5% ?
	jb	tick
	mov	ah,al
	mov	bx,-1			; broadcast
	mov	cx,WM_COMPACTING
	xor	dx,dx
	push	es
	cCall	pPostMessage,<bx, cx, ax, dx, dx>
	pop	es
tick:	mov	gcompact_start.lo,si
	mov	gcompact_timer.lo,0
tock:	pop	es
	pop	dx
	pop	ax
	pop	si			; Restore SI
	ret
cEnd nogen
```
## Description

- **Inferred:** 87 lines of masm-win assembly. The body contains 5 call/jump instructions and references 10 registers.
- Calls: ValidateFreeSpaces, gcmpheap, gcheckfree, gdiscard.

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
| Registers referenced | AH, AL, AX, BX, CX, DI, DL, DX, ES, SI |
| Push / pop | 7 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 26 | import | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 296 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 67 | import | confirmed (ambiguous name) |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 363 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 33 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 581 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 649 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 43 | import | confirmed (ambiguous name) |
| [gavail](/functions/win31-core-kernel/gavail-6d559557) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 167 | call | confirmed (ambiguous name) |
| [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 333 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 27 | import | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 262 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 62 | import | confirmed (ambiguous name) |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 382 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 41 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 596 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 646 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 37 | import | confirmed (ambiguous name) |
| [gavail](/functions/win31-core-kernel/gavail-79947fae) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 158 | call | confirmed (ambiguous name) |
| [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 338 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 26
assumes CS,CODE

externNP gcompact
externNP gmovebusy
externNP gmoveable
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 296

do_compact:
	call	gcompact
	SetKernelDS
	mov	gsearch_state_machine,codeOFFSET gsearch_fail
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 67
externNP gfreeall
externNP galign
externNP gcompact
externNP gmovebusy
externNP gsearch
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 363
	Trace_Out "Discarding the World."
	INT3_TEST
	call	gcompact
	call	gleave
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 33
;externNP gcheckfree
externNP gmovebusy
externNP gcompact
externNP glruadd
externNP glrudel
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 581
racompact:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	jmps	racantmove
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 649
racmove3:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	mov	dx,ax			; DX = size of largest free block
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 43

externNP real_dos
externNP gcompact
externNP get_physical_address
externNP get_arena_pointer
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 167
cBegin nogen
	mov	byte ptr [di].gi_cmpflags,0
	call	gcompact
	mov	es,[di].hi_first
	xor	dx,dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 333
try_compacting:
	mov	dx,new_size
	call	gcompact		; Try compacting to get new reserve
	call	will_gi_reserve_fit
	jnc	new_okay
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 27
assumes CS,CODE

externNP gcompact
externNP gmovebusy
externNP gslide
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 262
do_compact:
	mov	gsearch_state_machine,codeOFFSET gsearch_fail
	call	gcompact

over_compact:
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 62
externNP gfreeall
externNP galign
externNP gcompact
externNP gmovebusy
externNP gsearch
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 382
	mov	[di].gi_cmpflags, GA_DISCCODE+COMPACT_ALLOC
	mov	edx, -1
	call	gcompact
	GLEAVE32
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 41
;externNP gcheckfree
externNP gmovebusy
externNP gcompact
externNP glruadd
externNP glrudel
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 596
racompact:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	jmps	racantmove
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 646
racmove3:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	mov	dx,ax			; DX = size of largest free block
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 37


externNP gcompact

```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 158
	push	ecx
	mov	byte ptr [di].gi_cmpflags,0
	call	gcompact

	mov	cx,word ptr [di].gi_disfence_hi	; ECX has address of fence
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 338
	push	edx
	mov	edx,new_size
	call	gcompact		; Try compacting to get new reserve
	mov	ecx, new_size
	call	guncompact		; slide stuff down after compact
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ValidateFreeSpaces](/functions/win31-core-kernel/validatefreespaces-bb1425c1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 110 | call | confirmed |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 117 | call | confirmed |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 126 | call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 131 | call | confirmed |
| [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 140 | call | confirmed |

## Related functions

- [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-bf337728) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
