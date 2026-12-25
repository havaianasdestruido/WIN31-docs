---
title: "GetSegNum (SWAPPRO)"
description: "GetSegNum (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 496) retrieves a value. It calls strcpy() and strcmpi(). Signature, definition, callers and call…"
keywords:
  - "GetSegNum"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel-swappro/getsegnum-8bc91b48"
sidebar_label: "GetSegNum"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetSegNum (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 496) retrieves a value. It calls strcpy() and strcmpi(). Signature, definition, callers and call\\u2026\",\"headline\":\"GetSegNum (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetSegNum, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/getsegnum-8bc91b48\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/getsegnum-8bc91b48\",\"name\":\"GetSegNum\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetSegNum\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetSegNum

GetSegNum (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 496) retrieves a value. It calls strcpy() and strcmpi().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L496) |
| Lines | 496-568 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
int GetSegNum(szModule, szSegment)
```
## Full definition

```c
int GetSegNum(szModule, szSegment)
char *szModule;
char *szSegment;
{
/* Gets the number of the named segment in the named module, if it exists.
   This is a "stripped" version of GetSymbolString. */

	char buf[50];
	FILE *pfSym;
	struct mapdef MAPDEF;
	struct mapend MAPEND;
	struct segdef SEGDEF;
	WORD seg_ptr, fstseg_ptr;
	int i;
   register int pathcnt;
   char symfile[65];


	strcpy(symfile, szModule);
	strcat(symfile, ".SYM");


   if (bSymPath)
   {
      /* Loop through all symbol file paths until file is found */

      for (pathcnt=0; pathcnt <num_paths; pathcnt++)
      {
         strcpy(buf, path_table[pathcnt]);
         strcat(buf, "\\");
         strcat(buf, symfile);

         if (pfSym = fopen(buf, "rb"))
            break;
      }
   }
   else
      pfSym = fopen(symfile, "rb");

	if (!pfSym)
		return -1;

	fread(&MAPDEF, 1, sizeof(MAPDEF), pfSym);
	fstseg_ptr = seg_ptr = (WORD)MAPDEF.seg_ptr;
	fseek(pfSym, (long)-sizeof(MAPEND), 2);
	fread(&MAPEND, 1, sizeof(MAPEND), pfSym);
	if (MAPEND.ver != 3)
	{
		fclose(pfSym);
		return -1;
	}
	i = 0;
	do
	{
		if (MAPEND.rel >= 10)
			fseek(pfSym, (long)(seg_ptr * 16), 0);
		else
			fseek(pfSym, (long)seg_ptr, 0);
		fread(&SEGDEF, 1, sizeof(SEGDEF), pfSym);
		seg_ptr = (WORD)SEGDEF.nxt_seg;
		fread(buf, 1, SEGDEF.nam_len, pfSym);
		buf[SEGDEF.nam_len] = '\0';
		if (strcmpi(buf, szSegment) == 0)
		{
			fclose(pfSym);
			return i;
		}
		i++;
	}
	while (seg_ptr && seg_ptr != fstseg_ptr);
	fclose(pfSym);
	return -2;
}
```
## Description

- **Inferred from the code:** the definition spans lines 496-568 (73 lines) and contains 9 branch keywords and 3 loop constructs.
- Calls, with the line numbers where the call appears: strcpy (line 514), strcpy (line 524), strcmpi (line 558).
- Reads global state: bSymPath, num_paths.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `szModule` | `char *` | **Inferred:** used 2 times in the body; forwarded to strcpy(). |
| `szSegment` | `char *` | **Inferred:** used 2 times in the body; forwarded to strcmpi(). |

### Returns

Return statements observed (**Inferred**): `-1`, `i`, `-2`.

### Side effects

- Performs 7 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `-1`, `-2`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 9 branch keywords and 3 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 441 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 441
         	   	else
                  {
         		   	pms->segno = GetSegNum(pms->szModule,
                                          module_table[j]+nArgSep+1);
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 514 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 524 | call | confirmed |
| [strcmpi](/functions/win31-core-kernel/strcmpi-db9baa93) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 558 | call | confirmed |

## Related functions

- [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C

Back to the [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) module or the [A to Z function index](/index/functions).
