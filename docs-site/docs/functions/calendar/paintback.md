---
title: "PaintBack function reference · WIN31-docs"
description: "PaintBack - paint the window background. Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 58 to 75 in the calendar module of WIN31-docs."
keywords: ["PaintBack", "PaintBack", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/paintback"
sidebar_label: "PaintBack"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PaintBack function reference \u00b7 WIN31-docs", "name": "PaintBack", "description": "PaintBack - paint the window background. Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 58 to 75 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/paintback", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PaintBack", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/paintback"}]}, {"@type": "SoftwareSourceCode", "name": "PaintBack", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L58-L75"}]}`}</script>
</Head>

# `PaintBack`

PaintBack - paint the window background.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCOLOR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L58-L75) |
| Line range | 58–75 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b430df92dd7d1121…` |
| Symbol ID | `PaintBack-fa397ce9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L197), lines 197–197

## Signature

```c
VOID PASCAL PaintBack (hwnd, hDC) HWND hwnd; HDC hDC;
```

## Full definition

```c
VOID PASCAL PaintBack (hwnd, hDC)

HWND hwnd;
HDC  hDC;

     {

     RECT rect;
     register HBRUSH hbr;

     GetClientRect (hwnd, (LPRECT)&rect);
     hbr = vhbrBackMain;
     if (hwnd != vhwnd0)
          hbr = vhbrBackSub;
     UnrealizeObject(hbr);
     FillRect (hDC, (LPRECT)&rect, hbr);

     }
```

## Description

PaintBack - paint the window background. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `hDC` | Declared as `hDC`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hwnd`, `hDC`, `hwnd`, `hDC`, `hDC`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L598) | 598 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L197) | 197 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 598

	  case WM_ERASEBKGND:
	       PaintBack (hwnd, (HDC)wParam);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 197
BOOL PASCAL     CreateBrushes (VOID);
VOID PASCAL     DestroyBrushes (VOID);
VOID PASCAL     PaintBack (HWND, HDC);
HDC  PASCAL far CalGetDC (HWND);
VOID PASCAL     SetDefaultColors (HDC);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CreateBrushes](/functions/calendar/createbrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:26`)
- [DestroyBrushes](/functions/calendar/destroybrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:43`)
- [CalGetDC](/functions/calendar/calgetdc) (`WIN31/APPS/CALENDAR/CALCOLOR.C:80`)
- [SetDefaultColors](/functions/calendar/setdefaultcolors) (`WIN31/APPS/CALENDAR/CALCOLOR.C:97`)
- [DrawAlarmBell](/functions/calendar/drawalarmbell) (`WIN31/APPS/CALENDAR/CALCOLOR.C:112`)
