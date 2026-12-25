---
title: "EnableToggles function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 333–345. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 333 to 345 in the calc module of WIN31-docs."
keywords: ["EnableToggles", "EnableToggles", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/enabletoggles"
sidebar_label: "EnableToggles"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "EnableToggles function reference \u00b7 WIN31-docs", "name": "EnableToggles", "description": "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 333\u2013345. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 333 to 345 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/enabletoggles", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "EnableToggles", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/enabletoggles"}]}, {"@type": "SoftwareSourceCode", "name": "EnableToggles", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L333-L345"}]}`}</script>
</Head>

# `EnableToggles`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 333–345.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L333-L345) |
| Line range | 333–345 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `618bb7d3725ee7cc…` |
| Symbol ID | `EnableToggles-187d027e` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L231), lines 231–231

## Signature

```c
void FAR PASCAL EnableToggles(BOOL bEnable)
```

## Full definition

```c
void FAR PASCAL EnableToggles(BOOL bEnable)
    {
    short          nx;

	 /* first set the focus back to the main window to ensure that we
	    do not disbale a window with the focus */
	 SetFocus (hgWnd) ;

    for (nx=BIN; nx<=GRAD; nx++)
        EnableWindow(GetDlgItem(hgWnd, nx), bEnable);

    return;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `bEnable` | Declared in the signature as `BOOL bEnable`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `void FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `FAR`, `FAR`, `FAR`, `FAR`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L231) | 231 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L363) | 363 | call | confirmed |
| DisplayError | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L282) | 282 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 231
/* Functions called from several modules.  Must be FAR.                   */
void   FAR PASCAL DisplayError (short);
void   FAR PASCAL EnableToggles(BOOL bEnable);
void   FAR PASCAL InitSciCalc (BOOL);
void   FAR PASCAL MenuFunctions(WORD);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 363
            if (!nCalc)
                {
                EnableToggles (TRUE);
                /* Clear the INV, HYP indicators & leave (=xx indicator 
					    active   */
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 282
    /* Don't wanna no o' dem RIP0x0007 thingamabobs.                      */
    if (nCalc==0)
        EnableToggles (FALSE);

    return;
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [SciCalcFunctions](/functions/calc/scicalcfunctions) (`WIN31/APPS/CALC/SCIFUNC.C:52`)
- [DisplayError](/functions/calc/displayerror) (`WIN31/APPS/CALC/SCIFUNC.C:272`)
- [matherr](/functions/calc/matherr) (`WIN31/APPS/CALC/SCIFUNC.C:291`)
- [SignalHandler](/functions/calc/signalhandler) (`WIN31/APPS/CALC/SCIFUNC.C:306`)
