---
title: "DrawAlarmBell function reference · WIN31-docs"
description: "DrawAlarmBell */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 112 to 127 in the calendar module of WIN31-docs. Signature VOID PASCAL DrawAlarmBell (hDC"
keywords: ["DrawAlarmBell", "DrawAlarmBell", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/drawalarmbell"
sidebar_label: "DrawAlarmBell"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrawAlarmBell function reference \u00b7 WIN31-docs", "name": "DrawAlarmBell", "description": "DrawAlarmBell */ Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 112 to 127 in the calendar module of WIN31-docs. Signature VOID PASCAL DrawAlarmBell (hDC", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawalarmbell", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DrawAlarmBell", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawalarmbell"}]}, {"@type": "SoftwareSourceCode", "name": "DrawAlarmBell", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L112-L127"}]}`}</script>
</Head>

# `DrawAlarmBell`

DrawAlarmBell */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCOLOR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L112-L127) |
| Line range | 112–127 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `0eff9a817cbfe8e9…` |
| Symbol ID | `DrawAlarmBell-f4a977e3` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L200), lines 200–200

## Signature

```c
VOID PASCAL DrawAlarmBell (hDC, yco) HDC hDC; int yco;
```

## Full definition

```c
VOID PASCAL DrawAlarmBell (hDC, yco)

HDC  hDC;
int  yco;

     {

     /* Note - the bell will be drawn the same color as the text, which
        is what we want.
     */
     SelectObject (vhDCMemory, vhbmBell);
     BitBlt (hDC, vxcoBell , yco, vcxBell,
             (vcyBell > vcyLineToLine ? vcyLineToLine : vcyBell),
             vhDCMemory, 0, 0, SRCCOPY);

     }
```

## Description

DrawAlarmBell */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared as `hDC`. See the source comment above. |
| `yco` | Declared as `yco`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `hDC`, `yco`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| DayPaint | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L176) | 176 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L200) | 200 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 176

	  if (FAlarm (ln))
	       DrawAlarmBell (hDC, ycoText);

	  cch = GetTimeSz (tm = vtld [ln].tm, sz);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 200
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
- [SetDefaultColors](/functions/calendar/setdefaultcolors) (`WIN31/APPS/CALENDAR/CALCOLOR.C:97`)
