---
title: "IsPrefix (KERNEL)"
description: "IsPrefix (function in WIN31/CORE/KERNEL/DISASM.C, line 516) tests a condition and returns a boolean. Signature, definition, callers and call sites for…"
keywords:
  - "IsPrefix"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/isprefix-06783e7d"
sidebar_label: "IsPrefix"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IsPrefix (function in WIN31/CORE/KERNEL/DISASM.C, line 516) tests a condition and returns a boolean. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"IsPrefix (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsPrefix, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isprefix-06783e7d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isprefix-06783e7d\",\"name\":\"IsPrefix\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsPrefix\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsPrefix

IsPrefix (function in WIN31/CORE/KERNEL/DISASM.C, line 516) tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L516) |
| Lines | 516-544 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
int IsPrefix(byte op0) {
```
## Full definition

```c
int IsPrefix(byte op0) {
  switch (op0) {			/* check for prefix bytes */

#define CSEG 0x2e
#define DSEG 0x3e
#define ESEG 0x26
#define SSEG 0x36
#define FSEG 0x64
#define GSEG 0x65
#define REP 0xf3
#define REPNE 0xf2
#define DATA32 0x66
#define ADR32 0x67

    case CSEG:  SetMemSeg(memCS); break;
    case DSEG:  SetMemSeg(memDS); break;
    case ESEG:  SetMemSeg(memES); break;
    case SSEG:  SetMemSeg(memSS); break;
    case FSEG:  SetMemSeg(memFS); break;
    case GSEG:  SetMemSeg(memGS); break;
    case REP:   gpRegs |= strCX; break;
    case REPNE: gpRegs |= strCX; break;
    case ADR32: adrSize = !adrSize; break;
    case DATA32:dataSize = !dataSize; break;
    default:
      return 0;
  }
  return 1;
} /* IsPrefix */
```
## Description

- **Inferred from the code:** the definition spans lines 516-544 (29 lines) and contains 11 branch keywords and 0 loop constructs.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `0`, `1`.

### Side effects

- Performs 4 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `0`, `1`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 11 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 563 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 563
  do {
    op0 = GetByte();
  } while (IsPrefix(op0));
  opclass = lookup[op0];
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |

## Related functions

- [InitDisAsm86](/functions/win31-core-kernel/initdisasm86-906991b6) — WIN31/CORE/KERNEL/DISASM.C
- [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) — WIN31/CORE/KERNEL/DISASM.C
- [GetWord](/functions/win31-core-kernel/getword-7a0c1a1d) — WIN31/CORE/KERNEL/DISASM.C
- [GetDWord](/functions/win31-core-kernel/getdword-607e79d1) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmData](/functions/win31-core-kernel/getimmdata-ff71a4b8) — WIN31/CORE/KERNEL/DISASM.C
- [PopSeg](/functions/win31-core-kernel/popseg-0f57065f) — WIN31/CORE/KERNEL/DISASM.C
- [ModRMGeneral](/functions/win31-core-kernel/modrmgeneral-90a067b6) — WIN31/CORE/KERNEL/DISASM.C
- [F](/functions/win31-core-kernel/f-5df065b4) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) — WIN31/CORE/KERNEL/DISASM.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
