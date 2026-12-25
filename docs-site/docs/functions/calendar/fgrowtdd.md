---
title: "FGrowTdd function reference · WIN31-docs"
description: "FGrowTdd - Grow the tdd by the specified number of DD at the specified place. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 122 to 167 in the calendar module"
keywords: ["FGrowTdd", "FGrowTdd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fgrowtdd"
sidebar_label: "FGrowTdd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FGrowTdd function reference \u00b7 WIN31-docs", "name": "FGrowTdd", "description": "FGrowTdd - Grow the tdd by the specified number of DD at the specified place. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 122 to 167 in the calendar module", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgrowtdd", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FGrowTdd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgrowtdd"}]}, {"@type": "SoftwareSourceCode", "name": "FGrowTdd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L122-L167"}]}`}</script>
</Head>

# `FGrowTdd`

FGrowTdd - Grow the tdd by the specified number of DD at the specified place.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L122-L167) |
| Line range | 122–167 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `16c71f639b4887fa…` |
| Symbol ID | `FGrowTdd-99920d2f` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L329), lines 329–329

## Signature

```c
BOOL PASCAL FGrowTdd (itdd, cdd) int itdd; /* INPUT - Where the insertion occurs. */ int cdd; /* INPUT - How many DD to insert. */
```

## Full definition

```c
BOOL PASCAL FGrowTdd (itdd, cdd)

int  itdd;               /* INPUT - Where the insertion occurs. */
int  cdd;                /* INPUT - How many DD to insert. */

     {

     DD   *pdd;
     register  int cddUsedNew;
     register  int cddAllocatedNew;

     if ((cddUsedNew = vcddUsed + cdd) > CDDMAX)
          {
          /* Can't make it that big. */
          AlertBox (vszTooManyDates, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          return (FALSE);
          }

     if (cddUsedNew > vcddAllocated)
          {
          /* We must allocate some more memory to the tdd.  Allocate
             more than we need right now to avoid always having to allocate
             for each new DD.
          */
          cddAllocatedNew = cddUsedNew + CDDEXTRA;
          if (LocalReAlloc (vhlmTdd, cddAllocatedNew * sizeof (DD),
           LMEM_MOVEABLE) == (LOCALHANDLE)NULL)
               {
               /* Could not get the requested memory. */
               AlertBox (vszOutOfMemory, (char *)NULL,
                MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
               return (FALSE);
               }
          vcddAllocated = cddAllocatedNew;
          }

     /* Block transfer up all DD at or beyond the insertion point. */
     pdd = TddLock () + itdd;
     BltByte ((BYTE *)pdd, (BYTE *)(pdd + cdd),
      (WORD)(sizeof (DD) * (vcddUsed - itdd)));
     TddUnlock ();

     vcddUsed = cddUsedNew;
     return (TRUE);
     }
```

## Description

FGrowTdd - Grow the tdd by the specified number of DD at the specified place. If can't grow that much, put up an error message then return FALSE. If successful, return TRUE.

### Parameters

| Parameter | Notes |
| --- | --- |
| `itdd` | Declared as `itdd`. See the source comment above. |
| `cdd` | Declared as `cdd`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `itdd`, `cdd`, `itdd`, `cdd`, `itdd`.
- Calls detected in the body (see Calls section): `alertbox`, `tddlock`, `bltbyte`, `tddunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L319) | 319 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1108) | 1108 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L329) | 329 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 319
          {
          /* Not found, try to insert it. */
          if (!FGrowTdd (itdd, 1))
               {
               /* Cannot grow tdd to include the new date.  FGrowTdd has
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1108
     */
     BltByte ((BYTE *)(bkBuf + OBCDD), (BYTE *)&cdd, CBCDD);
     if (!FGrowTdd (0, cdd))
          {
          /* Couldn't grow the tdd.  The error message has already been
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 329
VOID PASCAL     InitTdd (VOID);
BOOL PASCAL     FSearchTdd (DT, int *);
BOOL PASCAL     FGrowTdd (int, int);
VOID PASCAL     ShrinkTdd (int, int);
BYTE * PASCAL   BltByte (BYTE *, BYTE *, WORD);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [InitTdd](/functions/calendar/inittdd) (`WIN31/APPS/CALENDAR/CALTDD.C:34`)
- [FSearchTdd](/functions/calendar/fsearchtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:48`)
- [ShrinkTdd](/functions/calendar/shrinktdd) (`WIN31/APPS/CALENDAR/CALTDD.C:172`)
- [BltByte](/functions/calendar/bltbyte) (`WIN31/APPS/CALENDAR/CALTDD.C:207`)
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) (`WIN31/APPS/CALENDAR/CALTDD.C:255`)
- [TddLock](/functions/calendar/tddlock) (`WIN31/APPS/CALENDAR/CALTDD.C:274`)
- [TddUnlock](/functions/calendar/tddunlock) (`WIN31/APPS/CALENDAR/CALTDD.C:283`)
