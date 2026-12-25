---
title: "FModuleMatch (SWAPPRO)"
description: "FModuleMatch (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 471) performs a specific step of the subsystem it belongs to. It calls strcmpi()."
keywords:
  - "FModuleMatch"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel-swappro/fmodulematch-755fdca3"
sidebar_label: "FModuleMatch"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FModuleMatch (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 471) performs a specific step of the subsystem it belongs to. It calls strcmpi().\",\"headline\":\"FModuleMatch (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FModuleMatch, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/fmodulematch-755fdca3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/fmodulematch-755fdca3\",\"name\":\"FModuleMatch\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FModuleMatch\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FModuleMatch

FModuleMatch (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 471) performs a specific step of the subsystem it belongs to. It calls strcmpi().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L471) |
| Lines | 471-493 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
BOOL FModuleMatch(stModule, segno)
```
## Full definition

```c
BOOL FModuleMatch(stModule, segno)
register BYTE stModule[];
BYTE segno;
{
	register int i;
	PMODSEG pms;


	if (nNumArgs < 2)
		return TRUE;

	stModule[stModule[0]+1] = '\0';

	for (i = 0; i < num_mods; i++)
	{
		pms = (PMODSEG) ModSegTab[i];

		if (strcmpi(stModule+1, pms->szModule) == 0 &&
			(pms->segno == -1 || pms->segno == segno))
				return(TRUE);
	}
	return(FALSE);
}
```
## Description

- **Inferred from the code:** the definition spans lines 471-493 (23 lines) and contains 3 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: strcmpi (line 488).
- Reads global state: nNumArgs, num_mods.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `stModule` | `register BYTE` | **Inferred:** used 4 times in the body; forwarded to strcmpi(). |
| `segno` | `BYTE` | **Inferred:** used 4 times in the body. |

### Returns

Return statements observed (**Inferred**): `TRUE`, `(TRUE)`, `(FALSE)`.

### Side effects

- Performs 2 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `TRUE`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 3 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 249 | call | confirmed |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 250 | call | confirmed |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 280 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 249
         {

   			if (!FModuleMatch(stModule, segno) &&
	   			!FModuleMatch(stModule2, segno2))
		   			break;
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 250

   			if (!FModuleMatch(stModule, segno) &&
	   			!FModuleMatch(stModule2, segno2))
		   			break;
         }
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 280
         {

   			if (!FModuleMatch(stModule, segno))
	   			break;
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [strcmpi](/functions/win31-core-kernel/strcmpi-db9baa93) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 488 | call | confirmed |

## Related functions

- [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C

Back to the [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) module or the [A to Z function index](/index/functions).
