---
title: "SetDefaultColors function reference · WIN31-docs"
description: "SetDefaultColors */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 97 to 107 in the calendar module of WIN31-docs. Signature VOID PASCAL SetDefaultColors"
keywords: ["SetDefaultColors", "SetDefaultColors", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/setdefaultcolors"
sidebar_label: "SetDefaultColors"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetDefaultColors function reference \u00b7 WIN31-docs", "name": "SetDefaultColors", "description": "SetDefaultColors */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 97 to 107 in the calendar module of WIN31-docs. Signature VOID PASCAL SetDefaultColors", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setdefaultcolors", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SetDefaultColors", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setdefaultcolors"}]}, {"@type": "SoftwareSourceCode", "name": "SetDefaultColors", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L97-L107"}]}`}</script>
</Head>

# `SetDefaultColors`

SetDefaultColors */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCOLOR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L97-L107) |
| Line range | 97–107 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `61ac87b7171dc0a2…` |
| Symbol ID | `SetDefaultColors-4a6e3de9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L199), lines 199–199

## Signature

```c
VOID PASCAL SetDefaultColors (hDC) HDC hDC;
```

## Full definition

```c
VOID PASCAL SetDefaultColors (hDC)

HDC  hDC;

     {

     SetTextColor (hDC, GetSysColor (COLOR_WINDOWTEXT));
     SetBkColor (hDC, GetSysColor (COLOR_WINDOW));
     SelectObject (hDC, vhbrBorder);

     }
```

## Description

SetDefaultColors */

### Parameters

| Parameter | Notes |
| --- | --- |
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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `hDC`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L269) | 269 | call | confirmed |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L75) | 75 | call | confirmed |
| CalGetDC | [WIN31/APPS/CALENDAR/CALCOLOR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L89) | 89 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L199) | 199 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 269

	       BeginPaint (hwnd, (LPPAINTSTRUCT)&ps);
	       SetDefaultColors (ps.hdc);
	       CalPaint (hwnd, ps.hdc, ps.fErase);
	       EndPaint (hwnd, (LPPAINTSTRUCT)&ps);
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 75

	  /* Set colors back to defaults. */
	  SetDefaultColors (hDC);

	  /* Want to display the page date, not the current date. */
```

```c
// File: WIN31/APPS/CALENDAR/CALCOLOR.C, line 89

     hDC = GetDC (hwnd);
     SetDefaultColors (hDC);
     return (hDC);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 199
VOID PASCAL     PaintBack (HWND, HDC);
HDC  PASCAL far CalGetDC (HWND);
VOID PASCAL     SetDefaultColors (HDC);
VOID PASCAL     DrawAlarmBell (HDC, int);

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CreateBrushes](/functions/calendar/createbrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:26`)
- [DestroyBrushes](/functions/calendar/destroybrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:43`)
- [PaintBack](/functions/calendar/paintback) (`WIN31/APPS/CALENDAR/CALCOLOR.C:58`)
- [CalGetDC](/functions/calendar/calgetdc) (`WIN31/APPS/CALENDAR/CALCOLOR.C:80`)
- [DrawAlarmBell](/functions/calendar/drawalarmbell) (`WIN31/APPS/CALENDAR/CALCOLOR.C:112`)
