---
title: "DisAsmF (KERNEL)"
description: "Sorry, but this is just too ugly to comment Signature, definition, callers and call sites for DisAsmF in the documented Windows 3.1 source tree."
keywords:
  - "DisAsmF"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/disasmf-992261ef"
sidebar_label: "DisAsmF"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Sorry, but this is just too ugly to comment Signature, definition, callers and call sites for DisAsmF in the documented Windows 3.1 source tree.\",\"headline\":\"DisAsmF (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DisAsmF, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/disasmf-992261ef\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/disasmf-992261ef\",\"name\":\"DisAsmF\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DisAsmF\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DisAsmF

Sorry, but this is just too ugly to comment

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L420) |
| Lines | 420-514 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | internal (static) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
STATIC void DisAsmF(void) {
```
## Full definition

```c
STATIC void DisAsmF(void) {
  byte op0;

  op0 = GetByte();
  switch (op0 >> 4) {			/* switch on top 4 bits of opcode */
    case 0:
#if 0
      switch (op0 & 0xf) {
	case 0: /* grp6 - scary */
	case 1: /* grp7 - scary */
	case 2: /* lar */
	case 3:	/* lsl */
	default:
      }
#endif
      break;

    case 9: /* byte set on condition */
      ModRMF(memWrite);
      return;

    case 0xa:
      switch (op0 & 0xf) {
	case 0: return; /* "push	fs"; */
	case 1:
	  PopSeg(segFS);
	  return; /* "pop	fs"; */
	case 3: case 0xb:	/* bts, bt */
	  ModRMF(memRMW);
	  return;

	case 4: case 0xc:	/* shrd, shld */
	  ModRMF(memRMW);
	  GetImmData(0);
	  return;
	case 5: case 0xd:	/* shrd, shld */
	  ModRMF(memRMW);
	  return;
	case 6:			/* cmpxchg */
	  gpSafe = 1;
	  ModRM(GetByte(), 0, memRMW);
	  return;
	case 7:			/* cmpxchg */
	  ModRMF(memRMW);
	  return;
	case 8: return; /*"push	gs";*/
	case 9:
	  PopSeg(segGS);
	  return; /*"pop	gs";*/
	case 0xf:		/* imul */
	  ModRMF(memRead);
	  return;
      }
      break;

    case 0xb:
      switch (op0 & 0xf) {
	case 2:	case 4: case 5:
	  if (op0 & 2) {
	    /* "lss"*/
	  } else { /* : (op0 &1) ? "lgs" : "lfs"; */
	    ModRMF(memRead);
	  }
	  return;
	case 3: case 0xb:	/* btc, btr */
	  ModRMF(memRMW);
	  return;
	case 6: case 7: case 0xe: case 0xf:	/* movsx, movzx */
	  dataSize = 0;
	  ModRMF(memRead);
	  return;
	case 0xa:
	  ModRMF(memRMW);
	  GetImmData(0);
	  return;
	case 0xc: case 0xd:  	/* bsr, bsf */
	  ModRMF(memRead);
	  return;
      }
      break;

    case 0xc:
      if (op0 > 0xc7) {	/* bswap */
	return;
      }
      if (op0 < 0xc2) {	/* xadd */
	ModRMF(memRMW);
	return;
      }
      break;
    default:
      break;
  }
  return;
} /* DisAsmF */
```
## Description

- Source comment: Sorry, but this is just too ugly to comment
- **Inferred from the code:** the definition spans lines 420-514 (95 lines) and contains 42 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: GetByte (line 423), PopSeg (line 445), GetImmData (line 453), GetByte (line 460).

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

**Inferred:** 42 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL/DISASM.C](/files/win31-core-kernel/disasm-c-40037d68) | 610 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/DISASM.C, line 610

  if (op0 == 0x0f) {			/* is it an extended opcode? */
    DisAsmF();
    goto DisAsmDone;
  }
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 423 | call | confirmed |
| [PopSeg](/functions/win31-core-kernel/popseg-0f57065f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 445 | call | confirmed |
| [GetImmData](/functions/win31-core-kernel/getimmdata-ff71a4b8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 453 | call | confirmed |
| [GetByte](/functions/win31-core-kernel/getbyte-8ea85765) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 460 | call | confirmed |
| [PopSeg](/functions/win31-core-kernel/popseg-0f57065f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 467 | call | confirmed |
| [GetImmData](/functions/win31-core-kernel/getimmdata-ff71a4b8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 493 | call | confirmed |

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
- [IsPrefix](/functions/win31-core-kernel/isprefix-06783e7d) — WIN31/CORE/KERNEL/DISASM.C
- [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) — WIN31/CORE/KERNEL/DISASM.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
