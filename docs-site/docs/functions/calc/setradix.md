---
title: "SetRadix function reference · WIN31-docs"
description: "SetRadix sets the display mode according to the selected button. Defined in WIN31/APPS/CALC/SCISET.C lines 28 to 54 in the calc module of WIN31-docs."
keywords: ["SetRadix", "SetRadix", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/setradix"
sidebar_label: "SetRadix"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetRadix function reference \u00b7 WIN31-docs", "name": "SetRadix", "description": "SetRadix sets the display mode according to the selected button. Defined in WIN31/APPS/CALC/SCISET.C lines 28 to 54 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setradix", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SetRadix", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setradix"}]}, {"@type": "SoftwareSourceCode", "name": "SetRadix", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISET.C#L28-L54"}]}`}</script>
</Head>

# `SetRadix`

SetRadix sets the display mode according to the selected button.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISET.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISET.C#L28-L54) |
| Line range | 28–54 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `d5f3cc4d917f79b2…` |
| Symbol ID | `SetRadix-af2feda1` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L251), lines 251–251

## Signature

```c
void NEAR SetRadix (WORD wRadix)
```

## Full definition

```c
void NEAR SetRadix (WORD wRadix)
    {
    register short nx, n;
    static short   nRadish[4]={2,8,10,16}; /* Number bases.               */

    nx=1;
    if (wRadix!=DEC)
        {
        nx=0;
        nTrig=nHexMode;
        }
    else
        nTrig=nDecMode;

    CheckRadioButton(hgWnd, BIN, HEX, wRadix); /* Check the selection.    */
    CheckRadioButton(hgWnd, DEG, GRAD,nTrig+DEG);

    for (n=0; n<3; n++)
        SetDlgItemText(hgWnd, DEG+n, rgpsz[IDS_MODES+n+(nx*3)]);

    nRadix=nRadish[wRadix-BIN]; /* Set the radix.  Note the dependency on */
                                /* the numerical order BIN/OCT/DEC/HEX.   */


    DisplayNum ();
    return;
    }
```

## Description

SetRadix sets the display mode according to the selected button. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `wRadix` | Declared as `WORD wRadix`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `nRadix`, `rgpsz`.
- Calls detected in the body (see Calls section): `displaynum`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L251) | 251 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L322) | 322 | call | confirmed |
| WinMain | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L304) | 304 | call | confirmed |
| InitSciCalc | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L444) | 444 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 251
void   NEAR SetBox (WORD, BOOL);
void   NEAR SetNumDisplay(LONG);
void   NEAR SetRadix (WORD);
BOOL   NEAR ShowExponent (short);
long   NEAR StatAlloc (WORD, DWORD);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 322
            wParam=DEC;

        SetRadix (wParam);
        nDecNum=0;
        bDecp=FALSE;
```

```c
// File: WIN31/APPS/CALC/SCIMAIN.C, line 304
    nLayout=GetProfileInt(szAppName, "layout", 1);
    InitSciCalc (TRUE);
    SetRadix(DEC);
    nTrig=0;
    CheckRadioButton(hgWnd, DEG, GRAD, nTrig+DEG);
```

```c
// File: WIN31/APPS/CALC/SCIMAIN.C, line 444

    if (nCalc)
        SetRadix(DEC);

    SetDlgItemText(hgWnd,MEMTEXT+nCalc,(fpMem) ? (" M"):(szBlank));
```

## Calls

- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`

## Related

- [SetBox](/functions/calc/setbox) (`WIN31/APPS/CALC/SCISET.C:58`)
