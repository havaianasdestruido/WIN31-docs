---
title: "FindSymbol (KERNEL)"
description: "FindSymbol (function in WIN31/CORE/KERNEL/RIP.C, line 342) searches for an entry. It calls htoa0() and htoa(). Signature, definition, callers and call sites…"
keywords:
  - "FindSymbol"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/findsymbol-dbab150d"
sidebar_label: "FindSymbol"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FindSymbol (function in WIN31/CORE/KERNEL/RIP.C, line 342) searches for an entry. It calls htoa0() and htoa(). Signature, definition, callers and call sites\\u2026\",\"headline\":\"FindSymbol (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FindSymbol, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findsymbol-dbab150d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findsymbol-dbab150d\",\"name\":\"FindSymbol\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FindSymbol\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FindSymbol

FindSymbol (function in WIN31/CORE/KERNEL/RIP.C, line 342) searches for an entry. It calls htoa0() and htoa().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/RIP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIP.C#L342) |
| Lines | 342-379 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
int FindSymbol(LPRIPINFO lpRipInfo, LPSEGDEF lpSegDef, WORD offset) {
```
## Full definition

```c
int FindSymbol(LPRIPINFO lpRipInfo, LPSEGDEF lpSegDef, WORD offset) {
	WORD		i;
	DWORD	symPos, curPos;
	LPSTR 	s;
	SYMDEF	SymDef;

	if (lpRipInfo->symFH != -1)
	{
		curPos = symPos = (DWORD)_llseek(lpRipInfo->symFH, (long)lpRipInfo->symFPos, 0);
		i = (WORD)lpSegDef->sym_cnt;
		while (i--)
		{
			_lread(lpRipInfo->symFH, (LPSTR)&SymDef, sizeof(SYMDEF));
			if ((WORD)SymDef.sym_val > offset)
			    break;

			symPos = curPos;

			curPos = _llseek(lpRipInfo->symFH, (long)SymDef.nam_len, 1);
		}
		_llseek(lpRipInfo->symFH, (long)symPos, 0);
		_lread(lpRipInfo->symFH, (LPSTR)&SymDef, sizeof(SYMDEF));
		s = lpRipInfo->pSymName;
		_lread(lpRipInfo->symFH, s, (int)((BYTE)SymDef.nam_len));
		s += SymDef.nam_len;
		if ((WORD)SymDef.sym_val < offset)
		{
			*s++ = '+';
                        s = htoa0(s, offset - SymDef.sym_val);
		}
		*s = 0;
		return(TRUE);
	}

        s = htoa(lpRipInfo->pSymName, offset);
	*s = 0;
	return(FALSE);
}
```
## Description

- **Inferred from the code:** the definition spans lines 342-379 (38 lines) and contains 4 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: htoa0 (line 370), htoa (line 376).

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `(TRUE)`, `(FALSE)`.

### Side effects

- Performs 11 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 4 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 395 | call | confirmed |
| [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 506 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 395

      FindSegSyms((LPRIPINFO)&RipInfo, (LPSEGDEF)&SegDef, HIWORD(lpfn));
      FindSymbol((LPRIPINFO)&RipInfo, (LPSEGDEF)&SegDef, LOWORD(lpfn));

      if (RipInfo.symFH != -1) {
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 506
			wCurRetOffset -= 3;

		FindSymbol((LPRIPINFO)&RipInfo, (LPSEGDEF)&SegDef, wCurRetOffset);

		DebugWrite((LPSTR)RipInfo.symName, 0);
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [htoa0](/functions/win31-core-kernel/htoa0-ced38613) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 370 | call | confirmed |
| [htoa](/functions/win31-core-kernel/htoa-330be51d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 376 | call | confirmed |

## Related functions

- [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) — WIN31/CORE/KERNEL/RIP.C
- [GetModName](/functions/win31-core-kernel/getmodname-dee6adea) — WIN31/CORE/KERNEL/RIP.C
- [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) — WIN31/CORE/KERNEL/RIP.C
- [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) — WIN31/CORE/KERNEL/RIP.C
- [NextFrame](/functions/win31-core-kernel/nextframe-1f68ce11) — WIN31/CORE/KERNEL/RIP.C
- [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) — WIN31/CORE/KERNEL/RIP.C
- [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) — WIN31/CORE/KERNEL/RIP.C
- [htoa](/functions/win31-core-kernel/htoa-330be51d) — WIN31/CORE/KERNEL/RIP.C
- [htoa0](/functions/win31-core-kernel/htoa0-ced38613) — WIN31/CORE/KERNEL/RIP.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
