---
title: "PopSeg (KERNEL)"
description: "PopSeg (function in WIN31/CORE/KERNEL/DISASM.C, line 366) performs a specific step of the subsystem it belongs to. Signature, definition, callers and call…"
keywords:
  - "PopSeg"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/popseg-0f57065f"
sidebar_label: "PopSeg"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"PopSeg (function in WIN31/CORE/KERNEL/DISASM.C, line 366) performs a specific step of the subsystem it belongs to. Signature, definition, callers and call\\u2026\",\"headline\":\"PopSeg (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PopSeg, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/popseg-0f57065f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/popseg-0f57065f\",\"name\":\"PopSeg\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"PopSeg\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# PopSeg

PopSeg (function in WIN31/CORE/KERNEL/DISASM.C, line 366) performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L366) |
| Lines | 366-370 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
void PopSeg(int seg) {
```
## Full definition

```c
void PopSeg(int seg) {
  gpSafe = 1;
  gpRegs = seg;
  gpStack = 1;
} /* PopSeg */
```
## Description

- **Inferred from the code:** the definition spans lines 366-370 (5 lines) and contains 0 branch keywords and 0 loop constructs.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

The declaration returns `void`; no value is returned.

### Side effects

- Performs 3 assignment expressions, some of which may write through pointers or into structures.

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

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 445 | call | confirmed |
| [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 467 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 602 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 604 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 445
	case 0: return; /* "push	fs"; */
	case 1:
	  PopSeg(segFS);
	  return; /* "pop	fs"; */
	case 3: case 0xb:	/* bts, bt */
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 467
	case 8: return; /*"push	gs";*/
	case 9:
	  PopSeg(segGS);
	  return; /*"pop	gs";*/
	case 0xf:		/* imul */
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 602
    } else {
      if (op0 == 7)
	PopSeg(segES);			/* pop ES */
      else if (op0 == 0x1f)
	PopSeg(segDS);		/* pop DS */
```

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 604
	PopSeg(segES);			/* pop ES */
      else if (op0 == 0x1f)
	PopSeg(segDS);		/* pop DS */
    }
    goto DisAsmDone;
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [InitDisAsm86](/functions/win31-core-kernel/initdisasm86-906991b6) — WIN31/CORE/KERNEL/DISASM.C
- [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) — WIN31/CORE/KERNEL/DISASM.C
- [GetWord](/functions/win31-core-kernel/getword-7a0c1a1d) — WIN31/CORE/KERNEL/DISASM.C
- [GetDWord](/functions/win31-core-kernel/getdword-607e79d1) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmAdr](/functions/win31-core-kernel/getimmadr-7e1522bd) — WIN31/CORE/KERNEL/DISASM.C
- [GetImmData](/functions/win31-core-kernel/getimmdata-ff71a4b8) — WIN31/CORE/KERNEL/DISASM.C
- [ModRMGeneral](/functions/win31-core-kernel/modrmgeneral-90a067b6) — WIN31/CORE/KERNEL/DISASM.C
- [F](/functions/win31-core-kernel/f-5df065b4) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsmF](/functions/win31-core-kernel/disasmf-992261ef) — WIN31/CORE/KERNEL/DISASM.C
- [IsPrefix](/functions/win31-core-kernel/isprefix-06783e7d) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) — WIN31/CORE/KERNEL/DISASM.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
