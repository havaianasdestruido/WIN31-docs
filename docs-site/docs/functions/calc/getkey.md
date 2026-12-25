---
title: "GetKey function reference · WIN31-docs"
description: "GetKey performs hit-testing with the mouse coordinates returned from */ WM_LBUTTONDOWN. Defined in WIN31/APPS/CALC/SCIKEYS.C lines 27 to 113 in the calc module"
keywords: ["GetKey", "GetKey", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/getkey"
sidebar_label: "GetKey"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetKey function reference \u00b7 WIN31-docs", "name": "GetKey", "description": "GetKey performs hit-testing with the mouse coordinates returned from */ WM_LBUTTONDOWN. Defined in WIN31/APPS/CALC/SCIKEYS.C lines 27 to 113 in the calc module", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/getkey", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "GetKey", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/getkey"}]}, {"@type": "SoftwareSourceCode", "name": "GetKey", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIKEYS.C#L27-L113"}]}`}</script>
</Head>

# `GetKey`

GetKey performs hit-testing with the mouse coordinates returned from */ WM_LBUTTONDOWN.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIKEYS.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIKEYS.C#L27-L113) |
| Line range | 27–113 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `59fb7f3d13e7f0a8…` |
| Symbol ID | `GetKey-690cb070` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L246), lines 246–246

## Signature

```c
short NEAR GetKey(WORD x, WORD y)
```

## Full definition

```c
short NEAR GetKey(WORD x, WORD y)
    {
    register int   n,m;         /* For some added speed. Matrix row/col.  */
    short          xTop, yTop;  /* Left/Top edge of main key area.        */
    short          n1, n2, n3;  /* Temps.                                 */
    BOOL           bX;          /* Whether or not a key was found during  */
                                /* scanning.  Exits while loops.          */

    static short   nCol[2]={11,6};

    /* n1=Total key width for C,CE, and BACK keys, n2=key width.          */

    n2=tmw*4/3; /*Key width.*/
    n1=n2+SEP;
    xTop=BORDER;

    /* Check if the mouse-y is in the range of the C,CE,BACK keys.        */
    if (y<=(yTr[nCalc]+HIGH1)*YV && y>=yTr[nCalc]*YV)
        {
        /* If the mouse is in the right vertical range, check the x coord.*/
        n=0;
        while (n<3)
            {
            n3=n*n1;
            if (x >= xTop+n3 && x<=xTop+n3+n2)
                /* Found a key underneath, return the right key ID.  NOTE!*/
                /* This is dependent on the numeric order of the ID defs. */
                return CLEAR+n;
            n++;
            }
        return 0;
        }

    /* yTop is the top row of the 55 key main matrix.                     */
    xTop=BORDER+xBordAdd;
    yTop=yRo[nCalc]*YV;

    /* See if the mouse-y can possibly be over a key.                     */
    if (y>=yTop && y<=(yRo[nCalc]+(5*HIGH1)+(4*SEP))*YV)
        {
        m=0;
        bX=FALSE;
        n1=(HIGH1+SEP)*YV;
        n2=HIGH1*YV;

        while (!bX && m<=nRow[nCalc])
            {
            n3=m*n1;
            if ((y>=yTop+n3) && (y<=yTop+n3+n2))
                bX=TRUE;
            m++;
            }

        /* Mouse-y was not over a key.  No ID found.   */
        if (!bX || m>nRow[nCalc]) return 0;

        n=0;
        bX=FALSE;
        n1=tmw+SEP;
        n2=tmw;

        /* Since mouse-y could be over a key, check if mouse-x is too.    */
        while (!bX && n<nCol[nCalc])
            {
            n3=n*n1;
            if ((x >= xTop+n3) && (x<=xTop+n3+n2))
               bX=TRUE;
            n++;
            }

        if (!bX) return 0; /* No-missed all keys.                         */


        n1=(n-1)*nRow[nCalc]+m-1;
        n2=0;

        while (n1 >= 0 && n2 <NUMKEYS)
            {
            if (keys[n2].type !=nCalc)
                --n1;

            n2++;
            }
        return (keys[n2-1].id);
        }
    return 0;
    }
```

## Description

GetKey performs hit-testing with the mouse coordinates returned from */ WM_LBUTTONDOWN. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `x` | Declared as `WORD x`. See the source comment above. |
| `y` | Declared as `WORD y`. See the source comment above. |

### Returns

Returns a value of the declared type `short NEAR`.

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
- Global(s) declared for this file referenced by name in the body: `nCalc`, `keys`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L246) | 246 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L83) | 83 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 246
void   NEAR DrawTheStupidThing(void);
void   NEAR FlipThePuppy(WORD);
short  NEAR GetKey(WORD, WORD);

void   NEAR ProcessCommands(WORD);
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 83
        case WM_LBUTTONDOWN:
            /* Pass the coordinates of the mouse click to GetKey.         */
            nID=GetKey(LOWORD(lParam), HIWORD(lParam));

            /* If nID!=0, a key was hit, so flicker it and do the command */
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
