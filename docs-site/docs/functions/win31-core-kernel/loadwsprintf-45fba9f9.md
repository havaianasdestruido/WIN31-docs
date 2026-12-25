---
title: "LoadWsprintf (KERNEL)"
description: "LoadWsprintf (function in WIN31/CORE/KERNEL/ERROR.C, line 93) loads data into memory. It calls OutputDebugString(). Signature, definition, callers and call…"
keywords:
  - "LoadWsprintf"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/loadwsprintf-45fba9f9"
sidebar_label: "LoadWsprintf"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LoadWsprintf (function in WIN31/CORE/KERNEL/ERROR.C, line 93) loads data into memory. It calls OutputDebugString(). Signature, definition, callers and call\\u2026\",\"headline\":\"LoadWsprintf (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LoadWsprintf, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadwsprintf-45fba9f9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadwsprintf-45fba9f9\",\"name\":\"LoadWsprintf\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LoadWsprintf\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LoadWsprintf

LoadWsprintf (function in WIN31/CORE/KERNEL/ERROR.C, line 93) loads data into memory. It calls OutputDebugString().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L93) |
| Lines | 93-114 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
BOOL _fastcall LoadWsprintf(void)
```
## Full definition

```c
BOOL _fastcall LoadWsprintf(void)
{
    static char CODESEG rgchUSER[] = "USER";

    HANDLE hmod;

    hmod = GetModuleHandle(rgchUSER);

    if (!hmod)
	return FALSE;

    (FARPROC)wsprintf = GetProcAddress(hmod, MAKELP(NULL, ORD_WSPRINTF));
    (FARPROC)wvsprintf = GetProcAddress(hmod, MAKELP(NULL, ORD_WVSPRINTF));

    if (!SELECTOROF(wsprintf))
    {
        static char CODESEG rgch[] = "KERNEL: Can't call wsprintf: USER not initialized\r\n";
        OutputDebugString(rgch);
        return FALSE;
    }
    return TRUE;
}
```
## Description

- **Inferred from the code:** the definition spans lines 93-114 (22 lines) and contains 2 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: OutputDebugString (line 110).

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `FALSE`, `TRUE`.

### Side effects

- Performs 3 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `FALSE`, `TRUE`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 2 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 173 | call | confirmed |
| [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 218 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 173

    if ((lstrlen(pparams->lpszFmt) <= sizeof(rgch) - BUFFERSLOP) &&
            (SELECTOROF(wsprintf) || LoadWsprintf()) && (fPrint || fBreak))
    {
	int hinst = HIWORD(pparams);
```

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 218
        return FALSE;

    if (SELECTOROF(wsprintf) || LoadWsprintf())
    {
	char rgch[128];
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 110 | call | confirmed |

## Related functions

- [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) — WIN31/CORE/KERNEL/ERROR.C
- [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) — WIN31/CORE/KERNEL/ERROR.C
- [IGetWinDebugInfo](/functions/win31-core-kernel/igetwindebuginfo-67a26547) — WIN31/CORE/KERNEL/ERROR.C
- [ISetWinDebugInfo](/functions/win31-core-kernel/isetwindebuginfo-8a3317fa) — WIN31/CORE/KERNEL/ERROR.C
- [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) — WIN31/CORE/KERNEL/ERROR.C
- [GetWinDebugInfo](/functions/win31-core-kernel/getwindebuginfo-f7fd128c) — WIN31/CORE/KERNEL/ERROR.C
- [SetWinDebugInfo](/functions/win31-core-kernel/setwindebuginfo-5066e9bd) — WIN31/CORE/KERNEL/ERROR.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
