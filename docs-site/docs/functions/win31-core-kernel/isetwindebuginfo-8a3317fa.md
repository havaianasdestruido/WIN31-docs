---
title: "ISetWinDebugInfo (KERNEL)"
description: "ISetWinDebugInfo (function in WIN31/CORE/KERNEL/ERROR.C, line 317) stores a value. It calls SetupAllocBreak(). Signature, definition, callers and call sites…"
keywords:
  - "ISetWinDebugInfo"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/isetwindebuginfo-8a3317fa"
sidebar_label: "ISetWinDebugInfo"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ISetWinDebugInfo (function in WIN31/CORE/KERNEL/ERROR.C, line 317) stores a value. It calls SetupAllocBreak(). Signature, definition, callers and call sites\\u2026\",\"headline\":\"ISetWinDebugInfo (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ISetWinDebugInfo, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isetwindebuginfo-8a3317fa\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isetwindebuginfo-8a3317fa\",\"name\":\"ISetWinDebugInfo\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ISetWinDebugInfo\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ISetWinDebugInfo

ISetWinDebugInfo (function in WIN31/CORE/KERNEL/ERROR.C, line 317) stores a value. It calls SetupAllocBreak().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L317) |
| Lines | 317-348 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | external (WINAPI/_pascal) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
BOOL WINAPI ISetWinDebugInfo(const WINDEBUGINFO FAR* lpwdi)
```
## Full definition

```c
BOOL WINAPI ISetWinDebugInfo(const WINDEBUGINFO FAR* lpwdi)
{
    int i;

    if (lpwdi->flags & WDI_OPTIONS)
        DebugOptions = (UINT)lpwdi->dwOptions;

    if (lpwdi->flags & WDI_FILTER)
        DebugFilter = (UINT)lpwdi->dwFilter;

    if (lpwdi->flags & WDI_ALLOCBREAK)
    {
        allocTask = NULL;
        allocBreak = lpwdi->dwAllocBreak;
        allocCount = 0;     // Always reset count to 0.

        for (i = 0; i < 8; i++)
            allocModName[i] = lpwdi->achAllocModule[i];

        {
            extern HTASK headTDB;
            HTASK htask;

            // Enumerate all current tasks to see if any match
            //
            #define TDB_next    0
            for (htask = headTDB; htask; htask = *((HTASK FAR*)MAKELP(htask, TDB_next)))
                SetupAllocBreak(htask);
        }
    }
    return TRUE;
}
```
## Description

- **Inferred from the code:** the definition spans lines 317-348 (32 lines) and contains 5 branch keywords and 2 loop constructs.
- Calls, with the line numbers where the call appears: SetupAllocBreak (line 344).
- Writes global state: DebugFilter, DebugOptions, allocBreak, allocCount, allocTask.
- Reads global state: allocModName.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `TRUE`.

### Side effects

- Modifies global variables: DebugFilter, DebugOptions, allocBreak, allocCount, allocTask.
- Performs 8 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `TRUE`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** not re-entrant, because it writes shared globals and no critical-section or semaphore call appears in the body.

### Complexity

**Inferred:** 5 branch keywords and 2 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 344 | call | confirmed |

## Related functions

- [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) — WIN31/CORE/KERNEL/ERROR.C
- [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) — WIN31/CORE/KERNEL/ERROR.C
- [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) — WIN31/CORE/KERNEL/ERROR.C
- [IGetWinDebugInfo](/functions/win31-core-kernel/igetwindebuginfo-67a26547) — WIN31/CORE/KERNEL/ERROR.C
- [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) — WIN31/CORE/KERNEL/ERROR.C
- [GetWinDebugInfo](/functions/win31-core-kernel/getwindebuginfo-f7fd128c) — WIN31/CORE/KERNEL/ERROR.C
- [SetWinDebugInfo](/functions/win31-core-kernel/setwindebuginfo-5066e9bd) — WIN31/CORE/KERNEL/ERROR.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
