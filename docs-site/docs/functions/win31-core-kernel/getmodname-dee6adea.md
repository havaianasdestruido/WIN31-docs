---
title: "GetModName (KERNEL)"
description: "GetModName (function in WIN31/CORE/KERNEL/RIP.C, line 217) retrieves a value. Signature, definition, callers and call sites for GetModName in the documented…"
keywords:
  - "GetModName"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/getmodname-dee6adea"
sidebar_label: "GetModName"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetModName (function in WIN31/CORE/KERNEL/RIP.C, line 217) retrieves a value. Signature, definition, callers and call sites for GetModName in the documented\\u2026\",\"headline\":\"GetModName (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetModName, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getmodname-dee6adea\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getmodname-dee6adea\",\"name\":\"GetModName\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetModName\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetModName

GetModName (function in WIN31/CORE/KERNEL/RIP.C, line 217) retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/RIP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIP.C#L217) |
| Lines | 217-233 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | internal (static) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
static char far *GetModName(char far *exeName) {
```
## Full definition

```c
static char far *GetModName(char far *exeName) {
	int delim, dot, len, i;
	delim = 0;
	dot = 0;
	for (i=0; i<80 && exeName[i]; i++) {
		if (exeName[i] == '.')
			dot = i;
		if (exeName[i] == ':' || exeName[i] == '\\')
			delim = i+1;
	}
	if (!dot) dot = i;
	len = dot - delim;
	for (i=0; i<len; i++)
		exeName[i] = exeName[i+delim];
	exeName[len] = 0;
	return exeName+len;
} /* GetModName */
```
## Description

- **Inferred from the code:** the definition spans lines 217-233 (17 lines) and contains 5 branch keywords and 2 loop constructs.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `exeName+len`.

### Side effects

- Performs 8 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 5 branch keywords and 2 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 313 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 313
					/* Put Module on line:  USER(0033)XXXX:XXXX */
					GetSymFileName(hExe, lpRipInfo->symName);
					lpRipInfo->pSymName = GetModName(lpRipInfo->symName);
					*lpRipInfo->pSymName++ = '(';
                                        lpRipInfo->pSymName = htoa0(lpRipInfo->pSymName, i+1);
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) — WIN31/CORE/KERNEL/RIP.C
- [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) — WIN31/CORE/KERNEL/RIP.C
- [FindSymbol](/functions/win31-core-kernel/findsymbol-dbab150d) — WIN31/CORE/KERNEL/RIP.C
- [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) — WIN31/CORE/KERNEL/RIP.C
- [NextFrame](/functions/win31-core-kernel/nextframe-1f68ce11) — WIN31/CORE/KERNEL/RIP.C
- [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) — WIN31/CORE/KERNEL/RIP.C
- [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) — WIN31/CORE/KERNEL/RIP.C
- [htoa](/functions/win31-core-kernel/htoa-330be51d) — WIN31/CORE/KERNEL/RIP.C
- [htoa0](/functions/win31-core-kernel/htoa0-ced38613) — WIN31/CORE/KERNEL/RIP.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
