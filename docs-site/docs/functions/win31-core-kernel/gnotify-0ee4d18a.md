---
title: "gnotify (KERNEL)"
description: "gnotify is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 544) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gnotify"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gnotify-0ee4d18a"
sidebar_label: "gnotify"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gnotify is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 544) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gnotify (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gnotify, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gnotify-0ee4d18a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gnotify-0ee4d18a\",\"name\":\"gnotify\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gnotify\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gnotify

gnotify is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 544) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMOREME.ASM#L544) |
| Lines | 544-717 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gnotify,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gnotify,<PUBLIC,NEAR>
cBegin nogen
	push	si
	push	di
	xor	ah,ah
	mov	di,cx
	mov	cx,ax
	mov	si,bx
	loop	notify_discard
	errnz	<GN_MOVE - 1>

;-----------------------------------------------------------------------;
;  Here for a segment that moved.					;
;-----------------------------------------------------------------------;

why_bother:

	mov	cx,ds
	cmp	cx,si			; Did we move DS?
	jne	notify_exit_0		; No, continue
notify_exit_0:
	jmp	notify_exit

notify_discard:
;;;;;;	loop	notify_exit
	loop	notify_exit_0
	errnz	<GN_DISCARD - 2>

;-----------------------------------------------------------------------;
;  Here for a segment discarded.					;
;-----------------------------------------------------------------------;

	xor	ax,ax
	test	bl,1
	jnz	notify_exit_0		; SDK is wrong, can't free fixed.
	push	ax
	cCall	GetAccessWord,<bx>
	test	ah, DSC_DISCARDABLE
	pop	ax
	jz	notify_exit_0

	test	es:[ga_flags],GAH_NOTIFY
	jnz	@F
	jmp	dont_bother_asking
@@:

	push	bx
	push	cx
	push	dx
	mov	ax,1
	mov	es,es:[ga_owner]
	cmp	es:[ne_magic],NEMAGIC
	jz	dont_ask		; doesn't belong to a particular task
	mov	ax,es
	SetKernelDS es
	push	HeadTDB 		; Look for TDB that owns this block.
find_TDB:
	pop	cx
	jcxz	dont_ask
	mov	es,cx
	UnSetKernelDS es
	push	es:[TDB_next]
	cmp	ax,es:[TDB_PDB]
	jnz	find_TDB
	pop	cx			; clear stack in 1 byte
	mov	cx,word ptr es:[TDB_GNotifyProc][0]	; paranoia
	cmp	cx,word ptr es:[TDB_GNotifyProc][2]
	jz	dont_ask
	push	ds
	SetKernelDS

;;;	xor	cx, cx			; Hack from hell for Legend
;;;	cmp	ax, cur_dos_PDB		; Are we on task's PDB
;;;	je	nothing_to_hack		;   Yes, fine
;;;	mov	cx, cur_dos_PDB		; No, save the PDB to restore
;;;	push	ax
;;;	push	bx
;;;	mov	bx, ax
;;;	mov	cur_dos_PDB, bx		; And point us to the task's
;;;	mov	Win_PDB, bx
;;;	mov	ah, 50h
;;;	call	real_dos
;;;	pop	bx
;;;	pop	ax
;;;nothing_to_hack:
;;;	push	cx			; Save old PDB (if any)

	push	Win_PDB			; Save current PDB
	mov	Win_PDB, ax		; Ensure it is the task's

	or	Kernel_Flags[1],kf1_GLOBALNOTIFY

	push	es:[TDB_GNotifyProc]+2	; push addr of func to call onto stack
	push	es:[TDB_GNotifyProc]

	push	bx			; push arg for notify proc

	mov	ax,ss			; Zap segment regs so DS
	mov	ds,ax			; doesn't get diddled by callee
	mov	es,ax

	mov	bx,sp
	call	dword ptr ss:[bx]+2
	add	sp,4			; clean up stack.

	SetKernelDS
	and	Kernel_Flags[1],not kf1_GLOBALNOTIFY

	pop	Win_PDB			; Restore PDB

;;;	pop	bx			; Saved PDB
;;;	or	bx, bx			; Was there one?
;;;	jz	@F			;   Nope.
;;;	push	ax
;;;	mov	ah, 50h			; Set it back...
;;;	mov	cur_dos_PDB, bx
;;;	mov	Win_PDB, bx
;;;	call	real_dos
;;;	pop	ax
;;;@@:

	pop	ds
	UnSetKernelDS

dont_ask:
	pop	dx
	pop	cx
	pop	bx
	or	ax,ax			; Well, can we?
	jz	notify_exit
dont_bother_asking:

	cCall	get_arena_pointer,<si>
	mov	es,ax
	mov	es,es:[ga_owner]
	cmp	es:[ne_magic],NEMAGIC
	jnz	not_in_exe
	mov	di,es:[ne_segtab]
	mov	cx,es:[ne_cseg]
	jcxz	not_in_exe
;	 test	 es:[ne_flags],NENOTP
;	 jnz	 pt0a
;	 inc	 bx
pt0a:
	cmp	bx,es:[di].ns_handle
	jz	pt0b
	add	di,SIZE NEW_SEG1
	loop	pt0a
	jmps	not_in_exe
pt0b:
	and	byte ptr es:[di].ns_flags,not NSLOADED	 ; Mark as not loaded.
not_in_exe:

why_bother_again:
	xor	di,di
if SDEBUG
	cCall	DebugMovedSegment,<si,di>
endif
if LDCHKSUM
	call	ZeroSegmentChksum	; SI points to segment
endif
	mov	ax,1
notify_exit:
	or	ax,ax
	pop	di
	pop	si
	ret

gn_error:
	kerror	0FFh,<gnotify - cant discard segment>,si,si
	xor	ax,ax
	jmp	notify_exit

cEnd nogen
```
## Description

- **Inferred:** 174 lines of masm-win assembly. The body contains 3 call/jump instructions and references 12 registers.
- Calls: GetAccessWord, get_arena_pointer, DebugMovedSegment.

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

**Inferred:** 16 conditional jumps and 3 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AX, BL, BX, CX, DI, DS, DX, ES, SI, SP, SS |
| Push / pop | 13 / 10 |
| Stack adjustment | 4 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 37 | import | confirmed (ambiguous name) |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 710 | call | confirmed (ambiguous name) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1288 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 37 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 340 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 41 | import | confirmed (ambiguous name) |
| [gmove](/functions/win31-core-kernel/gmove-8656e537) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 479 | call | confirmed (ambiguous name) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1068 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 45 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 360 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 37
externNP gcheckfree
externNP gdel_free
externNP gnotify
externNP Enter_gmove_stack
externNP Leave_gmove_stack
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 710

	mov	ax, GN_MOVE
	call	gnotify			; Call global notify procedure
	pop	dx			; DX = #paragraphs to move
	pop	cx			; CH has fUpDown, CL = 0
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1288
	mov	al,GN_DISCARD		; AX = GN_DISCARD
	push	es
	call	gnotify
	pop	es
	jz	cant_discard		; Skip this handle if not discardable
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 37
externNP glrudel
externNP glrutop
externNP gnotify
externNP henum
externNP is_there_theoretically_enough_space
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 340
	mov	bx,hMem 		; BX = handle
	push	es
	call	gnotify			; See if okay to discard
	pop	es
	jz	radiscard_fail		; No, do nothing
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 41
externNP gdel_free
externNP gsplice
externNP gnotify
externNP genter
externNP gleave
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 479
	mov	ax, GN_MOVE
	push	cx			; Save client data address
	call	gnotify			; Call global notify procedure
	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1068
	mov	bx,ds:[esi].pga_handle	; BX = handle
	mov	al,GN_DISCARD		; AX = GN_DISCARD
	call	gnotify
	jz	short cant_discard		; Skip this handle if not discardable
	call	glrudel			; Delete handle from LRU chain
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 45
externNP glrudel
externNP glrutop
externNP gnotify
externNP is_there_theoretically_enough_space
externNP can_we_clear_this_space
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 360
	mov	bx, ds:[esi].pga_handle	; BX = handle
	push	es
	call	gnotify			; See if okay to discard
	pop	es
	jz	short rafail		; No, do nothing
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 580 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 676 | call | confirmed |
| [DebugMovedSegment](/functions/win31-core-kernel/debugmovedsegment-b1a379e5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 700 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-570fa173) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-3493ee9c) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-6d559557) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-d10487cf) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-b3d16ef7) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetReserve](/functions/win31-core-kernel/setreserve-6f90d37b) — WIN31/CORE/KERNEL/2GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
