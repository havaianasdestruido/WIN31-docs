---
title: "LogParamError2 (KERNEL)"
description: "LogParamError2 (function in WIN31/CORE/KERNEL/ERROR.C, line 197) performs a specific step of the subsystem it belongs to. It calls LoadWsprintf()…"
keywords:
  - "LogParamError2"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/logparamerror2-4e6a495f"
sidebar_label: "LogParamError2"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LogParamError2 (function in WIN31/CORE/KERNEL/ERROR.C, line 197) performs a specific step of the subsystem it belongs to. It calls LoadWsprintf()\\u2026\",\"headline\":\"LogParamError2 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LogParamError2, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/logparamerror2-4e6a495f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/logparamerror2-4e6a495f\",\"name\":\"LogParamError2\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LogParamError2\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LogParamError2

LogParamError2 (function in WIN31/CORE/KERNEL/ERROR.C, line 197) performs a specific step of the subsystem it belongs to. It calls LoadWsprintf(), GetProcName(), GetOwnerName() and FarGetOwner().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L197) |
| Lines | 197-285 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
BOOL LogParamError2(WORD err, FARPROC lpfn, VOID FAR* param, WORD caller)
```
## Full definition

```c
BOOL LogParamError2(WORD err, FARPROC lpfn, VOID FAR* param, WORD caller)
{
    BOOL fBreak;

    fBreak = FALSE;
    if (err & ERR_WARNING)
    {
	if (DebugOptions & DBO_WARNINGBREAK)
	    fBreak = TRUE;
    }
    else
    {
	if (!(DebugOptions & DBO_NOERRORBREAK))
	    fBreak = TRUE;
    }

    // If we're not breaking and SILENT is specified, just return.
    //
    if (!fBreak && (DebugOptions & DBO_SILENT))
        return FALSE;

    if (SELECTOROF(wsprintf) || LoadWsprintf())
    {
	char rgch[128];
	char rgchProcName[50], far *rpn;
	char* pszType;          // compiler bug: see above
	char CODESEG* pszFmt;
	int i, hinst;
	WORD errT;
	void FAR GetProcName(FARPROC lpfn, LPSTR lpch, int cch);
	char far *prefix1;

	GetProcName(lpfn, rgchProcName, sizeof(rgchProcName));
	  /* if we got a real proc name, then copy just the proc name */
	for (rpn = rgchProcName; *rpn && (*rpn != '(') && (*rpn != ':'); rpn++)
	  ;
	if (*rpn == ':') {
	  lstrcpy(rgchProcName, rpn+1);
	}

	pszFmt  = szX32;
	pszType = szParam;
	errT = (err & ~ERR_WARNING);
	for (i = 0; i < (sizeof(typemap) / sizeof(struct TYPEMAP)); i++)
	{
	    if (typemap[i].err == errT)
	    {
		pszFmt = typemap[i].szFmt;
		pszType = typemap[i].szType;
		break;
	    }
	}
        if (err & ERR_WARNING) {
	  lstrcpy(rgch, "wn ");
	  prefix1 = rgch+3;
	} else {
	  lstrcpy(rgch, "err ");
	  prefix1 = rgch+4;
	}
	hinst = HIWORD(prefix1);
	prefix1 += GetOwnerName(hinst, prefix1, 16);
	if (FarGetOwner(hinst) != FarGetOwner(caller)) {
	    *prefix1++ = '-';
	    *prefix1++ = '>';
	    prefix1 += GetOwnerName(caller, prefix1, 16);
	}
	*prefix1++ = ' ';

	if (pszFmt == szLP)
	    wsprintf(prefix1, pszFmt, (LPSTR)rgchProcName, (LPSTR)pszType, SELECTOROF(param), OFFSETOF(param));
	else if (pszFmt == szD32 || pszFmt == szX32)
	    wsprintf(prefix1, pszFmt, (LPSTR)rgchProcName, (LPSTR)pszType, (DWORD)param);
	else
	    wsprintf(prefix1, pszFmt, (LPSTR)rgchProcName, (LPSTR)pszType, (WORD)(DWORD)param);

	OutputDebugString(rgch);
    }

    if (fBreak)
    {
        // If we are supposed to break with an int 3, then return TRUE.
        //
        if (DebugOptions & DBO_INT3BREAK)
            return TRUE;

        return FatalExitC(err);
    }
    return FALSE;
}
```
## Description

- **Inferred from the code:** the definition spans lines 197-285 (89 lines) and contains 15 branch keywords and 2 loop constructs.
- Calls, with the line numbers where the call appears: LoadWsprintf (line 218), GetProcName (line 226), GetProcName (line 229), GetOwnerName (line 257), FarGetOwner (line 258), GetOwnerName (line 261).
- Reads global state: DebugOptions, szD32, szLP, szParam, szX32.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `FALSE`, `TRUE`, `FatalExitC(err)`.

### Side effects

- Performs 15 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `FALSE`, `TRUE`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 15 branch keywords and 2 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 77 | import | confirmed |
| [LogParamError](/functions/win31-core-kernel/logparamerror-df7f7888) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 1052 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 77
externFP KOutDebugStr
externNP DebugOutput2
externNP LogParamError2
else
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 1052
;	mov	bx, ss:[bx+0]
	mov	bx, ss:[bx+4]
	cCall   LogParamError2,<err, lpfn, param, bx>
	UnsetKernelDS
	pop     ds
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 218 | call | confirmed |
| [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 226 | call | confirmed |
| [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 229 | call | confirmed |
| [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 257 | call | confirmed |
| [FarGetOwner](/functions/win31-core-kernel/fargetowner-28eecdd1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 258 | call | confirmed |
| [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 261 | call | confirmed |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 272 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 282 | call | confirmed |

## Related functions

- [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) — WIN31/CORE/KERNEL/ERROR.C
- [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) — WIN31/CORE/KERNEL/ERROR.C
- [IGetWinDebugInfo](/functions/win31-core-kernel/igetwindebuginfo-67a26547) — WIN31/CORE/KERNEL/ERROR.C
- [ISetWinDebugInfo](/functions/win31-core-kernel/isetwindebuginfo-8a3317fa) — WIN31/CORE/KERNEL/ERROR.C
- [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) — WIN31/CORE/KERNEL/ERROR.C
- [GetWinDebugInfo](/functions/win31-core-kernel/getwindebuginfo-f7fd128c) — WIN31/CORE/KERNEL/ERROR.C
- [SetWinDebugInfo](/functions/win31-core-kernel/setwindebuginfo-5066e9bd) — WIN31/CORE/KERNEL/ERROR.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
