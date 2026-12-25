---
title: "SetNumDisplay function reference · WIN31-docs"
description: "Routine for displaying the \"n=xxx\" value. Defined in WIN31/APPS/CALC/SCISTAT.C lines 361 to 368 in the calc module of WIN31-docs."
keywords: ["SetNumDisplay", "SetNumDisplay", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/setnumdisplay"
sidebar_label: "SetNumDisplay"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetNumDisplay function reference \u00b7 WIN31-docs", "name": "SetNumDisplay", "description": "Routine for displaying the \"n=xxx\" value. Defined in WIN31/APPS/CALC/SCISTAT.C lines 361 to 368 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setnumdisplay", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SetNumDisplay", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setnumdisplay"}]}, {"@type": "SoftwareSourceCode", "name": "SetNumDisplay", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L361-L368"}]}`}</script>
</Head>

# `SetNumDisplay`

Routine for displaying the "n=xxx" value.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L361-L368) |
| Line range | 361–368 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2be73e3505a97b07…` |
| Symbol ID | `SetNumDisplay-f1a87ccd` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L250), lines 250–250

## Signature

```c
void NEAR SetNumDisplay (LONG lNum)
```

## Full definition

```c
void NEAR SetNumDisplay (LONG lNum)
    {
    char           szJunk[20];

    /* Display the number of data items.                                  */
    SetDlgItemText(hStatBox, NUMTEXT, ltoa(lNum , szJunk, 10));
    return;
    }
```

## Description

Routine for displaying the "n=xxx" value. Save a few far calls. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `lNum` | Declared as `LONG lNum`. See the source comment above. |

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

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Global(s) declared for this file referenced by name in the body: `hStatBox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L250) | 250 | call | confirmed |
| StatBoxProc | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L183) | 183 | call | confirmed |
| StatBoxProc | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L199) | 199 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L263) | 263 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 250
void   NEAR ProcessCommands(WORD);
void   NEAR SetBox (WORD, BOOL);
void   NEAR SetNumDisplay(LONG);
void   NEAR SetRadix (WORD);
BOOL   NEAR ShowExponent (short);
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 183

                    /* Update the number by the "n=".                     */
                    SetNumDisplay (lStatNum);

                    dwSize=GlobalSize(hgMem); /* Get size of memory block.*/
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 199
		    lStatNum = 0;
                    SendMessage(hListBox, LB_RESETCONTENT, (WORD)lStatNum, 0L);
                    SetNumDisplay(lStatNum);
                    GlobalFree(hgMem); /* Drop the memory.                */
                    hgMem=GlobalAlloc(GHND, 0L); /* Get a CLEAN slate.    */
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 263
            *lTemp=fpNum;  /* Store the number in memory.                 */

            SetNumDisplay (++lStatNum);
            break;

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [SetStat](/functions/calc/setstat) (`WIN31/APPS/CALC/SCISTAT.C:55`)
- [StatBoxProc](/functions/calc/statboxproc) (`WIN31/APPS/CALC/SCISTAT.C:95`)
- [StatFunctions](/functions/calc/statfunctions) (`WIN31/APPS/CALC/SCISTAT.C:212`)
- [StatAlloc](/functions/calc/statalloc) (`WIN31/APPS/CALC/SCISTAT.C:372`)
- [StatError](/functions/calc/staterror) (`WIN31/APPS/CALC/SCISTAT.C:390`)
