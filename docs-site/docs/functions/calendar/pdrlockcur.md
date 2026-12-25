---
title: "PdrLockCur function reference · WIN31-docs"
description: "PdrLockCur - Lock the current DR, returning a pointer to it. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 283 to 289 in the calendar module of WIN31-docs."
keywords: ["PdrLockCur", "PdrLockCur", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/pdrlockcur"
sidebar_label: "PdrLockCur"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PdrLockCur function reference \u00b7 WIN31-docs", "name": "PdrLockCur", "description": "PdrLockCur - Lock the current DR, returning a pointer to it. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 283 to 289 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pdrlockcur", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PdrLockCur", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pdrlockcur"}]}, {"@type": "SoftwareSourceCode", "name": "PdrLockCur", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L283-L289"}]}`}</script>
</Head>

# `PdrLockCur`

PdrLockCur - Lock the current DR, returning a pointer to it.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L283-L289) |
| Line range | 283–289 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `3b72bccb561b6188…` |
| Symbol ID | `PdrLockCur-1ce97b27` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L274), lines 274–274

## Signature

```c
DR * PASCAL PdrLockCur ()
```

## Full definition

```c
DR   * PASCAL PdrLockCur ()

     {

     return (PdrLock (vidrCur));

     }
```

## Description

PdrLockCur - Lock the current DR, returning a pointer to it. */

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `DR * PASCAL`.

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
- Calls detected in the body (see Calls section): `pdrlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L134) | 134 | call | confirmed |
| FGetNextLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L325) | 325 | call | confirmed |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L172) | 172 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L128) | 128 | call | confirmed |
| SpecialTimeFin | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L179) | 179 | call | confirmed |
| FSearchTqr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L43) | 43 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L125) | 125 | call | confirmed |
| DeleteQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L213) | 213 | call | confirmed |
| FInsertQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L240) | 240 | call | confirmed |
| PbTqrLock | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L275) | 275 | call | confirmed |
| StoreNotes | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L359) | 359 | call | confirmed |
| SetNotesEc | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L428) | 428 | call | confirmed |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L505) | 505 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L274) | 274 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 134

     /* Set the dirty flags, and adjust the count of alarms for this date. */
     (pdr = PdrLockCur ()) -> fDirty = vfDirty = TRUE;
     dt = pdr -> dt;
     DrUnlockCur ();
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 325
     FSearchTqr (tm);
     tmFromTqr = TMNILHIGH;
     if (votqrNext != (pdr = PdrLockCur ()) -> cbTqr)
	  tmFromTqr = ((QR *)(PbTqrFromPdr (pdr) + votqrNext)) -> tm;
     DrUnlockCur ();
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 172

     /* Lock the DR, and get First and Max pointers for the tqr. */
     pdr = PdrLockCur ();
     pqrMax = (QR *)((BYTE *)(pqrCur = (QR *)PbTqrFromPdr (pdr))
      + pdr -> cbTqr);
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 128

     /* Before deleting the QR, see if it had an alarm. */
     fAlarm = ((QR *)(PbTqrFromPdr (pdr = PdrLockCur ()) + votqrCur))
      -> fAlarm;
     ftTemp.dt = pdr -> dt;
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 179

     /* Mark the DR and the file as dirty. */
     PdrLockCur () -> fDirty = vfDirty = TRUE;
     DrUnlockCur ();

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 43
     DR   *pdr;

     pdr = PdrLockCur ();
     votqrPrev = votqrCur = OTQRNIL;
     votqrNext = pdr -> cbTqr;
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 125

     /* The QD has changed, so mark the DR and the file dirty. */
     PdrLockCur () -> fDirty = vfDirty = TRUE;
     DrUnlockCur ();

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 213
     DR   *pdr;

     pdr = PdrLockCur ();
     pbDst = (pbTqr = PbTqrFromPdr (pdr)) + otqr;
     pbSrc = pbDst + (cb = ((QR *)pbDst) -> cb);
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 240

     /* Make sure there's enough room. */
     pdr = PdrLockCur ();
     if (fOk = (cb = pqr -> cb) <= CBTQRMAX - pdr -> cbTqr)
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 275
     register DR *pdr;

     pdr = PdrLockCur ();
     return (PbTqrFromPdr (pdr));

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 359
     */
     szNew = szOld = "";
     pdr = PdrLockCur ();
     if (pdr -> cbNotes != 0)
          szOld = (char *)((BYTE *)pdr + CBDRHEAD);
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 428

     szNotes = "";
     if ((pdr = PdrLockCur ()) -> cbNotes != 0)
          szNotes = (char *)((BYTE *)pdr + CBDRHEAD);
     SetEcText(vhwnd2C, szNotes);
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 505
                            cbTqr.)
                         */
                         pdr = PdrLockCur ();
                         vcbEcTextMax = CBTQRMAX - CBQRHEAD - 1 - pdr -> cbTqr;
                         if ((otqr = vtld [vlnCur].otqr) != OTQRNIL)
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 274
BOOL PASCAL     FInsertQr (WORD, QR *);
BYTE * PASCAL   PbTqrLock (VOID);
DR   * PASCAL   PdrLockCur (VOID);
VOID PASCAL     DrUnlockCur (VOID);
DR   * PASCAL   PdrLock (int);
```

## Calls

- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PbTqrLock](/functions/calendar/pbtqrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:269`)
- [DrUnlockCur](/functions/calendar/drunlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:294`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
