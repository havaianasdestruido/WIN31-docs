---
title: "SetOwner (KERNEL)"
description: "SetOwner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2937) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetOwner"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setowner-14ee9178"
sidebar_label: "SetOwner"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetOwner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2937) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetOwner (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetOwner, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setowner-14ee9178\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setowner-14ee9178\",\"name\":\"SetOwner\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetOwner\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetOwner

SetOwner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2937) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L2937) |
| Lines | 2937-2945 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SetOwner,<PUBLIC,NEAR>,<ax,es>
```
## Full definition

```nasm
cProc	SetOwner,<PUBLIC,NEAR>,<ax,es>
	parmW	Selector
	parmW	owner
cBegin
	cCall	get_arena_pointer,<Selector>
	mov	es, ax
	push	owner
	pop	es:[ga_owner]
cEnd
```
## Description

- **Inferred:** 9 lines of masm-win assembly. The body contains 1 call/jump instructions and references 2 registers.
- Calls: get_arena_pointer.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Selector` | `WORD` | **Inferred:** declared with `parmW	Selector`, a stack argument. |
| `owner` | `WORD` | **Inferred:** declared with `parmW	owner`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FarSetOwner](/functions/win31-core-kernel/farsetowner-e9836fa8) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2931 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 128 | import | confirmed (ambiguous name) |
| [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 1216 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 20 | import | confirmed (ambiguous name) |
| [MySetOwner](/functions/win31-core-kernel/mysetowner-4c01c74e) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 368 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 330 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 947 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 798 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 79 | import | confirmed (ambiguous name) |
| [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 206 | call | confirmed (ambiguous name) |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1614 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 30 | import | confirmed (ambiguous name) |
| [LKExeHeader](/functions/win31-core-kernel/lkexeheader-c2f6c232) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 473 | call | confirmed (ambiguous name) |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 499 | call | confirmed (ambiguous name) |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 549 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/MISCAPI.ASM](/files/win31-core-kernel/miscapi-asm-cb24f2b0) | 43 | import | confirmed (ambiguous name) |
| [ISetHandleCount](/functions/win31-core-kernel/isethandlecount-f608c496) | [WIN31/CORE/KERNEL/MISCAPI.ASM](/files/win31-core-kernel/miscapi-asm-cb24f2b0) | 153 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 59 | import | confirmed (ambiguous name) |
| [DirectResAlloc](/functions/win31-core-kernel/directresalloc-a9a37bb2) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 116 | call | confirmed (ambiguous name) |
| [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 212 | call | confirmed (ambiguous name) |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 446 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2931
	parmW	owner
cBegin
	cCall	SetOwner,<Selector,owner>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 128

externNP DebugSysReq
externNP SetOwner

;----------------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 1216
	jcxz	GrowSFTToMaxRet		;no memory to allocate

	cCall	SetOwner,<ax,hExeHead>

; store the pointer to the new link in the current link.
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 20

sBegin	CODE
externNP SetOwner
externFP set_discarded_sel_owner
sEnd	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 368
	jz	set_owner_NP
;*	* set owner for present selectors
	cCall	SetOwner,<selector, owner>
	jmp	short end_set_owner
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 330
if ROM
externNP ROMInit
externNP SetOwner
externNP SetROMOwner
externNP alloc_data_sel16
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 947
else ;ROM	---------------------------------------------------------

	cCall	SetOwner,<ds,hExeHead>	  ;Who owns ya baby?
	cCall	SetROMOwner,<cs,hExeHead> ;IGROUP isn't loaded, but needs owner
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 798
@@:
	mov	ax,es			; Set owner to be itself
	cCall	FarSetOwner,<ax,ax>

	mov	dx,exetype
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 79
externNP CloseCachedFileHandle
externNP GetOwner
externNP SetOwner
externNP get_selector_length16
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 206

	mov	bx,dx
	cCall	SetOwner,<ax,es>

as3:	mov	ax,es:[si].ns_handle
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1614
	and	byte ptr es:[si].ns_flags, not NSLOADED
	or	byte ptr es:[si].ns_flags, NSALLOCED
	cCall	FarSetOwner, <ax, es>
	add	si, size NEW_SEG1
	add	dx, __AHINCR
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 30
;externW MyCSDS

externNP SetOwner

externFP set_discarded_sel_owner
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 473
endif
	UnSetKernelDS
	cCall	SetOwner,<es,es>
	mov	ax,es
reexit:
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 499
	or	byte ptr ds:[si].ns_flags,NSALLOCED

	cCall	SetOwner,<ax,ds>

	add	si,SIZE NEW_SEG1	; NRES segment
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 549
	or	byte ptr ds:[si].ns_flags,NSALLOCED

	cCall	SetOwner,<ax,ds>

	mov	ax,di			; Return offset to NR segment
```

```nasm
; File: WIN31/CORE/KERNEL/MISCAPI.ASM, line 43
endif

externNP SetOwner

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/MISCAPI.ASM, line 153

        ;** Prepare the new table and update the PDB for the new table
	cCall	SetOwner,<ax,si>	;Hide it from GlobalFreeAll
        mov     es, ax                  ;Point to new table with ES
	mov	WORD PTR ds:[PDB_JFN_Pointer][2], dx ;Save seg address
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 59
externNP MyLock
externNP GetOwner
externNP SetOwner
externNP GetCachedFileHandle
externNP CloseCachedFileHandle
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 116
	or	ax,ax
	jz	err_end
	cCall	SetOwner,<ax,cx>
	xchg	ax,dx
 err_end:
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 212
	or	ax,ax
	jz	arx
	cCall	SetOwner,<ax,cx>
	xchg	ax,dx
arx:
```

<details>
<summary>1 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 446

ats2a:
	cCall	FarSetOwner,<ax,ax>	; Set TDB owner to be itself
	cmp	fWOA,0			; Is this WinOldApp?
	mov	ds,ax
```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2941 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-1b7b5a92) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
