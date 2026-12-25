---
title: "UpdateMonth function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALMON2.C, lines 80–103. Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 80 to 103 in the calendar module of WIN31-docs."
keywords: ["UpdateMonth", "UpdateMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/updatemonth"
sidebar_label: "UpdateMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "UpdateMonth function reference \u00b7 WIN31-docs", "name": "UpdateMonth", "description": "Function defined in WIN31/APPS/CALENDAR/CALMON2.C, lines 80\u2013103. Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 80 to 103 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/updatemonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "UpdateMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/updatemonth"}]}, {"@type": "SoftwareSourceCode", "name": "UpdateMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L80-L103"}]}`}</script>
</Head>

# `UpdateMonth`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALMON2.C, lines 80–103.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L80-L103) |
| Line range | 80–103 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2d2e318a629ff833…` |
| Symbol ID | `UpdateMonth-c4ecf8e9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L225), lines 225–225

## Signature

```c
VOID PASCAL far UpdateMonth ()
```

## Full definition

```c
VOID PASCAL far UpdateMonth ()
     {
     HDC    hDC;

     /* See if the data can be fetched for the target date.  If not,
        don't switch to that date.  If so, switch.
     */
     vd3To.wDay = min (CDaysMonth (&vd3To) - 1, vwDaySticky);
     if (FFetchTargetDate ())
          {
          vd3Sel=vd3To;
          SetScrollPos(vhwnd2B, SB_VERT, vd3Sel.wYear*12+vd3Sel.wMonth, TRUE);

          SetUpMonth ();
          InvalidateMonth ();
	  UpdateWindow (vhwnd0);   /* changed from vhwnd2B to fix scrollbar
				      repaint problems */
          SetNotesEc ();

          hDC=CalGetDC(vhwnd2A);  /* Bug #7478: call CalGetDC, not GetDC */
          DispDate (hDC, &vd3To);
          ReleaseDC(vhwnd2A, hDC);
          }
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `VOID PASCAL far`.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `PASCAL`.
- Calls detected in the body (see Calls section): `cdaysmonth`, `ffetchtargetdate`, `setupmonth`, `invalidatemonth`, `setnotesec`, `calgetdc`, `dispdate`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalTimer | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L253) | 253 | call | confirmed |
| ShowMonthPrevNext | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L68) | 68 | call | confirmed |
| MoveSelNewMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L413) | 413 | call | confirmed |
| MonthMode | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L617) | 617 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L189) | 189 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L225) | 225 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 253
                           */
                           vd3To = vd3Sel;
                           UpdateMonth ();
                           }
                     }
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 68
     */
     if (fNext ? FMonthNext () : FMonthPrev ())
          UpdateMonth ();
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 413
          {
          vwDaySticky = wDaySel;
          UpdateMonth ();
          }
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 617
	  SetScrollRange (vhwnd2B, SB_VERT, 0, vmScrollMax, TRUE);

	  UpdateMonth ();

          /* If the focus was in the notes area in day mode, leave it in
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 189
          CalSetFocus (vhwndFocus);
          vd3To = vd3Sel;
          UpdateMonth ();
          }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 225
BOOL PASCAL     FMonthNext (VOID);
VOID PASCAL     ShowMonthPrevNext (BOOL);
VOID PASCAL     far UpdateMonth (VOID);
VOID PASCAL     MouseSelectDay (POINT, BOOL);
BOOL PASCAL     FScrollMonth (int, WORD);
```

## Calls

- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [CDaysMonth](/functions/calendar/cdaysmonth) — `int PASCAL CDaysMonth (pd3) D3 *pd3;`
- [DispDate](/functions/calendar/dispdate) — `VOID PASCAL far DispDate (hDC, pd3) HDC hDC; D3 *pd3;`
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) — `BOOL PASCAL FFetchTargetDate ()`
- [InvalidateMonth](/functions/calendar/invalidatemonth) — `VOID PASCAL InvalidateMonth ()`
- [SetNotesEc](/functions/calendar/setnotesec) — `VOID PASCAL SetNotesEc ()`
- [SetUpMonth](/functions/calendar/setupmonth) — `VOID PASCAL SetUpMonth ()`

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) (`WIN31/APPS/CALENDAR/CALMON2.C:61`)
- [MouseSelectDay](/functions/calendar/mouseselectday) (`WIN31/APPS/CALENDAR/CALMON2.C:111`)
- [FScrollMonth](/functions/calendar/fscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:149`)
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:228`)
- [FCalKey](/functions/calendar/fcalkey) (`WIN31/APPS/CALENDAR/CALMON2.C:295`)
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:373`)
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:400`)
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
