---
title: "CmdMark function reference · WIN31-docs"
description: "CmdMark - mark or unmark the selected day. Defined in WIN31/APPS/CALENDAR/CALMARK.C lines 28 to 69 in the calendar module of WIN31-docs."
keywords: ["CmdMark", "CmdMark", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cmdmark"
sidebar_label: "CmdMark"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CmdMark function reference \u00b7 WIN31-docs", "name": "CmdMark", "description": "CmdMark - mark or unmark the selected day. Defined in WIN31/APPS/CALENDAR/CALMARK.C lines 28 to 69 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cmdmark", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CmdMark", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cmdmark"}]}, {"@type": "SoftwareSourceCode", "name": "CmdMark", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMARK.C#L28-L69"}]}`}</script>
</Head>

# `CmdMark`

CmdMark - mark or unmark the selected day.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMARK.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMARK.C#L28-L69) |
| Line range | 28–69 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `77cff9470bf78658…` |
| Symbol ID | `CmdMark-48cb2f1e` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L323), lines 323–323

## Signature

```c
VOID PASCAL CmdMark ()
```

## Full definition

```c
VOID PASCAL CmdMark ()

     {

     register DT   dt;
     int  itdd;
     RECT rect;
     register DD *pdd;
     int dayindex;

     /* Note that the Mark command only operates on the selected date,
        and this must be in the tdd, so there is no need to check the
        return result of FSearchTdd.
     */
     dt = DtFromPd3 (&vd3Sel);
     FSearchTdd (dt, &itdd);

     /* Mark or unmark the DD (toggle its state). */
     pdd = TddLock () + itdd;

     /* Update the month array by toggling the marked bit for the current
        day.
     */
     /* clear old marked bits on day */
     vrgbMonth [vwWeekdayFirst + vd3Sel.wDay] &= CLEARMARKEDBITS;

     /* set new marked bits */
     vrgbMonth [vwWeekdayFirst + vd3Sel.wDay] |= viMarkSymbol;
     pdd -> fMarked = viMarkSymbol;

     TddUnlock();
     /* If in month mode, cause the marking box to be drawn or erased. */
     if (!vfDayMode)
          {
          MapDayToRect (vd3Sel.wDay, &rect);
          InvalidateRect (vhwnd2B, (LPRECT)&rect, TRUE);
          }


     /* Marking a date makes the file dirty. */
     vfDirty = TRUE;
     }
```

## Description

CmdMark - mark or unmark the selected day. */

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
- Calls detected in the body (see Calls section): `dtfrompd3`, `fsearchtdd`, `tddlock`, `tddunlock`, `mapdaytorect`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L328) | 328 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L323) | 323 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 328

	       if (fTemp)
                  CmdMark ();

	       break;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 323

/* From calmark.c : */
VOID PASCAL     CmdMark (VOID);


```

## Calls

- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [MapDayToRect](/functions/calendar/mapdaytorect) — `VOID PASCAL MapDayToRect (wDay, prect) WORD wDay; RECT *prect;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

No other documented functions are defined in the same file.
