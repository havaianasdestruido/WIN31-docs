---
title: "NextFrame (KERNEL)"
description: "NextFrame (function in WIN31/CORE/KERNEL/RIP.C, line 421) performs a specific step of the subsystem it belongs to. It calls GetDebugString() and DebugWrite()."
keywords:
  - "NextFrame"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/nextframe-1f68ce11"
sidebar_label: "NextFrame"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"NextFrame (function in WIN31/CORE/KERNEL/RIP.C, line 421) performs a specific step of the subsystem it belongs to. It calls GetDebugString() and DebugWrite().\",\"headline\":\"NextFrame (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"NextFrame, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/nextframe-1f68ce11\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/nextframe-1f68ce11\",\"name\":\"NextFrame\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"NextFrame\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# NextFrame

NextFrame (function in WIN31/CORE/KERNEL/RIP.C, line 421) performs a specific step of the subsystem it belongs to. It calls GetDebugString() and DebugWrite().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/RIP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIP.C#L421) |
| Lines | 421-453 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
WORD far *NextFrame(WORD far *lpFrame) {
```
## Full definition

```c
WORD far *NextFrame(WORD far *lpFrame) {
	WORD w;

	/* Force BP even. */
	w = *lpFrame & 0xFFFE;

	/* Are we at the end of the BP chain? */
	if (w)
	{
		/* BPs should decrease as we move down the chain. */
		if (w <= LOWORD(lpFrame))
			goto BadBP;

		/* Are we above the top of the stack (SS:000A contains pStackTop)? */
		lpFrame = (WORD far *)(((DWORD)lpFrame & 0xFFFF0000L) | 0x0A);

		if (w < *lpFrame++)
			goto BadBP;

		/* Are we below the bottom of the stack (SS:000C contains pStackMin)? */
		if (w > *++lpFrame)
			goto BadBP;

		/* Return the address of the next BP. */
		return((WORD far *)(((DWORD)lpFrame & 0xFFFF0000L) | w));
	}
	else
		return((WORD far *)0L);

BadBP:
	DebugWrite(GetDebugString(DS_INVALIDBPCHAIN), 0);
	return((WORD far *)0L);
}
```
## Description

- **Inferred from the code:** the definition spans lines 421-453 (33 lines) and contains 4 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: GetDebugString (line 451), DebugWrite (line 451).

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `((WORD far *)(((DWORD)lpFrame &amp; 0xFFFF0000L) | w))`, `((WORD far *)0L)`.

### Side effects

- Performs 2 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 4 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 481 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 481

	curCS = 0;
	while (lpFrame = NextFrame(lpFrame))
	{
		/* Get the next BP.  Stop if it is zero. */
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 451 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 451 | call | confirmed |

## Related functions

- [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) — WIN31/CORE/KERNEL/RIP.C
- [GetModName](/functions/win31-core-kernel/getmodname-dee6adea) — WIN31/CORE/KERNEL/RIP.C
- [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) — WIN31/CORE/KERNEL/RIP.C
- [FindSymbol](/functions/win31-core-kernel/findsymbol-dbab150d) — WIN31/CORE/KERNEL/RIP.C
- [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) — WIN31/CORE/KERNEL/RIP.C
- [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) — WIN31/CORE/KERNEL/RIP.C
- [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) — WIN31/CORE/KERNEL/RIP.C
- [htoa](/functions/win31-core-kernel/htoa-330be51d) — WIN31/CORE/KERNEL/RIP.C
- [htoa0](/functions/win31-core-kernel/htoa0-ced38613) — WIN31/CORE/KERNEL/RIP.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
