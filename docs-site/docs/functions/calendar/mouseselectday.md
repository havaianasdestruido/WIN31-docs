---
title: "MouseSelectDay function reference · WIN31-docs"
description: "MouseSelectDay - we have a click in the monthly calendar. Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 111 to 136 in the calendar module of WIN31-docs."
keywords: ["MouseSelectDay", "MouseSelectDay", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/mouseselectday"
sidebar_label: "MouseSelectDay"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "MouseSelectDay function reference \u00b7 WIN31-docs", "name": "MouseSelectDay", "description": "MouseSelectDay - we have a click in the monthly calendar. Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 111 to 136 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/mouseselectday", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "MouseSelectDay", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/mouseselectday"}]}, {"@type": "SoftwareSourceCode", "name": "MouseSelectDay", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L111-L136"}]}`}</script>
</Head>

# `MouseSelectDay`

MouseSelectDay - we have a click in the monthly calendar.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L111-L136) |
| Line range | 111–136 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `0ecf46acc7c4aef1…` |
| Symbol ID | `MouseSelectDay-efbeabe7` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L226), lines 226–226

## Signature

```c
VOID PASCAL MouseSelectDay (point, fDblClk) POINT point; /* Screen coordinates of mouse where click occurred. */ BOOL fDblClk; /* TRUE for double click. */
```

## Full definition

```c
VOID PASCAL MouseSelectDay (point, fDblClk)
     POINT     point;              /* Screen coordinates of mouse where click
                                     occurred.
                                    */
     BOOL      fDblClk;            /* TRUE for double click. */
     {
     int  ixco, iyco, irgb;

     if (FMapCoToIGrid (point.x, vrgxcoGrid, 7, &ixco) &&
          FMapCoToIGrid (point.y, vrgycoGrid, vcWeeksMonth, &iyco) &&
          vrgbMonth [irgb = 7 * iyco + ixco +7*vmScrollPos + hmScrollPos]
          != 0)
	  {
	  vd3To = vd3Sel;
	  MoveSelCurMonth (irgb - vwWeekdayFirst );

          /* Give the focus to the calendar if it doesn't already have it. */
          if (GetFocus () != vhwnd2B)
               CalSetFocus (vhwnd2B);

          /* Switch to day mode for the day the user double clicked on. */
	  if (fDblClk)
               DayMode (&vd3Sel);
          }

     }
```

## Description

MouseSelectDay - we have a click in the monthly calendar. Map it to a day and move the selection. ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `point` | Declared as `point`. See the source comment above. |
| `fDblClk` | Declared as `fDblClk`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `point`, `fDblClk`.
- Calls detected in the body (see Calls section): `fmapcotoigrid`, `moveselcurmonth`, `calsetfocus`, `daymode`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L493) | 493 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L226) | 226 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 493
			    further with it.
			 */
			 MouseSelectDay (MAKEPOINT (lParam),
			  message == WM_LBUTTONDBLCLK);
			 }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 226
VOID PASCAL     ShowMonthPrevNext (BOOL);
VOID PASCAL     far UpdateMonth (VOID);
VOID PASCAL     MouseSelectDay (POINT, BOOL);
BOOL PASCAL     FScrollMonth (int, WORD);
BOOL PASCAL     FHorizScrollMonth (int, WORD); /* added 11/3/88 for hscroll */
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DayMode](/functions/calendar/daymode) — `VOID PASCAL DayMode (pd3) D3 *pd3;`
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) — `BOOL PASCAL FMapCoToIGrid (co, pco, cco, pico) int co; /* INPUT - the coordinate to map. */ int *pco; /* INPUT - Coordinates of the grid. */ int cco; /* INPUT - Count of coordinates in the grid. */ int *pico; /* OUTPUT - the index of the grid coordinate. */`
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) — `VOID PASCAL MoveSelCurMonth (wDaySel) WORD wDaySel; /* The new day to select. */`

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) (`WIN31/APPS/CALENDAR/CALMON2.C:61`)
- [UpdateMonth](/functions/calendar/updatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:80`)
- [FScrollMonth](/functions/calendar/fscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:149`)
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:228`)
- [FCalKey](/functions/calendar/fcalkey) (`WIN31/APPS/CALENDAR/CALMON2.C:295`)
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:373`)
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:400`)
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
