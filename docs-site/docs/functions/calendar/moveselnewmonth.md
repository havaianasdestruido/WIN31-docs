---
title: "MoveSelNewMonth function reference · WIN31-docs"
description: "MoveSelNewMonth ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 400 to 415 in the calendar module of WIN31-docs. Signature VOID PASCAL MoveSelNewMonth"
keywords: ["MoveSelNewMonth", "MoveSelNewMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/moveselnewmonth"
sidebar_label: "MoveSelNewMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "MoveSelNewMonth function reference \u00b7 WIN31-docs", "name": "MoveSelNewMonth", "description": "MoveSelNewMonth ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 400 to 415 in the calendar module of WIN31-docs. Signature VOID PASCAL MoveSelNewMonth", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/moveselnewmonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "MoveSelNewMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/moveselnewmonth"}]}, {"@type": "SoftwareSourceCode", "name": "MoveSelNewMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L400-L415"}]}`}</script>
</Head>

# `MoveSelNewMonth`

MoveSelNewMonth ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L400-L415) |
| Line range | 400–415 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `c472ed5f95a085ef…` |
| Symbol ID | `MoveSelNewMonth-0768c59a` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L232), lines 232–232

## Signature

```c
VOID PASCAL MoveSelNewMonth (wDaySel) WORD wDaySel;
```

## Full definition

```c
VOID PASCAL MoveSelNewMonth (wDaySel)
     WORD wDaySel;
     {

     vd3To.wDay = wDaySel;

     /* Don't change vwDaySticky unless we can successfully switch to the
        target date.
      */

     if (FFetchTargetDate ())
          {
          vwDaySticky = wDaySel;
          UpdateMonth ();
          }
     }
```

## Description

MoveSelNewMonth ****/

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
- Calls detected in the body (see Calls section): `ffetchtargetdate`, `updatemonth`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L312) | 312 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L320) | 320 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L328) | 328 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L339) | 339 | call | confirmed |
| JumpDate | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L440) | 440 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L232) | 232 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 312
                    else
                        if (FMonthPrev ())
                            MoveSelNewMonth (CDaysMonth (&vd3To) - 1);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 320
                    else
                        if (FMonthNext ())
                            MoveSelNewMonth (0);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 328
                    else
                        if (FMonthPrev ())
                            MoveSelNewMonth (CDaysMonth (&vd3To) + iTemp);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 339
                         iTemp -= vcDaysMonth;
                         if (FMonthNext ())
                              MoveSelNewMonth (iTemp);
                         }
                    break;
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 440
          */
          vd3To = *pd3;
          MoveSelNewMonth (wDay);
          }
     }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 232
VOID PASCAL     MoveSelCurMonth (WORD);
VOID PASCAL     InvalidateMonth (VOID);
VOID PASCAL     MoveSelNewMonth (WORD);
VOID PASCAL     JumpDate (D3 *);
BOOL PASCAL     FFetchTargetDate (VOID);
```

## Calls

- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) — `BOOL PASCAL FFetchTargetDate ()`
- [UpdateMonth](/functions/calendar/updatemonth) — `VOID PASCAL far UpdateMonth ()`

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
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
