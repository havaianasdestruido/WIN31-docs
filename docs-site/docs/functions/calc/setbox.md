---
title: "SetBox function reference · WIN31-docs"
description: "Check/uncheck the visible inverse/hyperbolic */ Defined in WIN31/APPS/CALC/SCISET.C lines 58 to 62 in the calc module of WIN31-docs."
keywords: ["SetBox", "SetBox", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/setbox"
sidebar_label: "SetBox"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetBox function reference \u00b7 WIN31-docs", "name": "SetBox", "description": "Check/uncheck the visible inverse/hyperbolic */ Defined in WIN31/APPS/CALC/SCISET.C lines 58 to 62 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setbox", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SetBox", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setbox"}]}, {"@type": "SoftwareSourceCode", "name": "SetBox", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISET.C#L58-L62"}]}`}</script>
</Head>

# `SetBox`

Check/uncheck the visible inverse/hyperbolic */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISET.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISET.C#L58-L62) |
| Line range | 58–62 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `41dbdfe10815c958…` |
| Symbol ID | `SetBox-53b565d2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L249), lines 249–249

## Signature

```c
void NEAR SetBox (WORD id, BOOL bOnOff)
```

## Full definition

```c
void NEAR SetBox (WORD id, BOOL bOnOff)
    {
    CheckDlgButton(hgWnd, id, bOnOff);
    return;
    }
```

## Description

Check/uncheck the visible inverse/hyperbolic */

### Parameters

| Parameter | Notes |
| --- | --- |
| `id` | Declared as `WORD id`. See the source comment above. |
| `bOnOff` | Declared as `BOOL bOnOff`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L249) | 249 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L193) | 193 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L304) | 304 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L309) | 309 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L366) | 366 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L367) | 367 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L637) | 637 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L692) | 692 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L696) | 696 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L44) | 44 | call | confirmed |
| DoOperation | [WIN31/APPS/CALC/SCIOPER.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIOPER.C#L113) | 113 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 249

void   NEAR ProcessCommands(WORD);
void   NEAR SetBox (WORD, BOOL);
void   NEAR SetNumDisplay(LONG);
void   NEAR SetRadix (WORD);
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 193

        /* Reset the inverse flag since some functions use it.        */
        SetBox (INV, bInv=FALSE);
        return;
        }
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 304
		  {
            bInv=FALSE;
            SetBox (INV, FALSE);
		  }
		  if  (  bHyp && (wParam == SIN || wParam == COS || wParam == TAN))
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 309
		  {
				bHyp = FALSE ;
            SetBox (HYP, FALSE);
		  }
        bNoPrevEqu=TRUE;
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 366
                /* Clear the INV, HYP indicators & leave (=xx indicator 
					    active   */
                SetBox (INV, bExp=bInv=FALSE);
                SetBox (HYP, bHyp=FALSE);

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 367
					    active   */
                SetBox (INV, bExp=bInv=FALSE);
                SetBox (HYP, bHyp=FALSE);

                /* Reset any exponentiation.                              */
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 637
                fpNum = (bInv) ? (2.0*PI_VAL) : (PI_VAL);
                DisplayNum ();
                SetBox (INV, bInv=FALSE);
                break;
                }
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 692
        /* Last three cases are toggles.                                  */
        case INV:
            SetBox (wParam, bInv=!bInv);
            break;

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 696

        case HYP:
            SetBox (wParam, bHyp=!bHyp);
            break;
        }
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 44
        case OR:   return (double) ((long) fpx | (long) fpNum);
        case XOR:  return (double) ((long) fpx ^ (long) fpNum);
        case RSHF: SetBox (INV, bInv=FALSE);
                   return (double) ((long) fpx >> (long) fpNum);
        case LSHF: return (double) ((long) fpx << (long) fpNum);
```

```c
// File: WIN31/APPS/CALC/SCIOPER.C, line 113
            if (bInv) /* Switch for fpNum(th) root. Null root illegal.    */
		{
                SetBox (INV, bInv=FALSE);
                if (fpNum==0.0)
                    {
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [SetRadix](/functions/calc/setradix) (`WIN31/APPS/CALC/SCISET.C:28`)
