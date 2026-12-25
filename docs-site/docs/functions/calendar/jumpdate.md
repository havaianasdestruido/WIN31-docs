---
title: "JumpDate function reference · WIN31-docs"
description: "JumpDate - Jump to specified date in month mode. Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 420 to 442 in the calendar module of WIN31-docs."
keywords: ["JumpDate", "JumpDate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/jumpdate"
sidebar_label: "JumpDate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "JumpDate function reference \u00b7 WIN31-docs", "name": "JumpDate", "description": "JumpDate - Jump to specified date in month mode. Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 420 to 442 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/jumpdate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "JumpDate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/jumpdate"}]}, {"@type": "SoftwareSourceCode", "name": "JumpDate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L420-L442"}]}`}</script>
</Head>

# `JumpDate`

JumpDate - Jump to specified date in month mode.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L420-L442) |
| Line range | 420–442 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `9c0c9e41188dc0fe…` |
| Symbol ID | `JumpDate-9cf387f7` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L233), lines 233–233

## Signature

```c
VOID PASCAL JumpDate (pd3) D3 *pd3;
```

## Full definition

```c
VOID PASCAL JumpDate (pd3)
     D3   *pd3;
     {
     register WORD wDay;

     wDay = pd3 -> wDay;

     if (pd3 -> wMonth == vd3Sel.wMonth && pd3 -> wYear == vd3Sel.wYear)
          {
          /* The target date is in the same month as the one we are
             currently displaying - just move the highlight.
          */
          MoveSelCurMonth (wDay);
          }
     else
          {
          /* The target date is not in the current month.  Need to
             update the entire month display.
          */
          vd3To = *pd3;
          MoveSelNewMonth (wDay);
          }
     }
```

## Description

JumpDate - Jump to specified date in month mode. ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `pd3` | Declared as `pd3`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `pd3`.
- Calls detected in the body (see Calls section): `moveselcurmonth`, `moveselnewmonth`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L219) | 219 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L272) | 272 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L233) | 233 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 219
                    */
                   CalSetFocus(vhwnd2B);
                   JumpDate (&vd3Cur);
                   }
               break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 272
                          */
                         CalSetFocus(vhwnd2B);
                         JumpDate (&vd3To);
                         }
                    }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 233
VOID PASCAL     InvalidateMonth (VOID);
VOID PASCAL     MoveSelNewMonth (WORD);
VOID PASCAL     JumpDate (D3 *);
BOOL PASCAL     FFetchTargetDate (VOID);

```

## Calls

- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) — `VOID PASCAL MoveSelCurMonth (wDaySel) WORD wDaySel; /* The new day to select. */`
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) — `VOID PASCAL MoveSelNewMonth (wDaySel) WORD wDaySel;`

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
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
