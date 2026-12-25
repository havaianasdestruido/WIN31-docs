---
title: "FMonthNext function reference · WIN31-docs"
description: "FMonthNext ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 41 to 55 in the calendar module of WIN31-docs. Signature BOOL PASCAL FMonthNext ()."
keywords: ["FMonthNext", "FMonthNext", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fmonthnext"
sidebar_label: "FMonthNext"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FMonthNext function reference \u00b7 WIN31-docs", "name": "FMonthNext", "description": "FMonthNext ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 41 to 55 in the calendar module of WIN31-docs. Signature BOOL PASCAL FMonthNext ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fmonthnext", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FMonthNext", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fmonthnext"}]}, {"@type": "SoftwareSourceCode", "name": "FMonthNext", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L41-L55"}]}`}</script>
</Head>

# `FMonthNext`

FMonthNext ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L41-L55) |
| Line range | 41–55 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f2dbb32ec0f00dc5…` |
| Symbol ID | `FMonthNext-1c9f156a` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L223), lines 223–223

## Signature

```c
BOOL PASCAL FMonthNext ()
```

## Full definition

```c
BOOL PASCAL FMonthNext ()
     {
     if (vd3To.wMonth != MONTHDEC)
          vd3To.wMonth++;
     else
          {
          if (vd3To.wYear == YEAR2099)
               return (FALSE);

          vd3To.wYear++;
          vd3To.wMonth = MONTHJAN;
          }

     return (TRUE);
     }
```

## Description

FMonthNext ****/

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| ShowMonthPrevNext | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L67) | 67 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L319) | 319 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L338) | 338 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L223) | 223 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 67
        December 2099.)
     */
     if (fNext ? FMonthNext () : FMonthPrev ())
          UpdateMonth ();
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 319
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                        if (FMonthNext ())
                            MoveSelNewMonth (0);
                    break;
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 338
                         {
                         iTemp -= vcDaysMonth;
                         if (FMonthNext ())
                              MoveSelNewMonth (iTemp);
                         }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 223
/* From calmon2.c : */
BOOL PASCAL     FMonthPrev (VOID);
BOOL PASCAL     FMonthNext (VOID);
VOID PASCAL     ShowMonthPrevNext (BOOL);
VOID PASCAL     far UpdateMonth (VOID);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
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
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
