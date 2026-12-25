---
title: "DestroyBrushes function reference · WIN31-docs"
description: "DestroyBrushes */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 43 to 53 in the calendar module of WIN31-docs. Signature VOID PASCAL DestroyBrushes ()."
keywords: ["DestroyBrushes", "DestroyBrushes", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/destroybrushes"
sidebar_label: "DestroyBrushes"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DestroyBrushes function reference \u00b7 WIN31-docs", "name": "DestroyBrushes", "description": "DestroyBrushes */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 43 to 53 in the calendar module of WIN31-docs. Signature VOID PASCAL DestroyBrushes ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/destroybrushes", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DestroyBrushes", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/destroybrushes"}]}, {"@type": "SoftwareSourceCode", "name": "DestroyBrushes", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L43-L53"}]}`}</script>
</Head>

# `DestroyBrushes`

DestroyBrushes */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCOLOR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L43-L53) |
| Line range | 43–53 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `27aecfe782de4ca7…` |
| Symbol ID | `DestroyBrushes-93fe6c89` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L196), lines 196–196

## Signature

```c
VOID PASCAL DestroyBrushes ()
```

## Full definition

```c
VOID PASCAL DestroyBrushes ()

     {
     if (vhbrBackMain)
         DeleteObject (vhbrBackMain);
     if (vhbrBackSub)
         DeleteObject (vhbrBackSub);
     if (vhbrBorder)
         DeleteObject (vhbrBorder);

     }
```

## Description

DestroyBrushes */

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `VOID`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L590) | 590 | call | confirmed |
| CalTerminate | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L777) | 777 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L196) | 196 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 590
		  the brushes.
	       */
	       DestroyBrushes ();
               CreateBrushes ();

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 777

	case 0:
	    DestroyBrushes();
        }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 196
/* From calcolor.c : */
BOOL PASCAL     CreateBrushes (VOID);
VOID PASCAL     DestroyBrushes (VOID);
VOID PASCAL     PaintBack (HWND, HDC);
HDC  PASCAL far CalGetDC (HWND);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CreateBrushes](/functions/calendar/createbrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:26`)
- [PaintBack](/functions/calendar/paintback) (`WIN31/APPS/CALENDAR/CALCOLOR.C:58`)
- [CalGetDC](/functions/calendar/calgetdc) (`WIN31/APPS/CALENDAR/CALCOLOR.C:80`)
- [SetDefaultColors](/functions/calendar/setdefaultcolors) (`WIN31/APPS/CALENDAR/CALCOLOR.C:97`)
- [DrawAlarmBell](/functions/calendar/drawalarmbell) (`WIN31/APPS/CALENDAR/CALCOLOR.C:112`)
