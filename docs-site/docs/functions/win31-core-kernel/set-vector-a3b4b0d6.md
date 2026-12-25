---
title: "Set_Vector (KERNEL)"
description: "Set_Vector is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 274) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "Set_Vector"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/set-vector-a3b4b0d6"
sidebar_label: "Set_Vector"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Set_Vector is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 274) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"Set_Vector (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Set_Vector, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-vector-a3b4b0d6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-vector-a3b4b0d6\",\"name\":\"Set_Vector\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Set_Vector\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Set_Vector

Set_Vector is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 274) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21TASK.ASM#L274) |
| Lines | 274-328 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   Set_Vector,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc   Set_Vector,<PUBLIC,NEAR>
cBegin nogen
        push    di
        push    es
        call    IsItIntercepted
        jnz     notintercepted
        SetKernelDS es
        mov     es, CurTDB              ; We intercepted it, change
        UnSetKernelDS es                ; vector in the TDB
        mov     es:[di].off, dx
        mov     es:[di].sel, ds
        jmps    sv_done                 ; And just return
notintercepted:
        SetKernelDS es
        cmp     fBooting,1
        jz      sv_no_restrictions
        cmp     graphics,0              ; in the stand alone OS/2 box?
        jz      @F
ifdef   JAPAN
        push    ax
        push    bx                      ; 04/23/91 -yukini
        mov     bx,0
        cCall   [pJpnSysProc], <bx,ax>  ; call System.JapanInquireSystem to
                                        ; get vector can be modified or not.
        test    ax,ax
        pop     bx
        pop     ax
        jz      sv_done                 ; jump if cannot be modified
else
        cmp     al,1Bh
        jz      sv_done
        cmp     al,1Ch
        jz      sv_done
endif
@@:     cmp     al,21h                  ; trying to reset our traps?
        jz      sv_done
        cmp     al,24h                  ; trying to reset our traps?
        jz      sv_done
sv_no_restrictions:
        cmp     al,21h
        jnz     bodacious_cowboys
        mov     lpint21.off,dx
        mov     lpint21.sel,ds
bodacious_cowboys:
        call    real_DOS

sv_done:
        pop     es
        pop     di
        pop     ds
        pop     bp                      ; clean up stack
        dec     bp
        STIRET

cEnd nogen
```
## Description

- **Inferred:** 55 lines of masm-win assembly. The body contains 2 call/jump instructions and references 8 registers.
- Calls: IsItIntercepted, real_dos.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BP, BX, DI, DS, DX, ES |
| Push / pop | 4 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IsItIntercepted](/functions/win31-core-kernel/isitintercepted-68a5acf6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 278 | call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 318 | call | confirmed |

## Related functions

- [Set_DTA](/functions/win31-core-kernel/set-dta-8c12273e) — WIN31/CORE/KERNEL/I21TASK.ASM
- [SaveRegs](/functions/win31-core-kernel/saveregs-78ed29b2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [RestoreRegs](/functions/win31-core-kernel/restoreregs-273ee5e2) — WIN31/CORE/KERNEL/I21TASK.ASM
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
- [ExecPE](/functions/win31-core-kernel/execpe-f8e38b41) — WIN31/CORE/KERNEL/I21TASK.ASM
- [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) — WIN31/CORE/KERNEL/I21TASK.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
