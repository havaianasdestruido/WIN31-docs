---
title: "StatError function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 390–401. Defined in WIN31/APPS/CALC/SCISTAT.C lines 390 to 401 in the calc module of WIN31-docs."
keywords: ["StatError", "StatError", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/staterror"
sidebar_label: "StatError"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "StatError function reference \u00b7 WIN31-docs", "name": "StatError", "description": "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 390\u2013401. Defined in WIN31/APPS/CALC/SCISTAT.C lines 390 to 401 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/staterror", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "StatError", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/staterror"}]}, {"@type": "SoftwareSourceCode", "name": "StatError", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L390-L401"}]}`}</script>
</Head>

# `StatError`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 390–401.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L390-L401) |
| Line range | 390–401 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2bae0d46225d5761…` |
| Symbol ID | `StatError-78fa6adf` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L254), lines 254–254

## Signature

```c
void NEAR StatError (void)
```

## Full definition

```c
void NEAR StatError (void)
    {
    char    szFoo[50];  /* This comes locally. Gets the Stat Box Caption. */

    MessageBeep(0);

    /* Error if out of room.                                              */
    GetWindowText(hStatBox, szFoo, 49);
    MessageBox(hStatBox, rgpsz[IDS_STATMEM], szFoo, MB_OK);

    return;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

No value is returned (the declaration has no non-void return type).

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
- Global(s) declared for this file referenced by name in the body: `hStatBox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L254) | 254 | call | confirmed |
| SetStat | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L71) | 71 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L231) | 231 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L249) | 249 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 254
BOOL   NEAR ShowExponent (short);
long   NEAR StatAlloc (WORD, DWORD);
void   NEAR StatError (void);

#if 0
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 71
        if (!(hgMem=GlobalAlloc(GHND, 0L)))
            {
            StatError();
            SendMessage(hStatBox, WM_COMMAND, ENDBOX, 0L);
            return;
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 231
                    if (StatAlloc (1, dwSize))
                        {
                        StatError ();
                        return;
                        }
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 249
                if (lIndex==LB_ERR || lIndex==LB_ERRSPACE)
                    {
                    StatError ();
                    return;
                    }
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [SetStat](/functions/calc/setstat) (`WIN31/APPS/CALC/SCISTAT.C:55`)
- [StatBoxProc](/functions/calc/statboxproc) (`WIN31/APPS/CALC/SCISTAT.C:95`)
- [StatFunctions](/functions/calc/statfunctions) (`WIN31/APPS/CALC/SCISTAT.C:212`)
- [SetNumDisplay](/functions/calc/setnumdisplay) (`WIN31/APPS/CALC/SCISTAT.C:361`)
- [StatAlloc](/functions/calc/statalloc) (`WIN31/APPS/CALC/SCISTAT.C:372`)
