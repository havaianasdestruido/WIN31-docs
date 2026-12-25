---
title: "GetWord (KERNEL)"
description: "GetWord (function in WIN31/CORE/KERNEL/DISASM.C, line 336) retrieves a value. Signature, definition, callers and call sites for GetWord in the documented…"
keywords:
  - "GetWord"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/getword-7a0c1a1d"
sidebar_label: "GetWord"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetWord (function in WIN31/CORE/KERNEL/DISASM.C, line 336) retrieves a value. Signature, definition, callers and call sites for GetWord in the documented\\u2026\",\"headline\":\"GetWord (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetWord, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getword-7a0c1a1d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getword-7a0c1a1d\",\"name\":\"GetWord\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetWord\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetWord

GetWord (function in WIN31/CORE/KERNEL/DISASM.C, line 336) retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L336) |
| Lines | 336-340 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | internal (static) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
STATIC word GetWord(void) {
```
## Full definition

```c
STATIC word GetWord(void) {		/* Read two bytes from code seg */
  word w = *(word far *)code;
  code += 2;
  return w;
} /* GetWord */
```
## Description

- **Inferred from the code:** the definition spans lines 336-340 (5 lines) and contains 0 branch keywords and 0 loop constructs.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `w`.

### Side effects

- Performs 2 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

Straight-line code: no branch or loop keywords in the body (O(1)).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [InitDisAsm86](/functions/win31-core-kernel/initdisasm86-906991b6) — WIN31/CORE/KERNEL/DISASM.C
- [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) — WIN31/CORE/KERNEL/DISASM.C
- [GetDWord](/functions/win31-core-kernel/getdword-607e79d1) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmData](/functions/win31-core-kernel/getimmdata-ff71a4b8) — WIN31/CORE/KERNEL/DISASM.C
- [PopSeg](/functions/win31-core-kernel/popseg-0f57065f) — WIN31/CORE/KERNEL/DISASM.C
- [ModRMGeneral](/functions/win31-core-kernel/modrmgeneral-90a067b6) — WIN31/CORE/KERNEL/DISASM.C
- [F](/functions/win31-core-kernel/f-5df065b4) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) — WIN31/CORE/KERNEL/DISASM.C
- [IsPrefix](/functions/win31-core-kernel/isprefix-06783e7d) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) — WIN31/CORE/KERNEL/DISASM.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
