---
title: "DrawArrow function reference · WIN31-docs"
description: "DrawArrow ****/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 105 to 112 in the calendar module of WIN31-docs. Signature VOID PASCAL DrawArrow (hbm, xco) HBITMAP"
keywords: ["DrawArrow", "DrawArrow", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/drawarrow"
sidebar_label: "DrawArrow"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrawArrow function reference \u00b7 WIN31-docs", "name": "DrawArrow", "description": "DrawArrow ****/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 105 to 112 in the calendar module of WIN31-docs. Signature VOID PASCAL DrawArrow (hbm, xco) HBITMAP", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawarrow", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DrawArrow", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawarrow"}]}, {"@type": "SoftwareSourceCode", "name": "DrawArrow", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L105-L112"}]}`}</script>
</Head>

# `DrawArrow`

DrawArrow ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L105-L112) |
| Line range | 105–112 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #ifdef BUG_8560 |
| Source hash (SHA-256) | `3b29faa4e4f27225…` |
| Symbol ID | `DrawArrow-b89bcf8d` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L173), lines 173–173

## Signature

```c
VOID PASCAL DrawArrow (hbm, xco) HBITMAP hbm; int xco;
```

## Full definition

```c
VOID PASCAL DrawArrow (hbm, xco)
     HBITMAP hbm;
     int     xco;
     {
     SelectObject (vhDCMemory, hbm);
     BitBlt (vhDCTemp, xco, vcyBorder, vcxHScrollBar, vcyHScrollBar,
             vhDCMemory, 0, 0, SRCCOPY);
     }
```

## Description

DrawArrow ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hbm` | Declared as `hbm`. See the source comment above. |
| `xco` | Declared as `xco`. See the source comment above. |

### Returns

Returns a value of the declared type `VOID PASCAL`.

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
- Build conditions enclosing this definition: #ifdef BUG_8560.
- Global(s) declared for this file referenced by name in the body: `vhDCTemp`, `xco`, `PASCAL`, `hbm`, `xco`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L59) | 59 | call | confirmed |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L68) | 68 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L173) | 173 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 59

	  /* Draw left arrow. */
	  DrawArrow (vhbmLeftArrow, vxcoLeftArrowFirst);

	  /* Draw border at left end of left arrow. */
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 68

	  /* Draw right arrow. */
	  DrawArrow (vhbmRightArrow, vxcoRightArrowFirst);

	  /* Draw border to right of right arrow. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 173
/* From cal2.c : */
VOID PASCAL     CalPaint (HWND, HDC, BOOL);
VOID PASCAL     DrawArrow (HBITMAP, int);
VOID PASCAL     DrawArrowBorder (int);
VOID PASCAL far DispTime (HDC);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [GetTimeSz](/functions/calendar/gettimesz) (`WIN31/APPS/CALENDAR/CAL2.C:153`)
- [ByteTo2Digs](/functions/calendar/byteto2digs) (`WIN31/APPS/CALENDAR/CAL2.C:202`)
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
