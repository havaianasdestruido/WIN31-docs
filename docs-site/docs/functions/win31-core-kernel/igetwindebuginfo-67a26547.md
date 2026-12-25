---
title: "IGetWinDebugInfo (KERNEL)"
description: "IGetWinDebugInfo (function in WIN31/CORE/KERNEL/ERROR.C, line 295) retrieves a value. Signature, definition, callers and call sites for IGetWinDebugInfo in…"
keywords:
  - "IGetWinDebugInfo"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/igetwindebuginfo-67a26547"
sidebar_label: "IGetWinDebugInfo"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGetWinDebugInfo (function in WIN31/CORE/KERNEL/ERROR.C, line 295) retrieves a value. Signature, definition, callers and call sites for IGetWinDebugInfo in\\u2026\",\"headline\":\"IGetWinDebugInfo (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGetWinDebugInfo, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetwindebuginfo-67a26547\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetwindebuginfo-67a26547\",\"name\":\"IGetWinDebugInfo\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGetWinDebugInfo\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGetWinDebugInfo

IGetWinDebugInfo (function in WIN31/CORE/KERNEL/ERROR.C, line 295) retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L295) |
| Lines | 295-315 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | external (WINAPI/_pascal) |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
BOOL WINAPI IGetWinDebugInfo(WINDEBUGINFO FAR* lpwdi, UINT flags)
```
## Full definition

```c
BOOL WINAPI IGetWinDebugInfo(WINDEBUGINFO FAR* lpwdi, UINT flags)
{
    int i;

    lpwdi->flags = flags;

    if (flags & WDI_OPTIONS)
        lpwdi->dwOptions = DebugOptions;

    if (flags & WDI_FILTER)
        lpwdi->dwFilter = DebugFilter;

    if (flags & WDI_ALLOCBREAK)
    {
        lpwdi->dwAllocBreak = allocBreak;
        lpwdi->dwAllocCount = allocCount;
        for (i = 0; i < 8; i++)
            lpwdi->achAllocModule[i] = allocModName[i];
    }
    return TRUE;
}
```
## Description

- **Inferred from the code:** the definition spans lines 295-315 (21 lines) and contains 4 branch keywords and 1 loop constructs.
- Reads global state: DebugFilter, DebugOptions, allocBreak, allocCount, allocModName.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `TRUE`.

### Side effects

- Performs 6 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `TRUE`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 4 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) — WIN31/CORE/KERNEL/ERROR.C
- [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) — WIN31/CORE/KERNEL/ERROR.C
- [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) — WIN31/CORE/KERNEL/ERROR.C
- [ISetWinDebugInfo](/functions/win31-core-kernel/isetwindebuginfo-8a3317fa) — WIN31/CORE/KERNEL/ERROR.C
- [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) — WIN31/CORE/KERNEL/ERROR.C
- [GetWinDebugInfo](/functions/win31-core-kernel/getwindebuginfo-f7fd128c) — WIN31/CORE/KERNEL/ERROR.C
- [SetWinDebugInfo](/functions/win31-core-kernel/setwindebuginfo-5066e9bd) — WIN31/CORE/KERNEL/ERROR.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
