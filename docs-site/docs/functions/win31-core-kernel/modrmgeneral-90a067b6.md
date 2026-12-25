---
title: "ModRMGeneral (KERNEL)"
description: "and assembler nearby. Signature, definition, callers and call sites for ModRMGeneral in the documented Windows 3.1 source tree."
keywords:
  - "ModRMGeneral"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/modrmgeneral-90a067b6"
sidebar_label: "ModRMGeneral"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"and assembler nearby. Signature, definition, callers and call sites for ModRMGeneral in the documented Windows 3.1 source tree.\",\"headline\":\"ModRMGeneral (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ModRMGeneral, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/modrmgeneral-90a067b6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/modrmgeneral-90a067b6\",\"name\":\"ModRMGeneral\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ModRMGeneral\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ModRMGeneral

and assembler nearby.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L387) |
| Lines | 387-406 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | internal (static) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
STATIC void ModRMGeneral(byte op) {
```
## Full definition

```c
STATIC void ModRMGeneral(byte op) {
  int mod = op >> 6;
  int rm = op & 7;

  if (adrSize) {			/* do 32 bit addressing */
    if (mod == 3) return; /*XReg(w, rm);	/* register operand */

    if (rm == 4) 			/* [esp+?] is special S-I-B style */
      GetByte();

    if (mod==1) GetImmAdr(0);
    else if (mod == 2) GetImmAdr(1);
  } else {				/* do 16 bit addressing */
    if (mod == 3) return;/* XReg(w, rm);	/* register operand */
    if (mod == 0 && rm == 6) 		/* [bp] becomes [mem16] */
      GetImmAdr(1);
    else if (mod) 			/* (mod3 already returned) */
      GetImmAdr(mod-1);			/* mod==1 is byte, mod==2 is (d)word */
  }
} /* ModRMGeneral */
```
## Description

- Source comment: and assembler nearby. :-)
- **Inferred from the code:** the definition spans lines 387-406 (20 lines) and contains 8 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: GetByte (line 395), GetImmAdr (line 397), GetImmAdr (line 398), GetImmAdr (line 402), GetImmAdr (line 404).

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

The declaration returns `void`; no value is returned.

### Side effects

- Performs 2 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 8 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [F](/functions/win31-core-kernel/f-5df065b4) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 412 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 412

STATIC void F(void) {
  ModRMGeneral(GetByte());
  gpSafe = 1;
} /* F */
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 395 | call | confirmed |
| [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 397 | call | confirmed |
| [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 398 | call | confirmed |
| [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 402 | call | confirmed |
| [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 404 | call | confirmed |

## Related functions

- [InitDisAsm86](/functions/win31-core-kernel/initdisasm86-906991b6) — WIN31/CORE/KERNEL/DISASM.C
- [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) — WIN31/CORE/KERNEL/DISASM.C
- [GetWord](/functions/win31-core-kernel/getword-7a0c1a1d) — WIN31/CORE/KERNEL/DISASM.C
- [GetDWord](/functions/win31-core-kernel/getdword-607e79d1) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmData](/functions/win31-core-kernel/getimmdata-ff71a4b8) — WIN31/CORE/KERNEL/DISASM.C
- [PopSeg](/functions/win31-core-kernel/popseg-0f57065f) — WIN31/CORE/KERNEL/DISASM.C
- [F](/functions/win31-core-kernel/f-5df065b4) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) — WIN31/CORE/KERNEL/DISASM.C
- [IsPrefix](/functions/win31-core-kernel/isprefix-06783e7d) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) — WIN31/CORE/KERNEL/DISASM.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
