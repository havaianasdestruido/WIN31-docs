---
title: "DrawArrowBorder function reference · WIN31-docs"
description: "DrawArrowBorder ****/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 119 to 123 in the calendar module of WIN31-docs. Signature VOID PASCAL DrawArrowBorder (xco)"
keywords: ["DrawArrowBorder", "DrawArrowBorder", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/drawarrowborder"
sidebar_label: "DrawArrowBorder"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrawArrowBorder function reference \u00b7 WIN31-docs", "name": "DrawArrowBorder", "description": "DrawArrowBorder ****/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 119 to 123 in the calendar module of WIN31-docs. Signature VOID PASCAL DrawArrowBorder (xco)", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawarrowborder", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DrawArrowBorder", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawarrowborder"}]}, {"@type": "SoftwareSourceCode", "name": "DrawArrowBorder", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L119-L123"}]}`}</script>
</Head>

# `DrawArrowBorder`

DrawArrowBorder ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L119-L123) |
| Line range | 119–123 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #ifdef BUG_8560 |
| Source hash (SHA-256) | `15a146041d6f86e1…` |
| Symbol ID | `DrawArrowBorder-cdaf5fcb` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L174), lines 174–174

## Signature

```c
VOID PASCAL DrawArrowBorder (xco) int xco;
```

## Full definition

```c
VOID PASCAL DrawArrowBorder (xco)
     int  xco;
     {
     PatBlt (vhDCTemp, xco, 0, vcxBorder, vcyWnd2A, PATCOPY);
     }
```

## Description

DrawArrowBorder ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `xco` | Declared as `xco`. See the source comment above. |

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
- Build conditions enclosing this definition: #ifdef BUG_8560.
- Global(s) declared for this file referenced by name in the body: `vhDCTemp`, `xco`, `PASCAL`, `xco`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L62) | 62 | call | confirmed |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L65) | 65 | call | confirmed |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L71) | 71 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L174) | 174 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 62

	  /* Draw border at left end of left arrow. */
	  DrawArrowBorder (vxcoLeftArrowFirst);

	  /* Draw border between left and right arrows. */
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 65

	  /* Draw border between left and right arrows. */
	  DrawArrowBorder (vxcoLeftArrowMax);

	  /* Draw right arrow. */
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 71

	  /* Draw border to right of right arrow. */
	  DrawArrowBorder (vxcoRightArrowMax - vcxBorder);
#endif

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 174
VOID PASCAL     CalPaint (HWND, HDC, BOOL);
VOID PASCAL     DrawArrow (HBITMAP, int);
VOID PASCAL     DrawArrowBorder (int);
VOID PASCAL far DispTime (HDC);
int  PASCAL     GetTimeSz (TM, char *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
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
