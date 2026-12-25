---
title: "GlobalInit (KERNEL)"
description: "GlobalInit is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 236) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GlobalInit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/globalinit-d8513891"
sidebar_label: "GlobalInit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GlobalInit is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 236) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GlobalInit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GlobalInit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalinit-d8513891\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalinit-d8513891\",\"name\":\"GlobalInit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GlobalInit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GlobalInit

GlobalInit is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 236) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEMINI.ASM#L236) |
| Lines | 236-420 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GlobalInit,<PUBLIC,NEAR>,<ds,si,di>
```
## Full definition

```nasm
cProc	GlobalInit,<PUBLIC,NEAR>,<ds,si,di>
	parmW   hdelta
	parmW   palloc
	parmW   pstart
	parmW	pend
	localW	hInitMem
	localW	allocated_sel
	localW	next_block
	localW	free_hi
	localW	free_lo
	localV	MemInfo,30h

cBegin

	mov	ax,palloc		; AX = block to mark allocated
	mov	bx,pstart		; BX = first available address
	mov	cx,hdelta		; CX = size (.25k) of master object
	mov	dx,pend 		; DX = last available address
	call	ginit

	mov	allocated_sel,ax

	xor	di,di			; Initialize master object
	mov	[di].hi_first,bx	; Fill in pointers to first and
	mov	[di].hi_last,dx 	; last blocks
	mov	[di].hi_count,5 	; 5 arena entries
	or	ax,ax
	jnz	allocated_block
	mov	[di].hi_count,4 	; 4 arena entries
allocated_block:
	mov	[di].gi_lruchain,di	; Nothing in LRU list so far
	mov	[di].gi_lrucount,di
	mov	[di].gi_lrulock,di	; ...and not locked
	mov	[di].gi_reserve,di	; No discardable code reserve area yet

	cCall	get_physical_address, <dx>
	mov	word ptr [di].gi_disfence,ax		; gi_disfence = hi_last
	mov	word ptr [di].gi_disfence_hi,dx

	mov	[di].hi_hdelta,32

	mov	[di].gi_alt_first,-1	; Fill in pointers to first and
	mov	[di].gi_alt_last,-1	;  last blocks, the -1 is necessary!!
	mov	[di].gi_alt_count,di	; # of arena entries
	mov	[di].gi_alt_lruchain,di
	mov	[di].gi_alt_lrucount,di	; MUST be 0!
	mov	[di].gi_alt_free_count,di
	mov	[di].gi_alt_reserve,di
	mov	[di].gi_alt_disfence,di
	mov	[di].gi_alt_pPhantom,-1	; MUST be -1!

	mov	bx,ds
	SetKernelDS es
	mov	hGlobalHeap,bx
	cCall	get_arena_pointer,<ds>

	mov	es,ax
	assumes es,nothing
	mov	es:[di].ga_handle,bx	; Point master object to handle
	mov	es:[di].ga_count,0
	push	es:[di].ga_next		; Push free block arena

ife ROM
	mov	es, [di].hi_last
endif
	mov	es,es:[di].ga_prev	; Point to allocated object before
	mov	bx,allocated_sel
	StoH	bl			; It is moveable

	mov	es:[di].ga_handle,bx
	mov	hInitMem,bx
if ROM					; For ROM Windows, the alloc block is
	mov	es:[di].ga_count,1	;   krnl DS which needs to be locked!
else
	mov	es:[di].ga_count,0
endif
no_allocated_object:

; initialize free list

	mov	[di].gi_free_count,1
	mov	ax,[di].hi_first
	mov	cx,[di].hi_last
	mov	es,ax
	pop	bx				; Free block arena
	mov	es:[di].ga_freeprev,-1		; Fill in first sentinal
	mov	es:[di].ga_freenext,bx
	mov	es,cx
	mov	es:[di].ga_freeprev,bx		; Fill in last sentinal
	mov	es:[di].ga_freenext,-1
	mov	es,bx
	mov	es:[di].ga_freeprev,ax		; Link in free block
	mov	es:[di].ga_freenext,cx

GI_done:

;
; Now we must go out and grab some more memory
; Ask DPMI server what his biggest block is and
; grab it.
;
	cCall	GlobalPigAll

GI_add_DPMI_block:

	cCall	Find_DPMI_block

	or	ax,ax
	jnz	@F
GI_exitj:
	jmp	GI_exit
@@:
	mov	si,1
	xor	bx,bx
	jcxz	@F
	dec	si
	mov	bx,cx
@@:
	mov	dx,ax

	call	FormatHeapBlock 	;build the arenas in the XMS block
	assume	es:NOTHING

	push	ax			;save selector to ending block

	xor	bx,bx
	mov	es,[bx].hi_last 	;es:bx -> end sentinel existing block

	mov	es:[bx].ga_sig,GA_SIGNATURE	;it's no longer the Z block
	mov	es:[bx].ga_owner,GA_NOT_THERE
	mov	es:[bx].ga_next,si
	mov	cx,es:[bx].ga_freeprev
	mov	es:[bx].ga_freeprev,bx
	mov	es:[bx].ga_freenext,bx
	mov	es:[bx].ga_size,bx
	mov	dx,es

	mov	es,si			;es:bx -> initial sentinel new block
	mov	es:[bx].ga_owner,GA_NOT_THERE
	mov	es:[bx].ga_prev,dx
	mov	es:[bx].ga_size,bx

	pop	ax			;selector to new block end sentinel

	mov	es,cx			;es:bx -> prev block free arena
	mov	es:[bx].ga_freenext,di

	mov	es,ax			;ex:bx -> end sentinel new block
	mov	es:[bx].ga_sig,GA_ENDSIG	;the new Z block
	mov	es:[bx].ga_owner,-1
	mov	es:[bx].ga_next,ax
	mov	es:[bx].ga_freeprev,di
	mov	es:[bx].ga_freenext,-1
	mov	es:[bx].ga_size,GA_ALIGN

	mov	[bx].hi_last,ax 	;new ending arena
	add	[bx].hi_count,3 	;three more arenas
	inc	[bx].gi_free_count	;one more free block

	mov	es,di			;es:bx -> free arena new block
	mov	es:[bx].ga_freeprev,cx
	mov	es:[bx].ga_freenext,ax

	cCall	get_physical_address,<ax>	;gi_disfence = hi_last
	mov	word ptr [bx].gi_disfence,ax
	mov	word ptr [bx].gi_disfence_hi,dx

	jmp	GI_add_DPMI_block

GI_exit:

if ALIASES
	call	init_alias_list
endif

	mov	ax,hInitMem
	clc
	jmps	@f

GI_fail:
	xor	ax,ax
	stc
@@:

cEnd
```
## Description

- **Inferred:** 185 lines of masm-win assembly. The body contains 8 call/jump instructions and references 9 registers.
- Calls: ginit, get_physical_address, get_arena_pointer, GlobalPigAll, Find_DPMI_block, FormatHeapBlock, init_alias_list.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hdelta` | `WORD` | **Inferred:** declared with `parmW   hdelta`, a stack argument. |
| `palloc` | `WORD` | **Inferred:** declared with `parmW   palloc`, a stack argument. |
| `pstart` | `WORD` | **Inferred:** declared with `parmW   pstart`, a stack argument. |
| `pend` | `WORD` | **Inferred:** declared with `parmW	pend`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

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
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 241 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 660 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 688 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 241
externNP genter
externNP gleave
externNP GlobalInit
externNP DeleteTask
externNP BootSchedule
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 660
	inc	bx

	cCall	GlobalInit,<MASTER_OBJECT_SIZE,bx,BaseDsc,es:[PDB_block_len]>
	jnc	mem_init_ok
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 688
	mov	cx,es:[PDB_block_len]	; cx is end of memory
	mov	dx,MASTER_OBJECT_SIZE
	cCall	GlobalInit,<dx,bx,ax,cx>

	jc	@F			; passed through from ginit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 254 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 271 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 290 | call | confirmed |
| [GlobalPigAll](/functions/win31-core-kernel/globalpigall-9e286ddc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 337 | call | confirmed |
| [Find_DPMI_block](/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 341 | call | confirmed |
| [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 356 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 399 | call | confirmed |
| [init_alias_list](/functions/win31-core-kernel/init-alias-list-bf653d8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 408 | call | confirmed |

## Related functions

- [GlobalPigAll](/functions/win31-core-kernel/globalpigall-9e286ddc) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [Find_DPMI_block](/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-9726e472) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [init_alias_list](/functions/win31-core-kernel/init-alias-list-bf653d8d) — WIN31/CORE/KERNEL/2GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
