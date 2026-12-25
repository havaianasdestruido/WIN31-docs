---
title: "GetImmData (KERNEL)"
description: "GetImmData (function in WIN31/CORE/KERNEL/DISASM.C, line 358) retrieves a value. Signature, definition, callers and call sites for GetImmData in the…"
keywords:
  - "GetImmData"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/getimmdata-ff71a4b8"
sidebar_label: "GetImmData"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetImmData (function in WIN31/CORE/KERNEL/DISASM.C, line 358) retrieves a value. Signature, definition, callers and call sites for GetImmData in the\\u2026\",\"headline\":\"GetImmData (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetImmData, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getimmdata-ff71a4b8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getimmdata-ff71a4b8\",\"name\":\"GetImmData\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetImmData\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetImmData

GetImmData (function in WIN31/CORE/KERNEL/DISASM.C, line 358) retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L358) |
| Lines | 358-362 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | internal (static) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
STATIC int GetImmData(int w) {
```
## Full definition

```c
STATIC int GetImmData(int w) {	/* Get an immediate data value */
  if (!w) return GetImmByte();
  else if (!dataSize) return GetImmWord();
  return (int)GetImmDWord();
} /* GetImmData */
```
## Description

- **Inferred from the code:** the definition spans lines 358-362 (5 lines) and contains 2 branch keywords and 0 loop constructs.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `GetImmByte()`, `GetImmWord()`, `(int)GetImmDWord()`.

### Side effects

- No writes to indexed globals and no allocation calls were detected in the body (**Inferred**).

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 2 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 453 | call | confirmed |
| [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 493 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 618 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 633 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 640 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 647 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 690 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 453
	case 4: case 0xc:	/* shrd, shld */
	  ModRMF(memRMW);
	  GetImmData(0);
	  return;
	case 5: case 0xd:	/* shrd, shld */
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 493
	case 0xa:
	  ModRMF(memRMW);
	  GetImmData(0);
	  return;
	case 0xc: case 0xd:  	/* bsr, bsf */
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 618
      gpSafe = 1;
      if (op0 & 4) {
	GetImmData(op0&1);
      } else {
	int i;
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 633
      op1 = GetByte();
      ModRMInfo(op1, op0&1, Mid(op1) == 7 ? memRead : memRMW);
      GetImmData((op0&3)==1);
      break;
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 640
      op1 = GetByte();
      ModRMInfo(op1, op0&1, memRMW);
      if (!(op0 & 0x10)) GetImmData(0);
      break;
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 647
      op1 = GetByte();
      ModRMInfo(op1, op0&1, Read_RMW(Mid(op1) <2 || Mid(op1) >3));
      if (Mid(op1) < 2) GetImmData(op0&1);
      break;
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 690
      op1 = GetByte();
      ModRMInfo(op1, op0&1, memWrite);
      GetImmData(op0&1);
      break;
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
- [PopSeg](/functions/win31-core-kernel/popseg-0f57065f) — WIN31/CORE/KERNEL/DISASM.C
- [ModRMGeneral](/functions/win31-core-kernel/modrmgeneral-90a067b6) — WIN31/CORE/KERNEL/DISASM.C
- [F](/functions/win31-core-kernel/f-5df065b4) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) — WIN31/CORE/KERNEL/DISASM.C
- [IsPrefix](/functions/win31-core-kernel/isprefix-06783e7d) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) — WIN31/CORE/KERNEL/DISASM.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
