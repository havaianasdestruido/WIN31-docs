---
title: "MoveSelCurMonth function reference · WIN31-docs"
description: "MoveSelCurMonth ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 373 to 395 in the calendar module of WIN31-docs. Signature VOID PASCAL MoveSelCurMonth"
keywords: ["MoveSelCurMonth", "MoveSelCurMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/moveselcurmonth"
sidebar_label: "MoveSelCurMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "MoveSelCurMonth function reference \u00b7 WIN31-docs", "name": "MoveSelCurMonth", "description": "MoveSelCurMonth ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 373 to 395 in the calendar module of WIN31-docs. Signature VOID PASCAL MoveSelCurMonth", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/moveselcurmonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "MoveSelCurMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/moveselcurmonth"}]}, {"@type": "SoftwareSourceCode", "name": "MoveSelCurMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L373-L395"}]}`}</script>
</Head>

# `MoveSelCurMonth`

MoveSelCurMonth ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L373-L395) |
| Line range | 373–395 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4b9bf6aa455c9226…` |
| Symbol ID | `MoveSelCurMonth-5be792eb` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L230), lines 230–230

## Signature

```c
VOID PASCAL MoveSelCurMonth (wDaySel) WORD wDaySel; /* The new day to select. */
```

## Full definition

```c
VOID PASCAL MoveSelCurMonth (wDaySel)
     WORD wDaySel;  /* The new day to select. */
     {
     HDC  hDC;

     /* Only switch if we can fetch the data for the target date. */
     vd3To.wDay = wDaySel;
     if (FFetchTargetDate ())
          {
          hDC = CalGetDC (vhwnd2B);
          InvertDay (hDC, vd3Sel.wDay);
          InvertDay (hDC, vwDaySticky = vd3Sel.wDay = wDaySel);
          ReleaseDC (vhwnd2B, hDC);

          hDC=CalGetDC(vhwnd2A);  /* Bug #7478: call CalGetDC, not GetDC */
          DispDate (hDC, &vd3Sel);
          ReleaseDC(vhwnd2A, hDC);


          PositionCaret ();
          SetNotesEc ();
          }
     }
```

## Description

MoveSelCurMonth ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `wDaySel` | Declared as `wDaySel`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `wDaySel`, `wDaySel`.
- Calls detected in the body (see Calls section): `ffetchtargetdate`, `calgetdc`, `invertday`, `dispdate`, `positioncaret`, `setnotesec`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| MouseSelectDay | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L125) | 125 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L309) | 309 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L317) | 317 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L325) | 325 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L334) | 334 | call | confirmed |
| JumpDate | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L432) | 432 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L230) | 230 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 125
	  {
	  vd3To = vd3Sel;
	  MoveSelCurMonth (irgb - vwWeekdayFirst );

          /* Give the focus to the calendar if it doesn't already have it. */
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 309
               case VK_LEFT:
                    if (vd3To.wDay != 0)
                         MoveSelCurMonth (vd3To.wDay - 1);
                    else
                        if (FMonthPrev ())
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 317
               case VK_RIGHT:
                    if ((iTemp = vd3To.wDay + 1) < vcDaysMonth)
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                        if (FMonthNext ())
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 325
               case VK_UP:
                    if ((iTemp = vd3To.wDay - 7) >= 0)
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                        if (FMonthPrev ())
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 334
               case VK_DOWN:
                    if ((iTemp = vd3To.wDay + 7) < vcDaysMonth)
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                         {
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 432
             currently displaying - just move the highlight.
          */
          MoveSelCurMonth (wDay);
          }
     else
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 230
BOOL PASCAL     FHorizScrollMonth (int, WORD); /* added 11/3/88 for hscroll */
BOOL PASCAL     FCalKey (HWND, WORD, LONG);
VOID PASCAL     MoveSelCurMonth (WORD);
VOID PASCAL     InvalidateMonth (VOID);
VOID PASCAL     MoveSelNewMonth (WORD);
```

## Calls

- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [DispDate](/functions/calendar/dispdate) — `VOID PASCAL far DispDate (hDC, pd3) HDC hDC; D3 *pd3;`
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) — `BOOL PASCAL FFetchTargetDate ()`
- [InvertDay](/functions/calendar/invertday) — `VOID PASCAL InvertDay (hDC, wDay) HDC hDC; WORD wDay;`
- [PositionCaret](/functions/calendar/positioncaret) — `VOID PASCAL PositionCaret ()`
- [SetNotesEc](/functions/calendar/setnotesec) — `VOID PASCAL SetNotesEc ()`

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) (`WIN31/APPS/CALENDAR/CALMON2.C:61`)
- [UpdateMonth](/functions/calendar/updatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:80`)
- [MouseSelectDay](/functions/calendar/mouseselectday) (`WIN31/APPS/CALENDAR/CALMON2.C:111`)
- [FScrollMonth](/functions/calendar/fscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:149`)
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:228`)
- [FCalKey](/functions/calendar/fcalkey) (`WIN31/APPS/CALENDAR/CALMON2.C:295`)
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:400`)
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
