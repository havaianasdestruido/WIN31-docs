---
title: "lstrcmp function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 262–262. Defined in WIN31/APPS/CALC/SCICALC.H lines 262 to 262 in"
keywords: ["lstrcmp", "lstrcmp", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/lstrcmp"
sidebar_label: "lstrcmp"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "lstrcmp function reference \u00b7 WIN31-docs", "name": "lstrcmp", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 262\u2013262. Defined in WIN31/APPS/CALC/SCICALC.H lines 262 to 262 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/lstrcmp", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "lstrcmp", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/lstrcmp"}]}, {"@type": "SoftwareSourceCode", "name": "lstrcmp", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L262"}]}`}</script>
</Head>

# `lstrcmp`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 262–262.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L262) |
| Line range | 262–262 |
| Module | [calc](/modules/calc) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `a0c84e9ffecbacb8…` |
| Symbol ID | `lstrcmp-55ef7ece` |

## Signature

```c
PASCAL lstrcmp (LPSTR, LPSTR)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
PASCAL lstrcmp (LPSTR, LPSTR) ;
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `LPSTR` | Unnamed parameter declared as `LPSTR`. |

### Returns

Prototype only: the return type comes from the declaration; see the linked definition page if one exists in this documentation set.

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
- Build conditions enclosing this definition: #if 0.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L262) | 262 | call | confirmed |
| DisplayNum | [WIN31/APPS/CALC/SCIDISP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C#L106) | 106 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L125) | 125 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L126) | 126 | call | confirmed |
| IsDefaultPrinterStillValid | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1196) | 1196 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L116) | 116 | call | confirmed |
| StoreNotes | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L389) | 389 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 262
LPSTR FAR PASCAL lstrcpy (LPSTR, LPSTR) ;
LPSTR FAR PASCAL lstrcat (LPSTR, LPSTR) ;
int   FAR PASCAL lstrcmp (LPSTR, LPSTR) ;

void   FAR PASCAL OutputDebugString(LPSTR);
```

```c
// File: WIN31/APPS/CALC/SCIDISP.C, line 106
 * of below.       16 August 1991    Clark R. Cyr
 */
        else if (!bFE && !lstrcmp(szJunk, "1.e-001"))
            lstrcpy(szJunk, "0.1");

```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 125
            if (lParam!=0)
                {
                if (lstrcmp((LPSTR)lParam, "colors") &&
                        lstrcmp((LPSTR)lParam, "intl"))
                    break;
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 126
                {
                if (lstrcmp((LPSTR)lParam, "colors") &&
                        lstrcmp((LPSTR)lParam, "intl"))
                    break;
                }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 1196

	/* Check if the port names are the same */
	if(lstrcmp(lpPort, lpListedPorts) == 0)
	    return(TRUE); /* Default port exists among the listed ones */
      }
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 116
          }
     fSame = cchqdOld == cchqdNew
      && lstrcmp ((LPSTR)szqdOld, (LPSTR)(rgbQrBuf + CBQRHEAD)) == 0;
     DrUnlockCur ();
     if (fSame)
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 389
        new (unchanged) text.  (For speed, don't strcmp if length not same.)
     */
     if ((cbMore = cbNew - pdr -> cbNotes) != 0 || lstrcmp ((LPSTR)szOld, (LPSTR)szNew) != 0)
          {
          /* Adjust the hole for the notes if necessary by moving the tqr
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
