---
title: "StoreQd function reference · WIN31-docs"
description: "StoreQd - Move the appointment description from the edit control into the tqr. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 86 to 180 in the calendar module"
keywords: ["StoreQd", "StoreQd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/storeqd"
sidebar_label: "StoreQd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "StoreQd function reference \u00b7 WIN31-docs", "name": "StoreQd", "description": "StoreQd - Move the appointment description from the edit control into the tqr. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 86 to 180 in the calendar module", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/storeqd", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "StoreQd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/storeqd"}]}, {"@type": "SoftwareSourceCode", "name": "StoreQd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L86-L180"}]}`}</script>
</Head>

# `StoreQd`

StoreQd - Move the appointment description from the edit control into the tqr.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L86-L180) |
| Line range | 86–180 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `56d146512d5f2419…` |
| Symbol ID | `StoreQd-48f418b0` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L269), lines 269–269

## Signature

```c
VOID PASCAL StoreQd ()
```

## Full definition

```c
VOID PASCAL StoreQd ()

     {

     BYTE rgbQrBuf [CBQRHEAD + CCHQDMAX + 1];
     char szqdOld [CCHQDMAX + 1];
     int  cchqdOld;
     int  cchqdNew;
     WORD otqr;
     BYTE *pb;
     DR   *pdr;
     BOOL fSame;
     register int ln;

     /* Copy into register variable to save code. */
     ln = vlnCur;

     /* Fetch the text from the edit control. */
     cchqdNew = SendMessage (vhwnd3, WM_GETTEXT, CCHQDMAX + 1,
      (LONG)(LPSTR)(rgbQrBuf + CBQRHEAD));

     *szqdOld = '\0';
     cchqdOld = 0;
     pb = PbTqrLock ();
     if ((otqr = vtld [ln].otqr) != OTQRNIL)
          {
          cchqdOld = ((QR *)(pb + otqr)) -> cb - CBQRHEAD - 1;
          CopySz (szqdOld, (char *)(pb + otqr + CBQRHEAD));
          }
     fSame = cchqdOld == cchqdNew
      && lstrcmp ((LPSTR)szqdOld, (LPSTR)(rgbQrBuf + CBQRHEAD)) == 0;
     DrUnlockCur ();
     if (fSame)
          {
          /* This thing hasn't changed, so don't waste alot of time. */
          return;
          }

     /* The QD has changed, so mark the DR and the file dirty. */
     PdrLockCur () -> fDirty = vfDirty = TRUE;
     DrUnlockCur ();

     if (otqr == OTQRNIL)
          {
          /* There was no previous QR.  Say there is no alarm set,
             say it's not a special time, and copy in the appointment
             time from the tld.
          */
          ((QR *)rgbQrBuf) -> fAlarm = ((QR *)rgbQrBuf) -> fSpecial = FALSE;
          ((QR *)rgbQrBuf) -> tm = vtld [ln].tm;
          }
     else
          {
          /* There was a previous QR.  Copy it's header information
             (we want the flags and the appointment time) into the
             new QR we're building.
          */
          BltByte (PbTqrLock () + otqr, rgbQrBuf, CBQRHEAD);
          DrUnlockCur ();

          /* Delete the old QR. */
          DeleteQr (otqr);

          /* In case we don't insert a new qr. */
          vtld [ln].otqr = OTQRNIL;

          /* Adjust down the otqrs in the tld beyond the current ln. */
          AdjustOtqr (ln, -((QR *)rgbQrBuf) -> cb);
          }

     /* Set the length of the new QR. */
     ((QR *)rgbQrBuf) -> cb = CBQRHEAD + cchqdNew + 1;

     if (cchqdNew != 0 || ((QR *)rgbQrBuf) -> fAlarm
      || ((QR *)rgbQrBuf) -> fSpecial)
          {
          if (otqr == OTQRNIL)
               {
               /* There was no previous QR, so search the tqr to find
                  out where to put the new one.  Since we know there
                  was no old QR, we know FSearchTqr will not find a
                  match - so we ignore its return value.
               */
               FSearchTqr (vtld [ln].tm);
               otqr = votqrNext;
               }

          FInsertQr (otqr, (QR *)rgbQrBuf);
          vtld [ln].otqr = otqr;

          /* Adjust up the otqrs in the tld beyond the current ln. */
          AdjustOtqr (ln, ((QR *)rgbQrBuf) -> cb);

          }
     }
```

## Description

StoreQd - Move the appointment description from the edit control into the tqr. No need to check for room in DR here since we have been monitoring key strokes and checking for room.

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
- Global(s) declared for this file referenced by name in the body: `tm`, `ln`, `otqr`, `otqr`, `pdr`.
- Calls detected in the body (see Calls section): `pbtqrlock`, `copysz`, `lstrcmp`, `drunlockcur`, `pdrlockcur`, `bltbyte`, `deleteqr`, `adjustotqr`, `falarm`, `fsearchtqr`, `finsertqr`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FCalSize | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L40) | 40 | call | confirmed |
| RecordEdits | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L892) | 892 | call | confirmed |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L551) | 551 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L269) | 269 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 40

	  if (GetFocus () == vhwnd3)
	       StoreQd ();

	  switch (code)
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 892
	  StoreNotes ();
     else if (hwndFocus == vhwnd3)
	  StoreQd ();
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 551
                            the text if it has changed.
                         */
                         StoreQd ();
                         }
                    else
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 269

BOOL PASCAL     FSearchTqr (TM);
VOID PASCAL     StoreQd (VOID);
VOID PASCAL     AdjustOtqr (int, int);
VOID PASCAL     DeleteQr (WORD);
```

## Calls

- [AdjustOtqr](/functions/calendar/adjustotqr) — `VOID PASCAL AdjustOtqr (ln, cb) int ln; /* otqr starting with vtld [ln + 1] are adjusted. */ int cb; /* The amount to adjust the otqr by (can be negative). */`
- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [CopySz](/functions/calendar/copysz) — `char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;`
- [DeleteQr](/functions/calendar/deleteqr) — `VOID PASCAL DeleteQr (otqr) WORD otqr;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [FAlarm](/functions/calendar/falarm) — `BOOL PASCAL FAlarm (ln) int ln;`
- [FInsertQr](/functions/calendar/finsertqr) — `BOOL PASCAL FInsertQr (otqr, pqr) WORD otqr; QR *pqr;`
- [FSearchTqr](/functions/calendar/fsearchtqr) — `BOOL PASCAL FSearchTqr (tm) TM tm;`
- [lstrcmp](/functions/calc/lstrcmp) — `PASCAL lstrcmp (LPSTR, LPSTR)`
- [PbTqrLock](/functions/calendar/pbtqrlock) — `BYTE * PASCAL PbTqrLock ()`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PbTqrLock](/functions/calendar/pbtqrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:269`)
- [PdrLockCur](/functions/calendar/pdrlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:283`)
- [DrUnlockCur](/functions/calendar/drunlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:294`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
