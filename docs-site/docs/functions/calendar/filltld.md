---
title: "FillTld function reference · WIN31-docs"
description: "FillTld */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 235 to 276 in the calendar module of WIN31-docs. Signature VOID PASCAL FillTld (tmFirst) TM tmFirst"
keywords: ["FillTld", "FillTld", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/filltld"
sidebar_label: "FillTld"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FillTld function reference \u00b7 WIN31-docs", "name": "FillTld", "description": "FillTld */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 235 to 276 in the calendar module of WIN31-docs. Signature VOID PASCAL FillTld (tmFirst) TM tmFirst", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/filltld", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FillTld", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/filltld"}]}, {"@type": "SoftwareSourceCode", "name": "FillTld", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L235-L276"}]}`}</script>
</Head>

# `FillTld`

FillTld */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L235-L276) |
| Line range | 235–276 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2df99f831681e3c3…` |
| Symbol ID | `FillTld-4bcb6b39` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L241), lines 241–241

## Signature

```c
VOID PASCAL FillTld (tmFirst) TM tmFirst; /* The first appointment time to display. */
```

## Full definition

```c
VOID PASCAL FillTld (tmFirst)

TM   tmFirst;	    /* The first appointment time to display. */

     {

     LD   *pldCur;
     LD   *pldLast;
     int  cldEmpty;

     /* Find the first appointment less than or equal to the specified
	one.  Note that since tmFirst must be greater than or equal to
	0 (midnight), calling FGetPrevLd with tmFirst + 1 is guaranteed
	to find something, so there is no need to check the return value.
     */
     FGetPrevLd (tmFirst + 1, vtld);

     /* Work forward filling in the tld.  Stop when the end of the
	table is reached or the end of the day is reached.
     */
     for (pldLast = (pldCur = vtld) + vlnLast; pldCur < pldLast
      && FGetNextLd (pldCur -> tm, pldCur + 1); pldCur++)
	  ;

     /* If we stopped going forward because we reached the end of the day
	instead of the end of the tld, there are empty entries at the end
	of the tld.  In this case, we scroll the tld down to put the
	empty space at the top, and then we fill in the empty space by
	getting the earlier appointment times.	There will always be
	enough appointment times to fill the tld since the maximum interval
	(1 hour) gives 24 appointment times, and we don't have that many
	lines for displaying appointments.  So there is no need to check
	the return value of FGetPrevLd below, and we can rest assured that
	the tld will get completely filled.
     */
     if ((cldEmpty = pldLast - pldCur) > 0)
	  {
	  ScrollDownTld (cldEmpty);
	  for (pldCur = vtld + cldEmpty; pldCur > vtld; pldCur--)
	       FGetPrevLd (pldCur -> tm, pldCur - 1);
	  }
     }
```

## Description

FillTld */

### Parameters

| Parameter | Notes |
| --- | --- |
| `tmFirst` | Declared as `tmFirst`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `tmFirst`, `tm`, `tm`.
- Calls detected in the body (see Calls section): `fgetprevld`, `fgetnextld`, `scrolldowntld`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L111) | 111 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L409) | 409 | call | confirmed |
| SpecialTimeFin | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L187) | 187 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L241) | 241 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 111
	  }

     FillTld (vtmStart);
     SetQdEc (0);

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 409
	       if (vhwndFocus == vhwnd3)
		    CalSetFocus ((HWND)NULL);
	       FillTld (TmFromItm (posNew));

/* Move the call to SetQdEc() after the call to SetDayScrollPos(), and
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 187
        time greater than the special time that was just deleted.
     */
     FillTld (vtmSpecial);

     /* Find the ln of the new special time (insert) or of the appointment
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 241
VOID PASCAL     SwitchToDate (D3 *);
VOID PASCAL     DayPaint (HDC);
VOID PASCAL     FillTld (TM);
VOID PASCAL     ScrollDownTld (int);
BOOL PASCAL     FGetNextLd (TM, LD *);
```

## Calls

- [FGetNextLd](/functions/calendar/fgetnextld) — `BOOL PASCAL FGetNextLd (tm, pld) TM tm; LD *pld;`
- [FGetPrevLd](/functions/calendar/fgetprevld) — `BOOL PASCAL FGetPrevLd (tm, pld) TM tm; LD *pld;`
- [ScrollDownTld](/functions/calendar/scrolldowntld) — `VOID PASCAL ScrollDownTld (cld) int cld;`

## Related

- [DayMode](/functions/calendar/daymode) (`WIN31/APPS/CALENDAR/CALDAY.C:31`)
- [SwitchToDate](/functions/calendar/switchtodate) (`WIN31/APPS/CALENDAR/CALDAY.C:93`)
- [DayPaint](/functions/calendar/daypaint) (`WIN31/APPS/CALENDAR/CALDAY.C:146`)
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
