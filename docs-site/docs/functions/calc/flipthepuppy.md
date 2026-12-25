---
title: "FlipThePuppy function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIDRAW.C, lines 30–82. Defined in WIN31/APPS/CALC/SCIDRAW.C lines 30 to 82 in the calc module of WIN31-docs."
keywords: ["FlipThePuppy", "FlipThePuppy", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/flipthepuppy"
sidebar_label: "FlipThePuppy"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FlipThePuppy function reference \u00b7 WIN31-docs", "name": "FlipThePuppy", "description": "Function defined in WIN31/APPS/CALC/SCIDRAW.C, lines 30\u201382. Defined in WIN31/APPS/CALC/SCIDRAW.C lines 30 to 82 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/flipthepuppy", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "FlipThePuppy", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/flipthepuppy"}]}, {"@type": "SoftwareSourceCode", "name": "FlipThePuppy", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDRAW.C#L30-L82"}]}`}</script>
</Head>

# `FlipThePuppy`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIDRAW.C, lines 30–82.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIDRAW.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDRAW.C#L30-L82) |
| Line range | 30–82 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `16b304bfd13fda95…` |
| Symbol ID | `FlipThePuppy-28a76969` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L245), lines 245–245

## Signature

```c
void NEAR FlipThePuppy(WORD nID)
```

## Full definition

```c
void NEAR FlipThePuppy(WORD nID)
    {
    short          nx=0, nk=0, xWide, x,y;
    HDC            hDC;
    HANDLE         hTemp;

    /* Find the array location of the index value in keys[] */
    while (nx<NUMKEYS)
        {
        if (keys[nx].id==nID && keys[nx].type != nCalc)
            break;

        if (keys[nx].type != nCalc)
            nk++;

        nx++;
        }


    if (nx>NUMKEYS)
        return;

    hDC=GetDC(hgWnd);

    /* Check if it's the CLEAR, CENTR, or BACK keys.                      */
    if (nk >= (nK[nCalc]-3))
        {
        xWide=(tmw*4)/3;
        x=BORDER+((nk-(nK[nCalc]-3))*(xWide+SEP));
        y=yTr[nCalc];
        }
    else
        {
        xWide=tmw;
        x=BORDER+xBordAdd+((nk/nRow[nCalc])*(xWide+SEP));
        y=yRo[nCalc]+((nk % nRow[nCalc])*(HIGH1+SEP));
        }

    hTemp=GetStockObject(BLACK_BRUSH);
    if (hTemp)
        SelectObject(hDC, hTemp); /* Good XOR brush.    */

    SetROP2(hDC, R2_NOTXORPEN); /* Set fill mode to XOR.  Doesn't erase.  */

    /* Do RoundRect twice.  Saves the code for two function calls.        */
    nx=2;
    while (nx--)
        /* XOR the key. YV used to convert coordinates.                   */
        RoundRect(hDC, x, y*YV, x+xWide, (y+HIGH1)*YV, 10,20);

    /* Goodbye DC!                                                        */
    ReleaseDC(hgWnd, hDC);
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `nID` | Declared in the signature as `WORD nID`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `keys`, `nCalc`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L245) | 245 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L88) | 88 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L104) | 104 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 245
double NEAR DoOperation (short, double);
void   NEAR DrawTheStupidThing(void);
void   NEAR FlipThePuppy(WORD);
short  NEAR GetKey(WORD, WORD);

```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 88
            if (nID)
                {
                FlipThePuppy(nID);
                ProcessCommands (nID);
                }
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 104
                    if (keys[nTemp].id==wParam && keys[nTemp].type!=nCalc)
                        {
                        FlipThePuppy(wParam);
                        break;
			}
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [DrawTheStupidThing](/functions/calc/drawthestupidthing) (`WIN31/APPS/CALC/SCIDRAW.C:87`)
