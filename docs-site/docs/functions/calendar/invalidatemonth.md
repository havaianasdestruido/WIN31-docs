---
title: "InvalidateMonth function reference · WIN31-docs"
description: "InvalidateMonth ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 447 to 450 in the calendar module of WIN31-docs. Signature VOID PASCAL InvalidateMonth ()."
keywords: ["InvalidateMonth", "InvalidateMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/invalidatemonth"
sidebar_label: "InvalidateMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "InvalidateMonth function reference \u00b7 WIN31-docs", "name": "InvalidateMonth", "description": "InvalidateMonth ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 447 to 450 in the calendar module of WIN31-docs. Signature VOID PASCAL InvalidateMonth ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/invalidatemonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "InvalidateMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/invalidatemonth"}]}, {"@type": "SoftwareSourceCode", "name": "InvalidateMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L447-L450"}]}`}</script>
</Head>

# `InvalidateMonth`

InvalidateMonth ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L447-L450) |
| Line range | 447–450 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `301ce8a8accd6297…` |
| Symbol ID | `InvalidateMonth-2dc8c3cc` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L231), lines 231–231

## Signature

```c
VOID PASCAL InvalidateMonth ()
```

## Full definition

```c
VOID PASCAL InvalidateMonth ()
     {
     InvalidateRect (vhwnd2B, NULL, TRUE);
     }
```

## Description

InvalidateMonth ****/

### Parameters

This function declares no parameters.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| UpdateMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L94) | 94 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L231) | 231 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 94

          SetUpMonth ();
          InvalidateMonth ();
	  UpdateWindow (vhwnd0);   /* changed from vhwnd2B to fix scrollbar
				      repaint problems */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 231
BOOL PASCAL     FCalKey (HWND, WORD, LONG);
VOID PASCAL     MoveSelCurMonth (WORD);
VOID PASCAL     InvalidateMonth (VOID);
VOID PASCAL     MoveSelNewMonth (WORD);
VOID PASCAL     JumpDate (D3 *);
```

## Calls

No calls to documented-scope functions were detected in this body.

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
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
