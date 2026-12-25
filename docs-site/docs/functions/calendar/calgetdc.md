---
title: "CalGetDC function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCOLOR.C, lines 80–92. Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 80 to 92 in the calendar module of WIN31-docs."
keywords: ["CalGetDC", "CalGetDC", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calgetdc"
sidebar_label: "CalGetDC"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalGetDC function reference \u00b7 WIN31-docs", "name": "CalGetDC", "description": "Function defined in WIN31/APPS/CALENDAR/CALCOLOR.C, lines 80\u201392. Defined in WIN31/APPS/CALENDAR/CALCOLOR.C lines 80 to 92 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calgetdc", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalGetDC", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calgetdc"}]}, {"@type": "SoftwareSourceCode", "name": "CalGetDC", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L80-L92"}]}`}</script>
</Head>

# `CalGetDC`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCOLOR.C, lines 80–92.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCOLOR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCOLOR.C#L80-L92) |
| Line range | 80–92 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `40c36b7c6e6e3254…` |
| Symbol ID | `CalGetDC-b63b334e` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L198), lines 198–198

## Signature

```c
HDC PASCAL far CalGetDC (hwnd) HWND hwnd;
```

## Full definition

```c
HDC  PASCAL far CalGetDC (hwnd)

HWND hwnd;

     {

     register HDC hDC;

     hDC = GetDC (hwnd);
     SetDefaultColors (hDC);
     return (hDC);

     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `HDC PASCAL far`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hwnd`, `hDC`, `hwnd`, `hDC`, `hDC`.
- Calls detected in the body (see Calls section): `setdefaultcolors`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L376) | 376 | call | confirmed |
| DayMode | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L62) | 62 | call | confirmed |
| ScrollDownDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L484) | 484 | call | confirmed |
| ScrollUpDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L606) | 606 | call | confirmed |
| CalTimer | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L225) | 225 | call | confirmed |
| UpdateMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L99) | 99 | call | confirmed |
| MoveSelCurMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L382) | 382 | call | confirmed |
| MoveSelCurMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L387) | 387 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L198) | 198 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 376
                       may have been changed.
                    */
                    hDC = CalGetDC (vhwnd2A);
                    DispTime (hDC);
                    ReleaseDC (vhwnd2A, hDC);
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 62
	  GetClientRect (vhwnd2B, (LPRECT)&rect);
	  rect.bottom -= vcyBorder;
	  hDC = CalGetDC (vhwnd2B);
	  FillRect (hDC, (LPRECT)&rect, vhbrBackSub);
	  ReleaseDC (vhwnd2B, hDC);
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 484
          if (tmFirstOld != TMNOON)
	       {
	       hDC = CalGetDC (vhwnd2B);
	       cch = GetTimeSz (tmFirstOld, sz);
               iwidthtm = LOWORD (GetTextExtent (hDC, sz, 5)); /* width of time string
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 606
#endif

               hDC = CalGetDC (vhwnd2B);

/* This has the problem that spaces do not have the same width as numbers
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 225
         if (!IsIconic(vhwnd0))
           {
           hDC = CalGetDC (vhwnd2A);
           DispTime (hDC);

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 99
          SetNotesEc ();

          hDC=CalGetDC(vhwnd2A);  /* Bug #7478: call CalGetDC, not GetDC */
          DispDate (hDC, &vd3To);
          ReleaseDC(vhwnd2A, hDC);
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 382
     if (FFetchTargetDate ())
          {
          hDC = CalGetDC (vhwnd2B);
          InvertDay (hDC, vd3Sel.wDay);
          InvertDay (hDC, vwDaySticky = vd3Sel.wDay = wDaySel);
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 387
          ReleaseDC (vhwnd2B, hDC);

          hDC=CalGetDC(vhwnd2A);  /* Bug #7478: call CalGetDC, not GetDC */
          DispDate (hDC, &vd3Sel);
          ReleaseDC(vhwnd2A, hDC);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 198
VOID PASCAL     DestroyBrushes (VOID);
VOID PASCAL     PaintBack (HWND, HDC);
HDC  PASCAL far CalGetDC (HWND);
VOID PASCAL     SetDefaultColors (HDC);
VOID PASCAL     DrawAlarmBell (HDC, int);
```

## Calls

- [SetDefaultColors](/functions/calendar/setdefaultcolors) — `VOID PASCAL SetDefaultColors (hDC) HDC hDC;`

## Related

- [CreateBrushes](/functions/calendar/createbrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:26`)
- [DestroyBrushes](/functions/calendar/destroybrushes) (`WIN31/APPS/CALENDAR/CALCOLOR.C:43`)
- [PaintBack](/functions/calendar/paintback) (`WIN31/APPS/CALENDAR/CALCOLOR.C:58`)
- [SetDefaultColors](/functions/calendar/setdefaultcolors) (`WIN31/APPS/CALENDAR/CALCOLOR.C:97`)
- [DrawAlarmBell](/functions/calendar/drawalarmbell) (`WIN31/APPS/CALENDAR/CALCOLOR.C:112`)
