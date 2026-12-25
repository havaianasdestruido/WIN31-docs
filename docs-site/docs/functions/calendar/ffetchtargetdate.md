---
title: "FFetchTargetDate function reference · WIN31-docs"
description: "FFetchTargetDate ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 455 to 467 in the calendar module of WIN31-docs. Signature BOOL PASCAL FFetchTargetDate"
keywords: ["FFetchTargetDate", "FFetchTargetDate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/ffetchtargetdate"
sidebar_label: "FFetchTargetDate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FFetchTargetDate function reference \u00b7 WIN31-docs", "name": "FFetchTargetDate", "description": "FFetchTargetDate ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 455 to 467 in the calendar module of WIN31-docs. Signature BOOL PASCAL FFetchTargetDate", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/ffetchtargetdate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FFetchTargetDate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/ffetchtargetdate"}]}, {"@type": "SoftwareSourceCode", "name": "FFetchTargetDate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L455-L467"}]}`}</script>
</Head>

# `FFetchTargetDate`

FFetchTargetDate ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L455-L467) |
| Line range | 455–467 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `78c1fbaeba5f3414…` |
| Symbol ID | `FFetchTargetDate-61c0f516` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L234), lines 234–234

## Signature

```c
BOOL PASCAL FFetchTargetDate ()
```

## Full definition

```c
BOOL PASCAL FFetchTargetDate ()
     {
     register HWND hwndFocus;
     register BOOL fOk;

     /* FGetDateDr leaves the focus NULL if it succeeds, so remember who
        has it now, and set it back when finished.
     */
     hwndFocus = GetFocus ();
     fOk = FGetDateDr (DtFromPd3 (&vd3To));
     CalSetFocus (hwndFocus);
     return (fOk);
     }
```

## Description

FFetchTargetDate ****/

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `BOOL`.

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
- Calls detected in the body (see Calls section): `fgetdatedr`, `dtfrompd3`, `calsetfocus`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| UpdateMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L88) | 88 | call | confirmed |
| MoveSelCurMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L380) | 380 | call | confirmed |
| MoveSelNewMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L410) | 410 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L234) | 234 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 88
     */
     vd3To.wDay = min (CDaysMonth (&vd3To) - 1, vwDaySticky);
     if (FFetchTargetDate ())
          {
          vd3Sel=vd3To;
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 380
     /* Only switch if we can fetch the data for the target date. */
     vd3To.wDay = wDaySel;
     if (FFetchTargetDate ())
          {
          hDC = CalGetDC (vhwnd2B);
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 410
      */

     if (FFetchTargetDate ())
          {
          vwDaySticky = wDaySel;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 234
VOID PASCAL     MoveSelNewMonth (WORD);
VOID PASCAL     JumpDate (D3 *);
BOOL PASCAL     FFetchTargetDate (VOID);


```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FGetDateDr](/functions/calendar/fgetdatedr) — `BOOL PASCAL FGetDateDr (dtTarget) DT dtTarget;`

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) (`WIN31/APPS/CALENDAR/CALMON2.C:61`)
- [UpdateMonth](/functions/calendar/updatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:80`)
- [MouseSelectDay](/functions/calendar/mouseselectday) (`WIN31/APPS/CALENDAR/CALMON2.C:111`)
- [FScrollMonth](/functions/calendar/fscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:149`)
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:228`)
- [FCalKey](/functions/calendar/fcalkey) (`WIN31/APPS/CALENDAR/CALMON2.C:295`)
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:373`)
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:400`)
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
