---
title: "SetupAllocBreak (KERNEL)"
description: "SetupAllocBreak (function in WIN31/CORE/KERNEL/ERROR.C, line 350) stores a value. It calls GetTaskModNamePtr(). Signature, definition, callers and call sites…"
keywords:
  - "SetupAllocBreak"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/setupallocbreak-d5836b50"
sidebar_label: "SetupAllocBreak"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetupAllocBreak (function in WIN31/CORE/KERNEL/ERROR.C, line 350) stores a value. It calls GetTaskModNamePtr(). Signature, definition, callers and call sites\\u2026\",\"headline\":\"SetupAllocBreak (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetupAllocBreak, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setupallocbreak-d5836b50\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setupallocbreak-d5836b50\",\"name\":\"SetupAllocBreak\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetupAllocBreak\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetupAllocBreak

SetupAllocBreak (function in WIN31/CORE/KERNEL/ERROR.C, line 350) stores a value. It calls GetTaskModNamePtr().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L350) |
| Lines | 350-391 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
void FAR _loadds SetupAllocBreak(HTASK htask)
```
## Full definition

```c
void FAR _loadds SetupAllocBreak(HTASK htask)
{
    int i;
    char far* pchAlloc;
    char far* pchTask;

    // If alloc break task already set up, exit.
    //
    if (allocTask)
        return;

    // If no alloc break in effect, nothing to do.
    //
    if (allocModName[0] == 0)
        return;

    pchAlloc = allocModName;
    pchTask = GetTaskModNamePtr(htask);

    for (i = 8; --i != 0; pchAlloc++, pchTask++)
    {
        char ch1 = *pchAlloc;
        char ch2 = *pchTask;

        if (ch1 >= 'a' && ch1 <= 'z')
            ch1 -= ('a' - 'A');

        if (ch2 >= 'a' && ch2 <= 'z')
            ch2 -= ('a' - 'A');

        if (ch1 != ch2)
            return;

        if (ch1 == 0 || ch2 == 0)
            break;
    }

    // Set the alloc break task, and init the count to 0.
    //
    allocTask = htask;
    allocCount = 0;
}
```
## Description

- **Inferred from the code:** the definition spans lines 350-391 (42 lines) and contains 7 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: GetTaskModNamePtr (line 367).
- Writes global state: allocCount, allocTask.
- Reads global state: allocModName.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

The declaration returns `void`; no value is returned.

### Side effects

- Modifies global variables: allocCount, allocTask.
- Performs 9 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** not re-entrant, because it writes shared globals and no critical-section or semaphore call appears in the body.

### Complexity

**Inferred:** 7 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ISetWinDebugInfo](/functions/win31-core-kernel/isetwindebuginfo-8a3317fa) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 344 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 344
            #define TDB_next    0
            for (htask = headTDB; htask; htask = *((HTASK FAR*)MAKELP(htask, TDB_next)))
                SetupAllocBreak(htask);
        }
    }
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetTaskModNamePtr](/functions/win31-core-kernel/gettaskmodnameptr-282c08a0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 367 | call | confirmed |

## Related functions

- [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) — WIN31/CORE/KERNEL/ERROR.C
- [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) — WIN31/CORE/KERNEL/ERROR.C
- [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) — WIN31/CORE/KERNEL/ERROR.C
- [IGetWinDebugInfo](/functions/win31-core-kernel/igetwindebuginfo-67a26547) — WIN31/CORE/KERNEL/ERROR.C
- [ISetWinDebugInfo](/functions/win31-core-kernel/isetwindebuginfo-8a3317fa) — WIN31/CORE/KERNEL/ERROR.C
- [GetWinDebugInfo](/functions/win31-core-kernel/getwindebuginfo-f7fd128c) — WIN31/CORE/KERNEL/ERROR.C
- [SetWinDebugInfo](/functions/win31-core-kernel/setwindebuginfo-5066e9bd) — WIN31/CORE/KERNEL/ERROR.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
