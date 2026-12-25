---
title: "FGetPrevLd function reference · WIN31-docs"
description: "FGetPrevLd */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 341 to 371 in the calendar module of WIN31-docs. Signature BOOL PASCAL FGetPrevLd (tm, pld) TM tm"
keywords: ["FGetPrevLd", "FGetPrevLd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fgetprevld"
sidebar_label: "FGetPrevLd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FGetPrevLd function reference \u00b7 WIN31-docs", "name": "FGetPrevLd", "description": "FGetPrevLd */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 341 to 371 in the calendar module of WIN31-docs. Signature BOOL PASCAL FGetPrevLd (tm, pld) TM tm", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgetprevld", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FGetPrevLd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgetprevld"}]}, {"@type": "SoftwareSourceCode", "name": "FGetPrevLd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L341-L371"}]}`}</script>
</Head>

# `FGetPrevLd`

FGetPrevLd */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L341-L371) |
| Line range | 341–371 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `7fc1744ed768e521…` |
| Symbol ID | `FGetPrevLd-f2a54628` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L244), lines 244–244

## Signature

```c
BOOL PASCAL FGetPrevLd (tm, pld) TM tm; LD *pld;
```

## Full definition

```c
BOOL PASCAL FGetPrevLd (tm, pld)

TM   tm;
LD   *pld;

     {

     TM   tmFromTqr;
     TM   tmInterval;

     FSearchTqr (tm);
     tmFromTqr = TMNILLOW;
     if (votqrPrev != OTQRNIL)
	  {
	  tmFromTqr = ((QR *)(PbTqrLock () + votqrPrev)) -> tm;
	  DrUnlockCur ();
	  }

     /* Calculate the previous regular appointment time. */
     tmInterval = tm - 1;
     if (tm == 0 || (tmInterval -= tmInterval % vcMinInterval) < 0)
	  tmInterval = TMNILLOW;

     if ((tm = max (tmFromTqr, tmInterval)) == TMNILLOW)
	  return (FALSE);

     pld -> tm = tm;
     pld -> otqr = tm == tmFromTqr ? votqrPrev : OTQRNIL;
     return (TRUE);

     }
```

## Description

FGetPrevLd */

### Parameters

| Parameter | Notes |
| --- | --- |
| `tm` | Declared as `tm`. See the source comment above. |
| `pld` | Declared as `pld`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `tm`, `pld`, `tm`, `pld`.
- Calls detected in the body (see Calls section): `fsearchtqr`, `pbtqrlock`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FillTld | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L250) | 250 | call | confirmed |
| FillTld | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L274) | 274 | call | confirmed |
| ScrollDownDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L470) | 470 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L244) | 244 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 250
	to find something, so there is no need to check the return value.
     */
     FGetPrevLd (tmFirst + 1, vtld);

     /* Work forward filling in the tld.  Stop when the end of the
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 274
	  ScrollDownTld (cldEmpty);
	  for (pldCur = vtld + cldEmpty; pldCur > vtld; pldCur--)
	       FGetPrevLd (pldCur -> tm, pldCur - 1);
	  }
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 470


     for (ctm = 0; ctm <(ctmNew) && FGetPrevLd (vtld [0].tm, &ldTemp) ; ctm++)
	  {
	  ScrollDownTld (1);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 244
VOID PASCAL     ScrollDownTld (int);
BOOL PASCAL     FGetNextLd (TM, LD *);
BOOL PASCAL     FGetPrevLd (TM, LD *);
BOOL PASCAL     FScrollDay (int, WORD);
VOID PASCAL far ScrollUpDay (int, BOOL);
```

## Calls

- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [FSearchTqr](/functions/calendar/fsearchtqr) — `BOOL PASCAL FSearchTqr (tm) TM tm;`
- [PbTqrLock](/functions/calendar/pbtqrlock) — `BYTE * PASCAL PbTqrLock ()`

## Related

- [DayMode](/functions/calendar/daymode) (`WIN31/APPS/CALENDAR/CALDAY.C:31`)
- [SwitchToDate](/functions/calendar/switchtodate) (`WIN31/APPS/CALENDAR/CALDAY.C:93`)
- [DayPaint](/functions/calendar/daypaint) (`WIN31/APPS/CALENDAR/CALDAY.C:146`)
- [FillTld](/functions/calendar/filltld) (`WIN31/APPS/CALENDAR/CALDAY.C:235`)
- [ScrollDownTld](/functions/calendar/scrolldowntld) (`WIN31/APPS/CALENDAR/CALDAY.C:284`)
- [ScrollUpTld](/functions/calendar/scrolluptld) (`WIN31/APPS/CALENDAR/CALDAY.C:299`)
- [FGetNextLd](/functions/calendar/fgetnextld) (`WIN31/APPS/CALENDAR/CALDAY.C:311`)
- [FScrollDay](/functions/calendar/fscrollday) (`WIN31/APPS/CALENDAR/CALDAY.C:376`)
- [ScrollDownDay](/functions/calendar/scrolldownday) (`WIN31/APPS/CALENDAR/CALDAY.C:438`)
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
