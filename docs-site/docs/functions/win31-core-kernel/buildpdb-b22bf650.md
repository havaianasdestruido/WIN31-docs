---
title: "BuildPDB (KERNEL)"
description: "BuildPDB is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 901) that performs a specific step of the subsystem it belongs to."
keywords:
  - "BuildPDB"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/buildpdb-b22bf650"
sidebar_label: "BuildPDB"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BuildPDB is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 901) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"BuildPDB (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"BuildPDB, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/buildpdb-b22bf650\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/buildpdb-b22bf650\",\"name\":\"BuildPDB\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"BuildPDB\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# BuildPDB

BuildPDB is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 901) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21TASK.ASM#L901) |
| Lines | 901-963 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   BuildPDB,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc   BuildPDB,<PUBLIC,FAR>,<si,di>
        ParmW   oldPDB
        ParmW   newPDB
        ParmD   ParmBlock
        ParmW   newSize
        ParmW   fWOA
cBegin
        call    MapDStoDATA
        ReSetKernelDS

        push    Win_PDB                 ; Save current PDB

        mov     bx,oldPDB               ; set current PDB for copy
        mov     Win_PDB, bx

        mov     dx,newPDB
        mov     si,newSize
        mov     ah,55h                  ; duplicate PDB
        int     21h

        mov     bx, oldPDB
        mov     dx, newPDB
        mov     cur_dos_PDB, dx         ; DOS call 55h sets the PDB to this

nothing_to_close:

        pop     Win_PDB                 ; restore former PDB

        xor     di,di

        mov     cx, MyCSSeg
        mov     ds,dx
        UnSetKernelDS
        mov     es,dx
        add     si,dx
        mov     ax,oldPDB
        mov     [di].PDB_Parent_PID,ax  ; parent = OldPDB
        mov     [di].PDB_Block_Len,si

        mov     [di].PDB_Exit.off,codeOffset DosExitReturn
        mov     [di].PDB_Exit.sel, cx

; No private global heap yet.

        mov     [di].PDB_GlobalHeap.lo,di
        mov     [di].PDB_GlobalHeap.hi,di

; Set up proper command line stuff.

        lds     si,ParmBlock
        lds     si,ds:[si].lpcmdline    ; command line
        mov     di,PDB_DEF_DTA
        mov     cx,di
        cmp     fWOA,0
        jz      @F                      ; Winoldap can have long command line
        mov     cx,ds:[si]              ; get byte count
        cld
        movsb                           ; copy count byte
        inc     cx
        inc     si
@@:     rep     movsb                   ; Store command line.

cEnd
```
## Description

- **Inferred:** 63 lines of masm-win assembly. The body contains 1 call/jump instructions and references 9 registers.
- Calls: MapDStoDATA.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `oldPDB` | `WORD` | **Inferred:** declared with `ParmW   oldPDB`, a stack argument. |
| `newPDB` | `WORD` | **Inferred:** declared with `ParmW   newPDB`, a stack argument. |
| `ParmBlock` | `DWORD` | **Inferred:** declared with `ParmD   ParmBlock`, a stack argument. |
| `newSize` | `WORD` | **Inferred:** declared with `ParmW   newSize`, a stack argument. |
| `fWOA` | `WORD` | **Inferred:** declared with `ParmW   fWOA`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 27 | import | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 510 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 27

externFP SafeCall
externFP BuildPDB
externFP LockSegment
externFP UnlockSegment
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 510
	mov	bx,di
	mov	cx,256			; just include enough room for PDB
	cCall	BuildPDB,<dx,si,esbx,cx,fWOA>; go build it
	mov	ax,si			; link on another PDB
	push	ds
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 908 | call | confirmed |

## Related functions

- [Set_DTA](/functions/win31-core-kernel/set-dta-8c12273e) — WIN31/CORE/KERNEL/I21TASK.ASM
- [SaveRegs](/functions/win31-core-kernel/saveregs-78ed29b2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [RestoreRegs](/functions/win31-core-kernel/restoreregs-273ee5e2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [Set_Vector](/functions/win31-core-kernel/set-vector-a3b4b0d6) — WIN31/CORE/KERNEL/I21TASK.ASM
- [Get_Vector](/functions/win31-core-kernel/get-vector-4decb181) — WIN31/CORE/KERNEL/I21TASK.ASM
- [IsItIntercepted](/functions/win31-core-kernel/isitintercepted-68a5acf6) — WIN31/CORE/KERNEL/I21TASK.ASM
- [ExecCall](/functions/win31-core-kernel/execcall-56329df6) — WIN31/CORE/KERNEL/I21TASK.ASM
- [TerminatePDB](/functions/win31-core-kernel/terminatepdb-d8d6340e) — WIN31/CORE/KERNEL/I21TASK.ASM
- [DosExitReturn](/functions/win31-core-kernel/dosexitreturn-607eaaae) — WIN31/CORE/KERNEL/I21TASK.ASM
- [ExitCall](/functions/win31-core-kernel/exitcall-d857fc69) — WIN31/CORE/KERNEL/I21TASK.ASM
- [FreeTDB](/functions/win31-core-kernel/freetdb-f274f9a2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [set_PDB](/functions/win31-core-kernel/set-pdb-60bf79ac) — WIN31/CORE/KERNEL/I21TASK.ASM
- [get_PDB](/functions/win31-core-kernel/get-pdb-6344e2f8) — WIN31/CORE/KERNEL/I21TASK.ASM
- [FarExecCall](/functions/win31-core-kernel/farexeccall-e5efa073) — WIN31/CORE/KERNEL/I21TASK.ASM
- [ExecPE](/functions/win31-core-kernel/execpe-f8e38b41) — WIN31/CORE/KERNEL/I21TASK.ASM
- [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) — WIN31/CORE/KERNEL/I21TASK.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
