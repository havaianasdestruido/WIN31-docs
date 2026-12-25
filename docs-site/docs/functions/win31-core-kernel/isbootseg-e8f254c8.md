---
title: "IsBootSeg (KERNEL)"
description: "IsBootSeg is an assembly entry point in WIN31/CORE/KERNEL/REBOOT.ASM (line 322) that tests a condition and returns a boolean."
keywords:
  - "IsBootSeg"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/isbootseg-e8f254c8"
sidebar_label: "IsBootSeg"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IsBootSeg is an assembly entry point in WIN31/CORE/KERNEL/REBOOT.ASM (line 322) that tests a condition and returns a boolean.\",\"headline\":\"IsBootSeg (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsBootSeg, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbootseg-e8f254c8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbootseg-e8f254c8\",\"name\":\"IsBootSeg\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsBootSeg\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsBootSeg

IsBootSeg is an assembly entry point in WIN31/CORE/KERNEL/REBOOT.ASM (line 322) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/REBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/REBOOT.ASM#L322) |
| Lines | 322-342 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   IsBootSeg, <NEAR,PUBLIC>
```
## Full definition

```nasm
cProc   IsBootSeg, <NEAR,PUBLIC>
cBegin  nogen
        SetKernelDS
        mov     dx,ax                   ;Put CS in DX for call
        mov     es,hExeHead             ;Get the first module on chain

IBS_Loop:
        cCall   IsModuleOwner           ;See if we can find the owner
        or      ax,ax                   ;Found?
        jnz     SHORT IBS_End           ;Yes, return TRUE
        mov     ax,es                   ;Get the module handle
        cmp     ax,hUser                ;If we just tried USER, we're done
        je      SHORT IBS_NotFound      ;Not found
        mov     es,es:[6]               ;Nope, get next module to try
        jmp     IBS_Loop

IBS_NotFound:
        xor     ax,ax                   ;Return FALSE

IBS_End:
cEnd
```
## Description

- **Inferred:** 21 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: IsModuleOwner.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | NEAR, PUBLIC |
| Registers referenced | AX, CS, DX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [KRebootProc](/functions/win31-core-kernel/krebootproc-43523d84) | [WIN31/CORE/KERNEL/REBOOT.ASM](/files/win31-core-kernel/reboot-asm-dda16a05) | 143 | call | confirmed |
| [TraceOut](/functions/win31-core-kernel/traceout-a7a49740) | [WIN31/CORE/KERNEL/REBOOT.ASM](/files/win31-core-kernel/reboot-asm-dda16a05) | 292 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/REBOOT.ASM, line 143

        ;** See if the owner of the code segment was loaded before USER
        cCall   IsBootSeg               ;Returns TRUE if owned by boot mod
        or      ax,ax                   ;Ok to nuke?
        jnz     RP_TraceOut             ;No, must trace out
```

```nasm
; File: WIN31/CORE/KERNEL/REBOOT.ASM, line 292
        cmp     ax,bx                   ;Our segment?
        je      SHORT TO_StillBad       ;Yes, can't nuke here!
        cCall   IsBootSeg               ;Returns TRUE if owned by boot mod
        or      ax,ax                   ;Ok to nuke?
        jnz     SHORT TO_StillBad       ;No, must continue tracing
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IsModuleOwner](/functions/win31-core-kernel/ismoduleowner-d592ca01) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 329 | call | confirmed |

## Related functions

- [KRebootInit](/functions/win31-core-kernel/krebootinit-9ba69df6) — WIN31/CORE/KERNEL/REBOOT.ASM
- [KRebootProc](/functions/win31-core-kernel/krebootproc-43523d84) — WIN31/CORE/KERNEL/REBOOT.ASM
- [TraceOut](/functions/win31-core-kernel/traceout-a7a49740) — WIN31/CORE/KERNEL/REBOOT.ASM
- [IsModuleOwner](/functions/win31-core-kernel/ismoduleowner-d592ca01) — WIN31/CORE/KERNEL/REBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
