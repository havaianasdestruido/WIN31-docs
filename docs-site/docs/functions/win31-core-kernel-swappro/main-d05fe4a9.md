---
title: "main (SWAPPRO)"
description: "main (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 158) performs a specific step of the subsystem it belongs to. It calls ProcessArguments()…"
keywords:
  - "main"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel-swappro/main-d05fe4a9"
sidebar_label: "main"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"main (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 158) performs a specific step of the subsystem it belongs to. It calls ProcessArguments()\\u2026\",\"headline\":\"main (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"main, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/main-d05fe4a9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/main-d05fe4a9\",\"name\":\"main\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"main\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# main

main (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 158) performs a specific step of the subsystem it belongs to. It calls ProcessArguments(), FModuleMatch() and GetSymbolString().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L158) |
| Lines | 158-294 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | heuristic |

## Signature

```c
main(argc, argv)
```
## Full definition

```c
main(argc, argv)
int argc;
char *argv[];
{
	register FILE *pfIn;
	BYTE rgch1[256];
	BYTE rgch2[256];
	register BYTE stModule[32], stModule2[32];
	BYTE rt;
	BYTE cch;
	WORD t;
	WORD segno = 0, segno2 = 0;
	WORD offset, offset2;
	BOOL fFirst = TRUE;
	long time, timePrev, timeBase;
	char *filepath;


   /* sign on */

   printf("Microsoft (R) Swap File Analyzer  Version 3.00\n");
   printf("Copyright (C) Microsoft Corp 1990.  All rights reserved.\n\n");

	filepath = ProcessArguments(argc, argv);
	if (filepath == NULL)
		filepath = "swappro.dat";

	pfIn = fopen(filepath,"rb");
	if (pfIn == NULL)
	{
		printf("\nFile %s not found.\n",filepath);
		exit(2);
	}

	printf("\nType\tTime\tSegment\tOffset\tSegment\tOffset");
	printf("\n----\t----\t-------\t------\t-------\t------");

	while(!feof(pfIn))
	{
		fread(&rt, 1, 1, pfIn); 	/* Get the record type */

		timePrev = time;
		fread(&t, 2, 1, pfIn);		/* Get the time */
		time = t;
		if (fFirst)
		{
			timePrev = 0;
			timeBase = time;
			fFirst = FALSE;
		}
		time -= timeBase;
		if (time < timePrev)
		{
			time += 65536;
			timeBase -= 65536;
		}

		switch (rt)
		{
		default:
			printf("\n **** Invalid swap record ****");
			break;

		case 0:			/* Call */
		case 1:			/* Swap */
			fread(stModule, 1, 1, pfIn);
			fread(stModule+1, 1, stModule[0], pfIn);
			fread(&segno, 1, 1, pfIn);
			if (segno != 0xFF)
				fread(&offset, 2, 1, pfIn);

			else	/* We have a RESOURCE, so we don't fread */
				offset = 0xFFFF;

			fread(stModule2, 1, 1, pfIn);
				/* Check if this module name is the same as
				   stModule */
			if (stModule2[0])
				fread(stModule2+1, 1, stModule2[0], pfIn);
			else
				memcpy(stModule2, stModule, 1 + stModule[0]);

			/* read segment and offset */
			fread(&segno2, 1, 1, pfIn);
			fread(&offset2, 2, 1, pfIn);
			if (segno2 == 0xFF)
				offset2 = 0xFFFF;

         if (bModule)
         {

   			if (!FModuleMatch(stModule, segno) &&
	   			!FModuleMatch(stModule2, segno2))
		   			break;
         }

			GetSymbolString(rgch1, stModule, segno, offset);
			GetSymbolString(rgch2, stModule2, segno2, offset2);

			if (rt == 1)
				printf("\nSwap");
			else
				printf("\nCall");
			printf("\t%ld\t%s\t%s",time, rgch1, rgch2);
			break;

		case 2:			/* Discard */
		case 3:			/* Return */
			fread(stModule, 1, 1, pfIn);
			fread(stModule+1, 1, stModule[0], pfIn);
			fread(&segno, 1, 1, pfIn);
			if (rt == 2 || segno == 0xFF)
				offset = 0xFFFF;
			else
					/* Only read offset if not a DISCARD
					   record or a resource */
				fread(&offset, 2, 1, pfIn);


         if (bModule)
         {

   			if (!FModuleMatch(stModule, segno))
	   			break;

         }

			GetSymbolString(rgch1, stModule, segno, offset);
			if (rt == 2)
				printf("\nDiscard");
			else
				printf("\nReturn");
			printf("\t%ld\t%s",time,rgch1);
			break;
		}
	}
}
```
## Description

- **Inferred from the code:** the definition spans lines 158-294 (137 lines) and contains 20 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: ProcessArguments (line 181), FModuleMatch (line 249), FModuleMatch (line 250), GetSymbolString (line 254), GetSymbolString (line 255), FModuleMatch (line 280), GetSymbolString (line 285).
- Reads global state: bModule.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `argc` | `int` | **Inferred:** used 2 times in the body; forwarded to ProcessArguments(). |
| `argv` | `char *` | **Inferred:** used 2 times in the body; forwarded to ProcessArguments(). |

### Returns

No `return` statement carrying a value was found in the definition (**Inferred:** the function falls through, or the exit paths use assembly that this pass does not evaluate).

### Side effects

- Performs 17 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 20 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 181 | call | confirmed |
| [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 249 | call | confirmed |
| [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 250 | call | confirmed |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 254 | call | confirmed |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 255 | call | confirmed |
| [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 280 | call | confirmed |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 285 | call | confirmed |

## Related functions

- [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C

Back to the [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) module or the [A to Z function index](/index/functions).
