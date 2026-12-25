---
title: "CalPaint function reference · WIN31-docs"
description: "Save code by not having to pass the HDC on each call to DrawArrow and DrawArrowBorder. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 31 to 96 in the calendar"
keywords: ["CalPaint", "CalPaint", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calpaint"
sidebar_label: "CalPaint"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalPaint function reference \u00b7 WIN31-docs", "name": "CalPaint", "description": "Save code by not having to pass the HDC on each call to DrawArrow and DrawArrowBorder. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 31 to 96 in the calendar", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calpaint", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalPaint", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calpaint"}]}, {"@type": "SoftwareSourceCode", "name": "CalPaint", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L31-L96"}]}`}</script>
</Head>

# `CalPaint`

Save code by not having to pass the HDC on each call to DrawArrow and DrawArrowBorder.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L31-L96) |
| Line range | 31–96 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `ce4ef3778987bccf…` |
| Symbol ID | `CalPaint-22043ce6` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L172), lines 172–172

## Signature

```c
VOID PASCAL CalPaint (hwnd, hDC, fErase) HWND hwnd; HDC hDC; BOOL fErase;
```

## Full definition

```c
VOID PASCAL CalPaint (hwnd, hDC, fErase)
     HWND hwnd;
     HDC  hDC;
     BOOL fErase;
     {
     register int xcoTemp;
     register D3  *pd3;

     if (hwnd == vhwnd1)
	  PatBlt (hDC, 0, vycoNotesBox, vcxWnd2A , vcyBorder, PATCOPY);

     if (hwnd == vhwnd2A)
          {
          DispTime (hDC);

          /* Assume we are in month mode so we will display the
             current date.
           */
          pd3 = &vd3Cur;

	  /* Set up global for DrawArrow and DrawArrowBorder. */
	  vhDCTemp = hDC;

#ifdef BUG_8560
	  /* We want the arrows to have the border color. */
	  SetTextColor (hDC, GetSysColor (COLOR_WINDOWFRAME));

	  /* Draw left arrow. */
	  DrawArrow (vhbmLeftArrow, vxcoLeftArrowFirst);

	  /* Draw border at left end of left arrow. */
	  DrawArrowBorder (vxcoLeftArrowFirst);

	  /* Draw border between left and right arrows. */
	  DrawArrowBorder (vxcoLeftArrowMax);

	  /* Draw right arrow. */
	  DrawArrow (vhbmRightArrow, vxcoRightArrowFirst);

	  /* Draw border to right of right arrow. */
	  DrawArrowBorder (vxcoRightArrowMax - vcxBorder);
#endif

	  /* Set colors back to defaults. */
	  SetDefaultColors (hDC);

	  /* Want to display the page date, not the current date. */
	  pd3 = &vd3Sel;

          DispDate (hDC, pd3);
          return;
          }

     if (hwnd == vhwnd2B)
	  {
	  PatBlt (hDC, 0, 0, vcxWnd2B+ vcxVScrollBar, vcyBorder, PATCOPY);

          if (vfDayMode)
               DayPaint (hDC);
          else
               {
               PaintMonthGrid (hDC);
               PaintMonth (hDC);
               }
          }
     }
```

## Description

Save code by not having to pass the HDC on each call to DrawArrow and DrawArrowBorder. */ CalPaint ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `hDC` | Declared as `hDC`. See the source comment above. |
| `fErase` | Declared as `fErase`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `vhDCTemp`, `DrawArrow`, `PASCAL`, `hwnd`, `hDC`, `fErase`, `hDC`, `hDC`, `pd3`, `pd3`, `pd3`, `pd3`, `hwnd`.
- Calls detected in the body (see Calls section): `disptime`, `drawarrow`, `drawarrowborder`, `setdefaultcolors`, `dispdate`, `daypaint`, `paintmonthgrid`, `paintmonth`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L270) | 270 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L172) | 172 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 270
	       BeginPaint (hwnd, (LPPAINTSTRUCT)&ps);
	       SetDefaultColors (ps.hdc);
	       CalPaint (hwnd, ps.hdc, ps.fErase);
	       EndPaint (hwnd, (LPPAINTSTRUCT)&ps);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 172

/* From cal2.c : */
VOID PASCAL     CalPaint (HWND, HDC, BOOL);
VOID PASCAL     DrawArrow (HBITMAP, int);
VOID PASCAL     DrawArrowBorder (int);
```

## Calls

- [DayPaint](/functions/calendar/daypaint) — `VOID PASCAL DayPaint (hDC) HDC hDC;`
- [DispDate](/functions/calendar/dispdate) — `VOID PASCAL far DispDate (hDC, pd3) HDC hDC; D3 *pd3;`
- [DispTime](/functions/calendar/disptime) — `VOID PASCAL far DispTime (hDC) HDC hDC;`
- [DrawArrow](/functions/calendar/drawarrow) — `VOID PASCAL DrawArrow (hbm, xco) HBITMAP hbm; int xco;`
- [DrawArrowBorder](/functions/calendar/drawarrowborder) — `VOID PASCAL DrawArrowBorder (xco) int xco;`
- [PaintMonth](/functions/calendar/paintmonth) — `VOID PASCAL PaintMonth (hDC) HDC hDC;`
- [PaintMonthGrid](/functions/calendar/paintmonthgrid) — `VOID PASCAL PaintMonthGrid (hDC) HDC hDC;`
- [SetDefaultColors](/functions/calendar/setdefaultcolors) — `VOID PASCAL SetDefaultColors (hDC) HDC hDC;`

## Related

- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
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
