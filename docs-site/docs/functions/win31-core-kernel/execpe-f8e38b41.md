---
title: "ExecPE (KERNEL)"
description: "ExecPE is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 1132) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ExecPE"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/execpe-f8e38b41"
sidebar_label: "ExecPE"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ExecPE is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 1132) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ExecPE (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ExecPE, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/execpe-f8e38b41\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/execpe-f8e38b41\",\"name\":\"ExecPE\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ExecPE\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ExecPE

ExecPE is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 1132) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21TASK.ASM#L1132) |
| Lines | 1132-1189 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | ifdef WIN32S |
| Parser | asm |

## Signature

```nasm
cProc   ExecPE,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc   ExecPE,<PUBLIC,FAR>
cBegin  nogen
        push    ds
        mov     ax, SEG selExecPE
        mov     ds, ax

assumes DS, DATA

        mov     dx, selExecPE          ; check for a valid address
        or      dx, dx
        jnz     ep_x

        mov     ax, offExecPE
        or      ax, ax
        jnz     ep_err                 ; already failed, don't try again


        cCall   ISetErrorMode, <8000h>
        push    ax

        lea     ax, SZW32SYS
        cCall   LoadLibrary,<cs, ax>

        pop     dx
        push    ax
        cCall   ISetErrorMode,<dx>      ; restore original error mode
        pop     ax

        cmp     ax, 32
        jbe     ep_err

        push    ax
        push    0
        push    ExecPEOrd
        cCall   GetProcAddress
        or      dx,dx
        jz      ep_err
        mov     selExecPE, dx
        mov     offExecPE, ax
ep_x:

        pop     ax                      ; saved DS
        push    selExecPE               ; jmp to ExecPE
        push    offExecPE
        mov     ds, ax
        retf

ep_err:
                                        ; if w32sys support no available return
        mov     ax, 11                  ; invalid module format
        mov     offExecPE, ax           ; and record for next time

        pop     ds
	retf    10                      ; pop ExecPE parameters


assumes DS,NOTHING
cEnd    nogen
```
## Description

- **Inferred:** 58 lines of masm-win assembly. The body contains 2 call/jump instructions and references 4 registers.
- Calls: ISetErrorMode.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, CS, DS, DX |
| Push / pop | 8 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FarExecCall](/functions/win31-core-kernel/farexeccall-e5efa073) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 1031 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 1031
        push    es:[bx+2]           ; nCmdShow

        call    FAR PTR ExecPE
        pop     cx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ISetErrorMode](/functions/win31-core-kernel/iseterrormode-ed6676ea) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1149 | call | confirmed |
| [ISetErrorMode](/functions/win31-core-kernel/iseterrormode-ed6676ea) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1157 | call | confirmed |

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
- [BuildPDB](/functions/win31-core-kernel/buildpdb-b22bf650) — WIN31/CORE/KERNEL/I21TASK.ASM
- [FarExecCall](/functions/win31-core-kernel/farexeccall-e5efa073) — WIN31/CORE/KERNEL/I21TASK.ASM
- [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) — WIN31/CORE/KERNEL/I21TASK.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
