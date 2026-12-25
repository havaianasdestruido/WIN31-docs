---
title: "free_sel (KERNEL) (3PROTECT.ASM)"
description: "free_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 975) that destroys or releases an object. Signature, definition, callers and call…"
keywords:
  - "free_sel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/free-sel-d7e82866"
sidebar_label: "free_sel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"free_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 975) that destroys or releases an object. Signature, definition, callers and call\\u2026\",\"headline\":\"free_sel (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"free_sel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-sel-d7e82866\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-sel-d7e82866\",\"name\":\"free_sel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"free_sel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# free_sel

free_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 975) that destroys or releases an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L975) |
| Lines | 975-1023 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	free_sel,<PUBLIC,NEAR>,<ax,bx,si,ds>
```
## Full definition

```nasm
cProc	free_sel,<PUBLIC,NEAR>,<ax,bx,si,ds>
	parmW	selector
cBegin
	pushf				; !!! for the nonce
	mov	bx,selector		;  must be careful in gcompact
					;  to ignore error return
	call	SetKernelDSProc		; Must call direct in this file
	ReSetKernelDS

if ROM
	; don't free ROM selectors...
	cmp	bx, sel1stAvail
	jb	sel_freed
endif

	cmp	gdtdsc, 0
	je	short give_to_win386

	sel_check bx
	mov	si, bx
	shr	si, 1
	cmp	si, SelTableLen
if 0
	mov	si, SelTableLen
	shl	si, 1
	cmp	bx, si
endif
	jae	short give_to_win386

	mov	si, FirstFreeSel
	inc	CountFreeSel
	mov	ds, gdtdsc
	UnSetKernelDS
					; Link into list
	mov	ax, [si]		; ax := head.next
	mov	[si], bx		; head.next := new
	mov	[bx], ax		; new.next := ax
	mov	word ptr [bx][2], 0
	mov	dword ptr [bx][4], MY_SEL SHL 8	; Make it free
	jmps	sel_freed


give_to_win386:
	or	bl, SEG_RING		; Ensure Table bit correct
	mov	ax, 1
	int	31h
sel_freed:
	popf
cEnd
```
## Description

- **Inferred:** 49 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: SetKernelDSProc.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, DS, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 36 | import | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 230 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 613 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 680 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 751 | call | confirmed (ambiguous name) |
| [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1047 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 55 | import | confirmed (ambiguous name) |
| [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 377 | call | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 994 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 50 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 705 | call | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 906 | call | confirmed (ambiguous name) |
| [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1144 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 63 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 676 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 712 | call | confirmed (ambiguous name) |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 778 | call | confirmed (ambiguous name) |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 721 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1079 | call | confirmed |
| [far_free_temp_sel](/functions/win31-core-kernel/far-free-temp-sel-c5eb3aa8) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2233 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 106 | import | confirmed (ambiguous name) |
| [ExitCall](/functions/win31-core-kernel/exitcall-d857fc69) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 737 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 256 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1059 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1067 | call | confirmed (ambiguous name) |
| [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2361 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 36
externNP alloc_data_sel
externNP set_sel_limit
externNP free_sel
externNP get_blotto
externNP cmp_sel_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 230
	push	es			; gslide will invalidate this block
	call	gslidecommon		; C - calling convention
	call	free_sel		; free the pushed selector
	pop	bx
	jmps	keep_sliding
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 613
	push	cx
	jb	short inopportune_free_space
	cCall	free_sel,<si>
	pop	cx
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 680
	rcr	bx, 1
ENDM
	cCall	free_sel,<si>
	mov	si, bx
	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 751
	loop	bogus_all
endif
	cCall	free_sel,<si>

no_clear:
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1047
ok:
endif
	cCall	free_sel,<es:[di].ga_prev>	; Free selector being removed
	mov	es:[di].ga_prev,si	; one we are removing.
	push	es			; Change it's back link
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 55
externNP alloc_data_sel_above
externNP alloc_data_sel_below
externNP free_sel
externNP PreallocSel
externNP AssociateSelector
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 377
	push	es			; gslide will invalidate this block
slide:	call	gslidecommon		; C - calling convention
	call	free_sel		; free the pushed selector
gslide_no_move:
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 994
gmb_slide:
	call	gslidecommon		; C - calling convention
	call	free_sel		; free the pushed selector
	jmp	gmbexit
not_adjacent:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 50
externNP mark_sel_PRESENT
externNP mark_sel_NP
externNP free_sel
externNP FreeSelArray
externNP GrowSelArray
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 705
	mov	ax, hMem
fsloop:
	cCall	free_sel,<ax>
	add	ax, 8
	loop	fsloop
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 906
	mov	bx, ax			; Selector to fill
	call	gzero			; zero fill extension
	cCall	free_sel,<bx>
ranz:
	mov	dx, si
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1144
	test	ah,DSC_DISCARDABLE		; discardable?
	jz	short free_all_handles_loop	; no, nothing to free
	cCall	free_sel,<bx>
	mov	word ptr [di-2], 0		; Remove owner from table
	jcxz	we_be_done
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 63
externNP mark_sel_PRESENT
externNP mark_sel_NP
externNP free_sel
externNP FreeSelArray
externNP GrowSelArray
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 676
	or	bx, bx			; Have alias selector?
	jz	short noSel		;  nope, all ok
	cCall	free_sel,<bx>
noSel:
	mov	bx, h
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 712
	cCall	AssociateSelector32,<ax,0,0>	; Disassociate new array
fsloop:
	cCall	free_sel,<ax>			; Free new selector array
	add	ax, 8
	loop	fsloop
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 778
	add	ax, dx			; First selector to free
ras_loop:
	cCall	free_sel,<ax>
	add	ax, SIZE DscPtr
	loop	ras_loop
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 721
	mov	bx, ax
gs_free_it:
	cCall	free_sel,<bx>		; Got the selectors, put them on
	lea	bx, [bx+DSC_LEN]	;   our free list the easy way...
	loop	gs_free_it
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1079

just_free_it:
	cCall	free_sel,<bx>		; (preserves cx)
	lea	bx, [bx+DSC_LEN]
	loop	just_free_it		; Any left to free
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2233
	parmW	selector
cBegin
	cCall	free_sel,<selector>
cEnd
```

<details>
<summary>6 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 106

externNP cmp_sel_address
externNP free_sel
externNP SegToSelector
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 737
        UnSetKernelDS
        xchg    bx, ds:[TDB_PDB]
        cCall   free_sel,<bx>           ; Free the PDB selector

        call    far ptr FreeTDB         ; Tosses PDB's memory
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 256
externNP set_physical_address
externNP set_sel_limit
externNP free_sel
externFP set_discarded_sel_owner
externNP SelToSeg
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1059
	pop	ax
	push	es
	cCall	free_sel,<ax>			; Free old CS selector
	cCall	IPrestoChangoSelector,<cs,MyCSAlias>	; Change our CS Alias
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1067
	xchg	ax,es:MyCSDS
	assumes es,nothing
	cCall	free_sel,<ax>			; Free old DS selector

	call	DebugDebug		; do after MyCSDS changes
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2361
	sti

	cCall	free_sel,<ax>

```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetKernelDSProc](/functions/win31-core-kernel/setkerneldsproc-be2ff1fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 981 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [far_alloc_data_sel16](/functions/win31-core-kernel/far-alloc-data-sel16-bbae5508) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-95f0f998) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
