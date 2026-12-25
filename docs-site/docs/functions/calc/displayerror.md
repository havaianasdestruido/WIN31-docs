---
title: "DisplayError function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 272–285. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 272 to 285 in the calc module of WIN31-docs."
keywords: ["DisplayError", "DisplayError", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/displayerror"
sidebar_label: "DisplayError"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DisplayError function reference \u00b7 WIN31-docs", "name": "DisplayError", "description": "Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 272\u2013285. Defined in WIN31/APPS/CALC/SCIFUNC.C lines 272 to 285 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/displayerror", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "DisplayError", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/displayerror"}]}, {"@type": "SoftwareSourceCode", "name": "DisplayError", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L272-L285"}]}`}</script>
</Head>

# `DisplayError`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIFUNC.C, lines 272–285.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L272-L285) |
| Line range | 272–285 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `808afbc6b1f7b59d…` |
| Symbol ID | `DisplayError-901c1800` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L230), lines 230–230

## Signature

```c
void FAR PASCAL DisplayError (short nError)
```

## Full definition

```c
void FAR PASCAL DisplayError (short nError)
    {
    SetDlgItemText(hgWnd, DISPLAY+nCalc, rgpsz[IDS_ERRORS+nError]);
    bError=TRUE; /* Set error flag.  Only cleared with CLEAR or CENTR.    */

	 /* save the pending error */
	 nPendingError = nError ;

    /* Don't wanna no o' dem RIP0x0007 thingamabobs.                      */
    if (nCalc==0)
        EnableToggles (FALSE);

    return;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `nError` | Declared in the signature as `short nError`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `nCalc`, `rgpsz`, `nPendingError`, `FAR`, `FAR`, `FAR`, `FAR`.
- Calls detected in the body (see Calls section): `enabletoggles`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L230) | 230 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L168) | 168 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L611) | 611 | call | confirmed |
| DisplayNum | [WIN31/APPS/CALC/SCIDISP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C#L231) | 231 | call | confirmed |
| ShowExponent | [WIN31/APPS/CALC/SCIEXP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIEXP.C#L98) | 98 | call | confirmed |
| ShowExponent | [WIN31/APPS/CALC/SCIEXP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIEXP.C#L100) | 100 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L340) | 340 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L345) | 345 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L359) | 359 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L364) | 364 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L398) | 398 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L414) | 414 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L419) | 419 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L433) | 433 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L438) | 438 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L452) | 452 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L468) | 468 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L496) | 496 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L510) | 510 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L544) | 544 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L561) | 561 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L566) | 566 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L574) | 574 | call | confirmed |
| FinFunctions | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L591) | 591 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L75) | 75 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L109) | 109 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L138) | 138 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L156) | 156 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L162) | 162 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L175) | 175 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L188) | 188 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L208) | 208 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L223) | 223 | call | confirmed |
| SciCalcFunctions | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L230) | 230 | call | confirmed |
| matherr | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L297) | 297 | call | confirmed |
| matherr | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L299) | 299 | call | confirmed |
| SignalHandler | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L313) | 313 | call | confirmed |
| SignalHandler | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L319) | 319 | call | confirmed |
| SignalHandler | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L325) | 325 | call | confirmed |
| SignalHandler | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C#L329) | 329 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L34) | 34 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L56) | 56 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L70) | 70 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L80) | 80 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L91) | 91 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L100) | 100 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L116) | 116 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L54) | 54 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L280) | 280 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L289) | 289 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L301) | 301 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L328) | 328 | call | confirmed |
| StatFunctions | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L339) | 339 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 230

/* Functions called from several modules.  Must be FAR.                   */
void   FAR PASCAL DisplayError (short);
void   FAR PASCAL EnableToggles(BOOL bEnable);
void   FAR PASCAL InitSciCalc (BOOL);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 168
            if (fpNum >= (1e+308/(double)nRadix))
                {
                DisplayError (SCERR_OVERFLOW);
                return;
                }
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 611
                if (fpSave+fpSec > 1e+307)
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }
```

```c
// File: WIN31/APPS/CALC/SCIDISP.C, line 231
                nx++;

            DisplayError (nx);
	    return;
	    }
```

```c
// File: WIN31/APPS/CALC/SCIEXP.C, line 98
	{
        if ((fpNewExp+fpOldExp)	> 0 || fpNewExp > 307)
            DisplayError (SCERR_OVERFLOW);
        else
            DisplayError(SCERR_UNDERFLOW);
```

```c
// File: WIN31/APPS/CALC/SCIEXP.C, line 100
            DisplayError (SCERR_OVERFLOW);
        else
            DisplayError(SCERR_UNDERFLOW);
	return (TRUE);
	}
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 340
               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 345
               if (fpFinNum[3] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 2,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 359
               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 364
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 398
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 414
               if (fpFinNum[3] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 2,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 419
               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 433
               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 438
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 452
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 468
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 496
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 510
               if (fpFinNum[1] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 0,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 544
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 561
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 566
               if (fpFinNum[1] == 0.0 && fpFinNum[4] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 574
               if (fpFinNum[2] * fpFinNum[1] - fpFinNum[4] >= 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 3,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_MINPAY);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 591
               if (fpFinNum[2] == 0.0) {
                  SendDlgItemMessage (hgWnd,FINFORM + 1,WM_SETFOCUS,0,0L);
                  DisplayError (SCERR_DIVIDEZERO);
                  return;
               }
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 75
        case COM:
            if (fabs(fpNum) > TOPLONG)
                DisplayError (SCERR_DOMAIN);
            else
                fpNum=(double) ~(long) fpNum;
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 109
                    if (fpNum <1.0) /* Valid range for archyperbolic.     */
                        {
			DisplayError (SCERR_DOMAIN);
			return;
                        }
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 138
                    if (fabs(fpNum) >= 1.0)
                        {
			DisplayError (SCERR_DOMAIN);
			return;
                        }
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 156

		    if (fabs(fpNum) > 1e+15)
		    	DisplayError (SCERR_UNDEFINED);
                    }
	    return;
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 162
	case REC: /* Reciprocal.					  */
        if  (fpNum==0.0) /* x/0 is illegal.                             */
		      DisplayError(SCERR_DIVIDEZERO);
        else
            fpNum=1/fpNum;
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 175
                /* Check if number is too big.                            */
		if (fabs(fpNum) > 1.0e+154)
		    DisplayError (SCERR_OVERFLOW);
		else
                    fpNum *=fpNum; /* Square that puppy.                  */
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 188
                /* Check upper limit.                                     */
                if ( fabs(fpNum) > (1.0e+102))
		    DisplayError (SCERR_OVERFLOW);
                else
                    fpNum = fpNum*fpNum*fpNum; /* Cube it, you dig?       */
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 208
                /* Check for illegal logarithm domain.                    */
                if (fpNum<=0.0)
                    DisplayError(SCERR_UNDEFINED);
                else
                    {
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 223
            if (fpNum < 0.0)
                {
                DisplayError (SCERR_DOMAIN);
		return;
                }
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 230
            /* Check for maximum limit.                                   */
	    if (fmod(fpNum, 1.0)!=0.0 || fpNum > 170.0)
		DisplayError (SCERR_OVERFLOW);
            else
                {
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 297

    if (nErr==DOMAIN || nErr==OVERFLOW || nErr==UNDERFLOW)
        DisplayError (nErr);
    else
        DisplayError (SCERR_UNDEFINED); /* General error.                 */
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 299
        DisplayError (nErr);
    else
        DisplayError (SCERR_UNDEFINED); /* General error.                 */

    return TRUE;
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 313
	     if  (iCode == FPE_ZERODIVIDE)
		  {
		      DisplayError (SCERR_DIVIDEZERO) ;
				return ;
		  }
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 319
	     if  (iCode == FPE_OVERFLOW)
		  {
		      DisplayError (SCERR_OVERFLOW) ;
				return ;
		  }
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 325
	     if  (iCode == FPE_UNDERFLOW)
		  {
		      DisplayError (SCERR_UNDERFLOW) ;
				return ;
		  }
```

```c
// File: WIN31/APPS/CALC/SCIFUNC.C, line 329
		  }

		  DisplayError (SCERR_UNDEFINED) ;
    }

```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 34
    if (nOperation>=AND && nOperation <=LSHF && (fa1 > TOPLONG || fa2 > TOPLONG))
        {
        DisplayError (SCERR_OVERFLOW);
        return 0.0;
        }
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 56
                if (fpTemp1+fpTemp2 > 1e+307)
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 70
                if (fpTemp1-fpTemp2 > 1e+307)
                    {
                    DisplayError(SCERR_OVERFLOW);
                    break;
                    }
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 80
                if (log(fa1) + log10(fa2) > 307.0)
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 91
	    if (fpNum==0.0)
		{
		DisplayError (SCERR_DIVIDEZERO);
		break;
		}
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 100
                    if ((log10(fa2) - log10(fa1)) > 307.0)
                        {
                        DisplayError (SCERR_OVERFLOW);
                        break;
                        }
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 116
                if (fpNum==0.0)
                    {
		    DisplayError (SCERR_DOMAIN);
		    break;
                    }
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 54
				if  (bError)
				{
					 DisplayError (nPendingError) ;
					 break ;
				}
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 280
                    if (fpTemp>1e+154 || (fpNum/10 + ((fpTemp/10)*(fpTemp/10))>1e+307))
                        {
                        DisplayError (SCERR_OVERFLOW);
                        break;
                        }
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 289
                    if ((fpNum/10 + fpTemp/10) > 1e+307)
                        {
                        DisplayError (SCERR_OVERFLOW);
                        break;
                        }
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 301
                if (lStatNum==0)
		    {
		    DisplayError (SCERR_DIVIDEZERO);
                    break;
		    }
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 328
                    ((fpTemp/10 + fpX/10) > 1e+307))
                    {
                    DisplayError (SCERR_OVERFLOW);
                    break;
                    }
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 339
            if (fpTemp > 1e+153)
                {
                DisplayError (SCERR_OVERFLOW);
                break;
                }
```

</details>

## Calls

- [EnableToggles](/functions/calc/enabletoggles) — `void FAR PASCAL EnableToggles(BOOL bEnable)`

## Related

- [SciCalcFunctions](/functions/calc/scicalcfunctions) (`WIN31/APPS/CALC/SCIFUNC.C:52`)
- [matherr](/functions/calc/matherr) (`WIN31/APPS/CALC/SCIFUNC.C:291`)
- [SignalHandler](/functions/calc/signalhandler) (`WIN31/APPS/CALC/SCIFUNC.C:306`)
- [EnableToggles](/functions/calc/enabletoggles) (`WIN31/APPS/CALC/SCIFUNC.C:333`)
