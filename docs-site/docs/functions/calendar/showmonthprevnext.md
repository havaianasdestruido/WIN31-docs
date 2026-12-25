---
title: "ShowMonthPrevNext function reference · WIN31-docs"
description: "ShowMonthPrevNext ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 61 to 69 in the calendar module of WIN31-docs. Signature VOID PASCAL ShowMonthPrevNext"
keywords: ["ShowMonthPrevNext", "ShowMonthPrevNext", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/showmonthprevnext"
sidebar_label: "ShowMonthPrevNext"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ShowMonthPrevNext function reference \u00b7 WIN31-docs", "name": "ShowMonthPrevNext", "description": "ShowMonthPrevNext ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 61 to 69 in the calendar module of WIN31-docs. Signature VOID PASCAL ShowMonthPrevNext", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/showmonthprevnext", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ShowMonthPrevNext", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/showmonthprevnext"}]}, {"@type": "SoftwareSourceCode", "name": "ShowMonthPrevNext", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L61-L69"}]}`}</script>
</Head>

# `ShowMonthPrevNext`

ShowMonthPrevNext ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L61-L69) |
| Line range | 61–69 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2dc2f1ba7cddd50c…` |
| Symbol ID | `ShowMonthPrevNext-76c33bf7` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L224), lines 224–224

## Signature

```c
VOID PASCAL ShowMonthPrevNext (BOOL fNext)
```

## Full definition

```c
VOID PASCAL ShowMonthPrevNext (BOOL fNext)
     {
     /* First see if able to move to previous or next month.  (Can't
        move back if already January 1980, can't move forward if already
        December 2099.)
     */
     if (fNext ? FMonthNext () : FMonthPrev ())
          UpdateMonth ();
     }
```

## Description

ShowMonthPrevNext ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `fNext` | Declared as `BOOL fNext`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`.
- Calls detected in the body (see Calls section): `fmonthnext`, `fmonthprev`, `updatemonth`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L239) | 239 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L257) | 257 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L344) | 344 | call | confirmed |
| FCalKey | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L348) | 348 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L224) | 224 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 239
		    vmScrollPos = 0;
		    SetScrollPos (vhwnd2B, SB_VERT, vmScrollPos,TRUE);
                    ShowMonthPrevNext (FALSE);
                    }
               break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 257
		    vmScrollPos = 0;
		    SetScrollPos (vhwnd2B, SB_VERT, vmScrollPos, TRUE);
                    ShowMonthPrevNext (TRUE);
                    }
               break;
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 344

               case VK_PRIOR:
                    ShowMonthPrevNext (FALSE);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 348

               case VK_NEXT:
                    ShowMonthPrevNext (TRUE);
                    break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 224
BOOL PASCAL     FMonthPrev (VOID);
BOOL PASCAL     FMonthNext (VOID);
VOID PASCAL     ShowMonthPrevNext (BOOL);
VOID PASCAL     far UpdateMonth (VOID);
VOID PASCAL     MouseSelectDay (POINT, BOOL);
```

## Calls

- [FMonthNext](/functions/calendar/fmonthnext) — `BOOL PASCAL FMonthNext ()`
- [FMonthPrev](/functions/calendar/fmonthprev) — `BOOL PASCAL FMonthPrev ()`
- [UpdateMonth](/functions/calendar/updatemonth) — `VOID PASCAL far UpdateMonth ()`

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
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
