---
title: "SwitchToDate function reference · WIN31-docs"
description: "SwitchToDate - the ONLY routine that changes the selected day in day mode. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 93 to 141 in the calendar module of"
keywords: ["SwitchToDate", "SwitchToDate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/switchtodate"
sidebar_label: "SwitchToDate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SwitchToDate function reference \u00b7 WIN31-docs", "name": "SwitchToDate", "description": "SwitchToDate - the ONLY routine that changes the selected day in day mode. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 93 to 141 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/switchtodate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SwitchToDate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/switchtodate"}]}, {"@type": "SoftwareSourceCode", "name": "SwitchToDate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L93-L141"}]}`}</script>
</Head>

# `SwitchToDate`

SwitchToDate - the ONLY routine that changes the selected day in day mode.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L93-L141) |
| Line range | 93–141 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2bc29e01e69a445d…` |
| Symbol ID | `SwitchToDate-8c94fec4` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L239), lines 239–239

## Signature

```c
VOID PASCAL SwitchToDate (pd3) D3 *pd3;
```

## Full definition

```c
VOID PASCAL SwitchToDate (pd3)

D3   *pd3;

     {
     RECT rect;

     register BOOL fNewMonth;

     if (FGetDateDr (DtFromPd3 (pd3)))
	  {
	  fNewMonth = vd3Sel.wMonth != pd3 -> wMonth
	   || vd3Sel.wYear != pd3 -> wYear;
	  vd3Sel = *pd3;
	  if (fNewMonth)
	       SetUpMonth ();
	  }

     FillTld (vtmStart);
     SetQdEc (0);

     /* If focus is on notes area put it there.  Otherwise it has already
	been set up by SetQdEc.
     */
     if (vhwndFocus == vhwnd2C)
	  CalSetFocus (vhwnd2C);

     /* Set the scroll bar range and thumb position.  (The scroll bar range
	depends on the number of TM in the day, so it must be set up each
	time the day is changed.)
     */
     SetDayScrollRange ();
     SetDayScrollPos (-1);

    /* Repaint Wnd2A to display "Schedule for: ..." message. */
     InvalidateRect (vhwnd2A, (LPRECT)NULL, TRUE);
     UpdateWindow (vhwnd2A);

    /* Redraw the appointments. */
     GetClientRect (vhwnd1, (LPRECT)&rect);
     rect.bottom = vycoWnd2C;
     rect.top = vcyWnd2A;

     InvalidateRect (vhwnd1, (LPRECT)&rect, TRUE);
/*   UpdateWindow (vhwnd1);   */

     /* Set up the notes area. */
     SetNotesEc ();
     }
```

## Description

SwitchToDate - the ONLY routine that changes the selected day in day mode.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `pd3`, `pd3`.
- Calls detected in the body (see Calls section): `fgetdatedr`, `dtfrompd3`, `setupmonth`, `filltld`, `setqdec`, `calsetfocus`, `setdayscrollrange`, `setdayscrollpos`, `setnotesec`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L211) | 211 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L229) | 229 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L249) | 249 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L265) | 265 | call | confirmed |
| DayMode | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L85) | 85 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L176) | 176 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L239) | 239 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 211
          case IDCM_TODAY:
               if (vfDayMode)
                    SwitchToDate (&vd3Cur);
               else
                   {
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 229
                         {
                         GetD3FromDt (--dt, &vd3To);
                         SwitchToDate (&vd3To);
                         }
                    }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 249
                         {
                         GetD3FromDt (++dt, &vd3To);
                         SwitchToDate (&vd3To);
                         }
                    }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 265
                    {
                    if (vfDayMode)
                         SwitchToDate (&vd3To);
                    else {
                         /* added setfocus to fix bug where if in another month,
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 85
	want the day redisplayed even if already in day mode (like New).
     */
     SwitchToDate (pd3);
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 176
             off above).
          */
          SwitchToDate (&vd3Sel);
          }
     else
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 239
/* From calday.c : */
VOID PASCAL     DayMode (D3 *);
VOID PASCAL     SwitchToDate (D3 *);
VOID PASCAL     DayPaint (HDC);
VOID PASCAL     FillTld (TM);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FGetDateDr](/functions/calendar/fgetdatedr) — `BOOL PASCAL FGetDateDr (dtTarget) DT dtTarget;`
- [FillTld](/functions/calendar/filltld) — `VOID PASCAL FillTld (tmFirst) TM tmFirst; /* The first appointment time to display. */`
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) — `VOID PASCAL SetDayScrollPos (itm) register int itm;`
- [SetDayScrollRange](/functions/calendar/setdayscrollrange) — `VOID PASCAL SetDayScrollRange ()`
- [SetNotesEc](/functions/calendar/setnotesec) — `VOID PASCAL SetNotesEc ()`
- [SetQdEc](/functions/calendar/setqdec) — `VOID PASCAL far SetQdEc (ln) int ln;`
- [SetUpMonth](/functions/calendar/setupmonth) — `VOID PASCAL SetUpMonth ()`

## Related

- [DayMode](/functions/calendar/daymode) (`WIN31/APPS/CALENDAR/CALDAY.C:31`)
- [DayPaint](/functions/calendar/daypaint) (`WIN31/APPS/CALENDAR/CALDAY.C:146`)
- [FillTld](/functions/calendar/filltld) (`WIN31/APPS/CALENDAR/CALDAY.C:235`)
- [ScrollDownTld](/functions/calendar/scrolldowntld) (`WIN31/APPS/CALENDAR/CALDAY.C:284`)
- [ScrollUpTld](/functions/calendar/scrolluptld) (`WIN31/APPS/CALENDAR/CALDAY.C:299`)
- [FGetNextLd](/functions/calendar/fgetnextld) (`WIN31/APPS/CALENDAR/CALDAY.C:311`)
- [FGetPrevLd](/functions/calendar/fgetprevld) (`WIN31/APPS/CALENDAR/CALDAY.C:341`)
- [FScrollDay](/functions/calendar/fscrollday) (`WIN31/APPS/CALENDAR/CALDAY.C:376`)
- [ScrollDownDay](/functions/calendar/scrolldownday) (`WIN31/APPS/CALENDAR/CALDAY.C:438`)
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
