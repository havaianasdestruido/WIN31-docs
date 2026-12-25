---
title: "StackWalk (KERNEL)"
description: "StackWalk (function in WIN31/CORE/KERNEL/RIP.C, line 462) performs a specific step of the subsystem it belongs to. It calls NextFrame(), IsCodeSelector()…"
keywords:
  - "StackWalk"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/stackwalk-98c52dd2"
sidebar_label: "StackWalk"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"StackWalk (function in WIN31/CORE/KERNEL/RIP.C, line 462) performs a specific step of the subsystem it belongs to. It calls NextFrame(), IsCodeSelector()\\u2026\",\"headline\":\"StackWalk (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"StackWalk, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/stackwalk-98c52dd2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/stackwalk-98c52dd2\",\"name\":\"StackWalk\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"StackWalk\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# StackWalk

StackWalk (function in WIN31/CORE/KERNEL/RIP.C, line 462) performs a specific step of the subsystem it belongs to. It calls NextFrame(), IsCodeSelector(), FindSegSyms() and FindSymbol().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/RIP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIP.C#L462) |
| Lines | 462-514 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
void StackWalk(WORD arg) {
```
## Full definition

```c
void StackWalk(WORD arg) {

/* WORD arg;	    /* NOTE: 'arg' is only used as a pointer into the frame. */
/*	     If we subtract 2 words from 'arg's location, we */
/*	     get the address of the previous frame's BP!!!   */
	WORD far	 *lpFrame;
	WORD		 wCurBP;
	WORD		 wCurRetOffset;
	WORD		 curCS;
	RIPINFO	 RipInfo;
	SEGDEF	 SegDef;

	RipInfo.pSymName = 0L;
	RipInfo.symFH    = -1;

	/* Have 'lpFrame' point to the previous frame's BP. */
	lpFrame = &arg - 2;

	curCS = 0;
	while (lpFrame = NextFrame(lpFrame))
	{
		/* Get the next BP.  Stop if it is zero. */
		wCurBP = *lpFrame;
		if (!wCurBP)
			break;

		/* Get the current frame's return address offset. */
		wCurRetOffset = lpFrame[1];

		/* Have we changed code segments (Far call && Different CS)? */
		if (((wCurBP & 1) || IsCodeSelector(lpFrame[2])) && (curCS != lpFrame[2]))
		{
			/* Yes, get the new segment's name. */
			curCS = lpFrame[2];
			FindSegSyms((LPRIPINFO)&RipInfo, (LPSEGDEF)&SegDef, curCS);
		}

		/* Move back to the address of the actual call instruction. */
		if ((wCurBP & 1) || IsCodeSelector(lpFrame[2]))
								/* Near or Far call? */
			wCurRetOffset -= 5;
		else
			wCurRetOffset -= 3;

		FindSymbol((LPRIPINFO)&RipInfo, (LPSEGDEF)&SegDef, wCurRetOffset);

		DebugWrite((LPSTR)RipInfo.symName, 0);

		DebugWrite(GetDebugString(DS_CRLF), 0);
	}
	if (RipInfo.symFH != -1)
		_lclose(RipInfo.symFH);
}
```
## Description

- **Inferred from the code:** the definition spans lines 462-514 (53 lines) and contains 5 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: NextFrame (line 481), IsCodeSelector (line 492), FindSegSyms (line 496), IsCodeSelector (line 500), FindSymbol (line 506), DebugWrite (line 508), GetDebugString (line 510), DebugWrite (line 510).

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

The declaration returns `void`; no value is returned.

### Side effects

- Performs 10 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 5 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 580 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 580
        if (rep /* || (DebugOptions & DBO_RIP_STACK) */) {
	    DebugWrite(GetDebugString(DS_STACKTRACE), 0);
	    StackWalk(0);
	}
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [NextFrame](/functions/win31-core-kernel/nextframe-1f68ce11) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 481 | call | confirmed |
| [IsCodeSelector](/functions/win31-core-kernel/iscodeselector-6ee74ada) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 492 | call | confirmed |
| [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 496 | call | confirmed |
| [IsCodeSelector](/functions/win31-core-kernel/iscodeselector-6ee74ada) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 500 | call | confirmed |
| [FindSymbol](/functions/win31-core-kernel/findsymbol-dbab150d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 506 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 508 | call | confirmed |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 510 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 510 | call | confirmed |

## Related functions

- [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) — WIN31/CORE/KERNEL/RIP.C
- [GetModName](/functions/win31-core-kernel/getmodname-dee6adea) — WIN31/CORE/KERNEL/RIP.C
- [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) — WIN31/CORE/KERNEL/RIP.C
- [FindSymbol](/functions/win31-core-kernel/findsymbol-dbab150d) — WIN31/CORE/KERNEL/RIP.C
- [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) — WIN31/CORE/KERNEL/RIP.C
- [NextFrame](/functions/win31-core-kernel/nextframe-1f68ce11) — WIN31/CORE/KERNEL/RIP.C
- [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) — WIN31/CORE/KERNEL/RIP.C
- [htoa](/functions/win31-core-kernel/htoa-330be51d) — WIN31/CORE/KERNEL/RIP.C
- [htoa0](/functions/win31-core-kernel/htoa0-ced38613) — WIN31/CORE/KERNEL/RIP.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
