---
title: "GetSymbolString (SWAPPRO)"
description: "GetSymbolString (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 571) retrieves a value. It calls htoa(), strlen() and strcpy()."
keywords:
  - "GetSymbolString"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed"
sidebar_label: "GetSymbolString"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetSymbolString (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 571) retrieves a value. It calls htoa(), strlen() and strcpy().\",\"headline\":\"GetSymbolString (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetSymbolString, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed\",\"name\":\"GetSymbolString\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetSymbolString\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetSymbolString

GetSymbolString (function in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 571) retrieves a value. It calls htoa(), strlen() and strcpy().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L571) |
| Lines | 571-734 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
int GetSymbolString(pchOut, stModule, segno, offset)
```
## Full definition

```c
int GetSymbolString(pchOut, stModule, segno, offset)
BYTE *pchOut;			/* output buffer       */
BYTE stModule[];		/* module name	       */
WORD segno;			/* segment number      */
WORD offset;			/* offset into segment */
{
	int cch;
	register int i;
	register BYTE *pch;
	FILE *pfSym;
	WORD seg_ptr;
	long symPos1, symPos2;
	struct mapdef MAPDEF;
	struct mapend MAPEND;
	struct segdef SEGDEF;
	struct symdef SYMDEF;
	BYTE *htoa();
   register int pathcnt;
   char symfile[65];
   int len;


	pch = stModule;

	cch = *pch++;
	pch = (BYTE *) memcpy(pchOut, pch, cch) + cch;

   if((len = strlen(pchOut)) < 2)
      return (-1);


	pch[0] = '.';
	pch[1] = 'S';
	pch[2] = 'Y';
	pch[3] = 'M';
	pch[4] = 0;

   if (bSymPath)
   {
      for (pathcnt=0; pathcnt <num_paths; pathcnt++)
      {
         strcpy(symfile, path_table[pathcnt]);
         strcat(symfile, "\\");
         strcat(symfile, pchOut);

         if (pfSym = fopen(symfile, "rb"))
            break;
      }
   }
   else
      	pfSym = fopen(pchOut, "rb");


	/* If symbol file not found, insert/append () around name */
	if (pfSym == NULL)
	{
		pch = stModule;
		cch = *pch++;
		pch = (BYTE *) memcpy(pchOut+1, pch, cch) + cch;
		*pchOut = '(';
		*pch++ = ')';
		if (offset != 0xFFFF)
			*pch++ = '\t';
		*pch = 0;
		return(-1);
	}

	fread(&MAPDEF, 1, sizeof(MAPDEF), pfSym);

	*pch++ = '!';
	if (segno == 0xFF)
	{
		*pch++ = 'R';
		*pch++ = 'E';
		*pch++ = 'S';
		*pch++ = 'O';
		*pch++ = 'U';
		*pch++ = 'R';
		*pch++ = 'C';
		*pch++ = 'E';
		*pch = 0;
		fclose(pfSym);
		return(1);
	}

	if (segno >= MAPDEF.seg_cnt)
		goto lbNoSeg;

	seg_ptr = (WORD)MAPDEF.seg_ptr;
	fseek(pfSym, (long)-sizeof(MAPEND), 2);
	fread(&MAPEND, 1, sizeof(MAPEND), pfSym);
	if (MAPEND.ver != 3)
	{

lbNoSeg:
		pch = htoa(pch, segno);
		*pch = 0;
		if (offset != 0xFFFF)
		{
			*pch++ = '\t';
			pch = htoa(pch, offset);
			*pch = 0;
		}
		fclose(pfSym);
		return(-2);
	}
	i = segno+1;
	while (i--)
	{
		if (MAPEND.rel >= 10)
			fseek(pfSym, (long)(seg_ptr * 16), 0);
		else
			fseek(pfSym, (long)seg_ptr, 0);
		fread(&SEGDEF, 1, sizeof(SEGDEF), pfSym);
		seg_ptr = (WORD)SEGDEF.nxt_seg;
	}
	fread(pch, 1, (int)((BYTE)SEGDEF.nam_len), pfSym);

	pch += SEGDEF.nam_len;
	*pch = 0;
	if (offset == 0xFFFF)
	{
		fclose(pfSym);
		return(1);
	}
	*pch++ = '\t';

	i = (WORD)SEGDEF.sym_cnt;
	if (i == 0)
		goto lbNoSym;
	symPos1 = 0;
	while (i--)
	{
		symPos2 = symPos1;
		symPos1 = ftell(pfSym);
		fread(&SYMDEF, 1, sizeof(SYMDEF), pfSym);
		if (i == 0 || (WORD)SYMDEF.sym_val > offset)
		{
			if ((WORD)SYMDEF.sym_val > offset)
			{
				if (symPos2 == 0)
					goto lbNoSym;
				fseek(pfSym, (long)symPos2, 0);
				fread(&SYMDEF, 1, sizeof(SYMDEF), pfSym);
			}
			fread(pch, 1, (int)((BYTE)SYMDEF.nam_len), pfSym);
			pch += SYMDEF.nam_len;
			if ((WORD)SYMDEF.sym_val < offset)
			{
				*pch++ = '+';
				pch = htoa(pch, offset - SYMDEF.sym_val);
			}
			*pch = 0;
			fclose(pfSym);
			return(1);
		}
		fseek(pfSym, (long)((BYTE)SYMDEF.nam_len), 1);
	}
lbNoSym:
	pch = htoa(pch, offset);
	*pch = 0;
	fclose(pfSym);
	return(0);
}
```
## Description

- **Inferred from the code:** the definition spans lines 571-734 (164 lines) and contains 19 branch keywords and 3 loop constructs.
- Calls, with the line numbers where the call appears: htoa (line 587), strlen (line 598), strcpy (line 612), htoa (line 666), htoa (line 671), htoa (line 721), htoa (line 730).
- Reads global state: bSymPath, num_paths.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pchOut` | `BYTE *` | **Inferred:** used 7 times in the body; written through (output parameter); forwarded to strlen(). |
| `stModule` | `BYTE` | **Inferred:** used 3 times in the body. |
| `segno` | `WORD` | **Inferred:** used 5 times in the body; forwarded to htoa(). |
| `offset` | `WORD` | **Inferred:** used 11 times in the body; forwarded to htoa(). |

### Returns

Return statements observed (**Inferred**): `(-1)`, `(1)`, `(-2)`, `(0)`.

### Side effects

- Performs 31 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 19 branch keywords and 3 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 254 | call | confirmed |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 255 | call | confirmed |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 285 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 254
         }

			GetSymbolString(rgch1, stModule, segno, offset);
			GetSymbolString(rgch2, stModule2, segno2, offset2);
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 255

			GetSymbolString(rgch1, stModule, segno, offset);
			GetSymbolString(rgch2, stModule2, segno2, offset2);

			if (rt == 1)
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 285
         }

			GetSymbolString(rgch1, stModule, segno, offset);
			if (rt == 2)
				printf("\nDiscard");
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 587 | call | confirmed |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 598 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 612 | call | confirmed |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 666 | call | confirmed |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 671 | call | confirmed |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 721 | call | confirmed |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 730 | call | confirmed |

## Related functions

- [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C

Back to the [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) module or the [A to Z function index](/index/functions).
