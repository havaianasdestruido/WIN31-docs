---
title: "PbTqrLock function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALTQR.C, lines 269–278. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 269 to 278 in the calendar module of WIN31-docs."
keywords: ["PbTqrLock", "PbTqrLock", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/pbtqrlock"
sidebar_label: "PbTqrLock"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PbTqrLock function reference \u00b7 WIN31-docs", "name": "PbTqrLock", "description": "Function defined in WIN31/APPS/CALENDAR/CALTQR.C, lines 269\u2013278. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 269 to 278 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pbtqrlock", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PbTqrLock", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pbtqrlock"}]}, {"@type": "SoftwareSourceCode", "name": "PbTqrLock", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L269-L278"}]}`}</script>
</Head>

# `PbTqrLock`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALTQR.C, lines 269–278.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L269-L278) |
| Line range | 269–278 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `634f7a0f223e404f…` |
| Symbol ID | `PbTqrLock-3cfe1ac9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L273), lines 273–273

## Signature

```c
BYTE * PASCAL PbTqrLock ()
```

## Full definition

```c
BYTE * PASCAL PbTqrLock ()

     {

     register DR *pdr;

     pdr = PdrLockCur ();
     return (PbTqrFromPdr (pdr));

     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `BYTE * PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `pdr`.
- Calls detected in the body (see Calls section): `pdrlockcur`, `pbtqrfrompdr`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L40) | 40 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L108) | 108 | call | confirmed |
| DayPaint | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L167) | 167 | call | confirmed |
| FGetPrevLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L355) | 355 | call | confirmed |
| SetQdEc | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L749) | 749 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L109) | 109 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L143) | 143 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L273) | 273 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 40
     if ((otqr = vtld [ln].otqr) != OTQRNIL)
          {
          fAlarm = ((QR *)(PbTqrLock () + otqr)) -> fAlarm;
          DrUnlockCur ();
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 108
          {
          /* There is a QR for this ln.  Toggle its alarm flag. */
          pqr = (QR *)(PbTqrLock () + otqr);
          fAlarm = pqr -> fAlarm = !pqr -> fAlarm;
          fEmpty = !fAlarm && !pqr -> fSpecial && pqr -> cb == CBQRHEAD + 1;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 167
     WORD otqr;

     pbTqr = PbTqrLock ();
     rectQd.right = vxcoQdMax ;
     rectQd.left = vxcoQdFirst;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 355
     if (votqrPrev != OTQRNIL)
	  {
	  tmFromTqr = ((QR *)(PbTqrLock () + votqrPrev)) -> tm;
	  DrUnlockCur ();
	  }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 749
      vxcoQdMax - vxcoQdFirst , vcyFont, FALSE);

     pbTqr = PbTqrLock ();
     pchQd = "";
     if ((otqr = vtld [ln].otqr) != OTQRNIL)
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 109
     *szqdOld = '\0';
     cchqdOld = 0;
     pb = PbTqrLock ();
     if ((otqr = vtld [ln].otqr) != OTQRNIL)
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 143
             new QR we're building.
          */
          BltByte (PbTqrLock () + otqr, rgbQrBuf, CBQRHEAD);
          DrUnlockCur ();

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 273
VOID PASCAL     DeleteQr (WORD);
BOOL PASCAL     FInsertQr (WORD, QR *);
BYTE * PASCAL   PbTqrLock (VOID);
DR   * PASCAL   PdrLockCur (VOID);
VOID PASCAL     DrUnlockCur (VOID);
```

## Calls

- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PdrLockCur](/functions/calendar/pdrlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:283`)
- [DrUnlockCur](/functions/calendar/drunlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:294`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
