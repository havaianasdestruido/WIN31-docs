---
title: "FMonthPrev function reference · WIN31-docs"
description: "FMonthPrev ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 22 to 36 in the calendar module of WIN31-docs. Signature BOOL PASCAL FMonthPrev ()."
keywords: ["FMonthPrev", "FMonthPrev", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fmonthprev"
sidebar_label: "FMonthPrev"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FMonthPrev function reference \u00b7 WIN31-docs", "name": "FMonthPrev", "description": "FMonthPrev ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 22 to 36 in the calendar module of WIN31-docs. Signature BOOL PASCAL FMonthPrev ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fmonthprev", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FMonthPrev", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fmonthprev"}]}, {"@type": "SoftwareSourceCode", "name": "FMonthPrev", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L22-L36"}]}`}</script>
</Head>

# `FMonthPrev`

FMonthPrev ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L22-L36) |
| Line range | 22–36 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `48e632115c6a0113…` |
| Symbol ID | `FMonthPrev-73220f25` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L222), lines 222–222

## Signature

```c
BOOL PASCAL FMonthPrev ()
```

## Full definition

```c
BOOL PASCAL FMonthPrev ()
     {
     if (vd3To.wMonth != MONTHJAN)
          vd3To.wMonth--;
     else
          {
          if (vd3To.wYear == YEAR1980)
               return (FALSE);

          vd3To.wYear--;
          vd3To.wMonth = MONTHDEC;
          }

     return (TRUE);
     }
```

## Description

FMonthPrev ****/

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
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L311) | 311 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L327) | 327 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L222) | 222 | call | confirmed |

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
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 311
                         MoveSelCurMonth (vd3To.wDay - 1);
                    else
                        if (FMonthPrev ())
                            MoveSelNewMonth (CDaysMonth (&vd3To) - 1);
                    break;
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 327
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                        if (FMonthPrev ())
                            MoveSelNewMonth (CDaysMonth (&vd3To) + iTemp);
                    break;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 222

/* From calmon2.c : */
BOOL PASCAL     FMonthPrev (VOID);
BOOL PASCAL     FMonthNext (VOID);
VOID PASCAL     ShowMonthPrevNext (BOOL);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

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
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
