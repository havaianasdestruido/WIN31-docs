---
title: "DebugOutput2 (KERNEL)"
description: "DebugOutput2 (function in WIN31/CORE/KERNEL/ERROR.C, line 125) produces diagnostic output. It calls LoadWsprintf(), GetOwnerName(), OutputDebugString() and…"
keywords:
  - "DebugOutput2"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/debugoutput2-1894a50f"
sidebar_label: "DebugOutput2"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DebugOutput2 (function in WIN31/CORE/KERNEL/ERROR.C, line 125) produces diagnostic output. It calls LoadWsprintf(), GetOwnerName(), OutputDebugString() and\\u2026\",\"headline\":\"DebugOutput2 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DebugOutput2, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/debugoutput2-1894a50f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/debugoutput2-1894a50f\",\"name\":\"DebugOutput2\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DebugOutput2\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DebugOutput2

DebugOutput2 (function in WIN31/CORE/KERNEL/ERROR.C, line 125) produces diagnostic output. It calls LoadWsprintf(), GetOwnerName(), OutputDebugString() and FatalExitC().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L125) |
| Lines | 125-195 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
BOOL DebugOutput2(DOPARAMS FAR* pparams)
```
## Full definition

```c
BOOL DebugOutput2(DOPARAMS FAR* pparams)
{
    UINT flags = pparams->flags;
    BOOL fBreak = FALSE;
    BOOL fPrint = TRUE;
    char rgch[80*2 + BUFFERSLOP];    // max 2 lines (don't want to hog too much stack space)
    static char CODESEG szCRLF[] = "\r\n";
    char far *prefix, far *prefix1;

    switch (flags & DBF_SEVMASK)
    {
    case DBF_TRACE:
	// If the flags don't match the debug filter,
	// don't print the trace message.
	// If the trace matches the filter, check for TRACEBREAK.
	//
	prefix = "t ";
	if (!((flags & DBF_FILTERMASK) & DebugFilter))
	    fPrint = FALSE;
	else if (DebugOptions & DBO_TRACEBREAK)
	    fBreak = TRUE;
	break;

    case DBF_WARNING:
	prefix = "wn ";
	if (DebugOptions & DBO_WARNINGBREAK)
	    fBreak = TRUE;
	break;

    case DBF_ERROR:
	prefix = "err ";
	if (!(DebugOptions & DBO_NOERRORBREAK))
	    fBreak = TRUE;
	break;

    case DBF_FATAL:
	prefix = "fatl ";
	if (!(DebugOptions & DBO_NOFATALBREAK))
	    fBreak = TRUE;
	break;
    }

    // If DBO_SILENT is specified, don't print anything.
    //
    if (DebugOptions & DBO_SILENT)
	fPrint = FALSE;

    if ((lstrlen(pparams->lpszFmt) <= sizeof(rgch) - BUFFERSLOP) &&
            (SELECTOROF(wsprintf) || LoadWsprintf()) && (fPrint || fBreak))
    {
	int hinst = HIWORD(pparams);

	for (prefix1 = rgch; *prefix; ) *prefix1++ = *prefix++;
	prefix1 += GetOwnerName(hinst, prefix1, 16);
	*prefix1++ = ' ';
	wvsprintf(prefix1, pparams->lpszFmt, (void FAR*)pparams->args);
	OutputDebugString(rgch);
	OutputDebugString(szCRLF);
    }

    if (fBreak)
    {
        // If we are supposed to break with an int 3, then return TRUE.
        //
        if (DebugOptions & DBO_INT3BREAK)
            return TRUE;

        return FatalExitC(flags);
    }
    return FALSE;
}
```
## Description

- **Inferred from the code:** the definition spans lines 125-195 (71 lines) and contains 15 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: LoadWsprintf (line 173), GetOwnerName (line 178), OutputDebugString (line 181), OutputDebugString (line 182), FatalExitC (line 192).
- Reads global state: DebugFilter, DebugOptions.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `TRUE`, `FatalExitC(flags)`, `FALSE`.

### Side effects

- Performs 16 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `TRUE`, `FALSE`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 15 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 76 | import | confirmed |
| [DebugOutput](/functions/win31-core-kernel/debugoutput-f53d59ff) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 997 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 76
externFP FatalExitC
externFP KOutDebugStr
externNP DebugOutput2
externNP LogParamError2
else
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 997
        push    ss
        push    ax
        call    DebugOutput2

        UnsetKernelDS
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 173 | call | confirmed |
| [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 178 | call | confirmed |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 181 | call | confirmed |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 182 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 192 | call | confirmed |

## Related functions

- [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) — WIN31/CORE/KERNEL/ERROR.C
- [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) — WIN31/CORE/KERNEL/ERROR.C
- [IGetWinDebugInfo](/functions/win31-core-kernel/igetwindebuginfo-67a26547) — WIN31/CORE/KERNEL/ERROR.C
- [ISetWinDebugInfo](/functions/win31-core-kernel/isetwindebuginfo-8a3317fa) — WIN31/CORE/KERNEL/ERROR.C
- [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) — WIN31/CORE/KERNEL/ERROR.C
- [GetWinDebugInfo](/functions/win31-core-kernel/getwindebuginfo-f7fd128c) — WIN31/CORE/KERNEL/ERROR.C
- [SetWinDebugInfo](/functions/win31-core-kernel/setwindebuginfo-5066e9bd) — WIN31/CORE/KERNEL/ERROR.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
