---
title: "InitDisAsm86 (KERNEL)"
description: "InitDisAsm86 (function in WIN31/CORE/KERNEL/DISASM.C, line 247) initialises state. Signature, definition, callers and call sites for InitDisAsm86 in the…"
keywords:
  - "InitDisAsm86"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/initdisasm86-906991b6"
sidebar_label: "InitDisAsm86"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"InitDisAsm86 (function in WIN31/CORE/KERNEL/DISASM.C, line 247) initialises state. Signature, definition, callers and call sites for InitDisAsm86 in the\\u2026\",\"headline\":\"InitDisAsm86 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"InitDisAsm86, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/initdisasm86-906991b6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/initdisasm86-906991b6\",\"name\":\"InitDisAsm86\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"InitDisAsm86\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# InitDisAsm86

InitDisAsm86 (function in WIN31/CORE/KERNEL/DISASM.C, line 247) initialises state.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L247) |
| Lines | 247-261 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | internal (static) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
STATIC void InitDisAsm86(void) {
```
## Full definition

```c
STATIC void InitDisAsm86(void) {
  int i, j;
  for (i=0; i<opCnt; i++) {		/* Init complex entries */
    for (j=0; j<(int)ops[i].count; j++)
      lookup[ops[i].base+j] = (byte)i + opBase;
  }

  for (i=0; i<simpleCnt; i++)		/* Init simple entries */
    lookup[simple[i].val] = (byte)(i + simpleBase);

  for (i=0; i<stringOpCnt; i++)	{	/* Init string op table */
    lookup[stringOp[i].val] = (byte)(i + stringOpBase);
    lookup[stringOp[i].val+1] = (byte)(i + stringOpBase);
  }
} /* InitDisAsm86 */
```
## Description

- **Inferred from the code:** the definition spans lines 247-261 (15 lines) and contains 4 branch keywords and 4 loop constructs.
- Reads global state: lookup.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

The declaration returns `void`; no value is returned.

### Side effects

- Performs 4 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 4 branch keywords and 4 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 555 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 555

  if (!init) {
    InitDisAsm86();
    init = 1;
  }
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) — WIN31/CORE/KERNEL/DISASM.C
- [GetWord](/functions/win31-core-kernel/getword-7a0c1a1d) — WIN31/CORE/KERNEL/DISASM.C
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
