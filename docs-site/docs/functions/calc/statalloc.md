---
title: "StatAlloc function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 372–387. Defined in WIN31/APPS/CALC/SCISTAT.C lines 372 to 387 in the calc module of WIN31-docs."
keywords: ["StatAlloc", "StatAlloc", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/statalloc"
sidebar_label: "StatAlloc"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "StatAlloc function reference \u00b7 WIN31-docs", "name": "StatAlloc", "description": "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 372\u2013387. Defined in WIN31/APPS/CALC/SCISTAT.C lines 372 to 387 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/statalloc", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "StatAlloc", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/statalloc"}]}, {"@type": "SoftwareSourceCode", "name": "StatAlloc", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L372-L387"}]}`}</script>
</Head>

# `StatAlloc`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 372–387.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L372-L387) |
| Line range | 372–387 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `e12c490e29a5d84d…` |
| Symbol ID | `StatAlloc-7ec413f0` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L253), lines 253–253

## Signature

```c
long NEAR StatAlloc (WORD wType, DWORD dwSize)
```

## Full definition

```c
long NEAR StatAlloc (WORD wType, DWORD dwSize)
    {
    long           lRet=FALSE;

    if (wType==1)
        {
        if ((hMem=GlobalReAlloc(hgMem, dwSize+GMEMCHUNK, 0L)))
            return 0L;
        }
    else
        {
        lRet=SendMessage(hListBox, LB_ADDSTRING, 0, (LONG)(LPSTR)szfpNum);
        return lRet;
        }
    return 1L;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `wType` | Declared in the signature as `WORD wType`. No further role is stated in the source comments. |
| `dwSize` | Declared in the signature as `DWORD dwSize`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `long NEAR`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `szfpNum`, `hgMem`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L253) | 253 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L226) | 226 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L229) | 229 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L241) | 241 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L246) | 246 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 253
void   NEAR SetRadix (WORD);
BOOL   NEAR ShowExponent (short);
long   NEAR StatAlloc (WORD, DWORD);
void   NEAR StatError (void);

```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 226

                dwSize=GlobalSize(hgMem);
                if (StatAlloc (1, dwSize))
                    {
                    GlobalCompact(-1L);
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 229
                    {
                    GlobalCompact(-1L);
                    if (StatAlloc (1, dwSize))
                        {
                        StatError ();
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 241
            hListBox=GetDlgItem(hStatBox, STATLIST);

            lIndex=StatAlloc (2,0L);
            if (lIndex==LB_ERR || lIndex==LB_ERRSPACE)
                {
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 246
                GlobalCompact(-1L);

                lIndex=StatAlloc (2,0L);
                if (lIndex==LB_ERR || lIndex==LB_ERRSPACE)
                    {
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [SetStat](/functions/calc/setstat) (`WIN31/APPS/CALC/SCISTAT.C:55`)
- [StatBoxProc](/functions/calc/statboxproc) (`WIN31/APPS/CALC/SCISTAT.C:95`)
- [StatFunctions](/functions/calc/statfunctions) (`WIN31/APPS/CALC/SCISTAT.C:212`)
- [SetNumDisplay](/functions/calc/setnumdisplay) (`WIN31/APPS/CALC/SCISTAT.C:361`)
- [StatError](/functions/calc/staterror) (`WIN31/APPS/CALC/SCISTAT.C:390`)
