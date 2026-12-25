---
title: "StoreNotes function reference · WIN31-docs"
description: "StoreNotes - store the notes into the DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 343 to 415 in the calendar module of WIN31-docs."
keywords: ["StoreNotes", "StoreNotes", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/storenotes"
sidebar_label: "StoreNotes"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "StoreNotes function reference \u00b7 WIN31-docs", "name": "StoreNotes", "description": "StoreNotes - store the notes into the DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 343 to 415 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/storenotes", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "StoreNotes", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/storenotes"}]}, {"@type": "SoftwareSourceCode", "name": "StoreNotes", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L343-L415"}]}`}</script>
</Head>

# `StoreNotes`

StoreNotes - store the notes into the DR.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L343-L415) |
| Line range | 343–415 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `d5c4757aa8d04583…` |
| Symbol ID | `StoreNotes-d83e4a47` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L279), lines 279–279

## Signature

```c
VOID PASCAL StoreNotes ()
```

## Full definition

```c
VOID PASCAL StoreNotes ()

     {

     BYTE rgbEcNotes [CBNOTESMAX];
     char *szNew;
     char *szOld;
     register int  cbNew;
     int  cbMore;
     register DR *pdr;
     BOOL fFormatted;

     /* Set up a pointer to the old notes, using the null string if there
        were no old notes.  Also assume the new notes are empty.
     */
     szNew = szOld = "";
     pdr = PdrLockCur ();
     if (pdr -> cbNotes != 0)
          szOld = (char *)((BYTE *)pdr + CBDRHEAD);

     /* Format the new text.  This inserts <CR,CR,LF> where soft line breaks
        are.  (Hard line breaks are represented by <CR,LF>.)
     */
     /* Took the comments off this call.  See Bug 9438.  If this causes a
      * problem, the conditional below based on fFormatted should be
      * removed.            2 July 1991          Clark Cyr
      */
     fFormatted = SendMessage (vhwnd2C, EM_FMTLINES, TRUE, 0L);

     /* Find out how long the text is (not including the string
        terminator).
     */
     cbNew = SendMessage (vhwnd2C, WM_GETTEXTLENGTH, 0, 0L);

     if (cbNew != 0)
          {
          /* String is not null - will need an extra byte to store the zero
             terminator (which is why we ++cbNew here).
          */
          SendMessage (vhwndFocus, WM_GETTEXT, ++cbNew,
           (LONG)(LPSTR)(szNew = rgbEcNotes));
          }

     /* If the notes have not changed don't mark the DR dirty or store the
        new (unchanged) text.  (For speed, don't strcmp if length not same.)
     */
     if ((cbMore = cbNew - pdr -> cbNotes) != 0 || lstrcmp ((LPSTR)szOld, (LPSTR)szNew) != 0)
          {
          /* Adjust the hole for the notes if necessary by moving the tqr
             up or down.  Note that the same length case works OK too.
          */
          BltByte (PbTqrFromPdr (pdr), PbTqrFromPdr (pdr) + cbMore,
           pdr -> cbTqr);

          /* Copy in the new string.  Note - can't copy to szOld since
             it is not in the DR if the old string was null.
          */
          BltByte ((BYTE *)szNew, (BYTE *)pdr + CBDRHEAD, cbNew);

          /* Set the new length. */
          pdr -> cbNotes = cbNew;

          /* Mark the DR and the file dirty. */
          pdr -> fDirty = vfDirty = TRUE;
          }

     DrUnlockCur ();

     /* Remove soft line breaks. */
     if (fFormatted)
	  SendMessage (vhwnd2C, EM_FMTLINES, FALSE, 0L);

     }
```

## Description

StoreNotes - store the notes into the DR. No need to check for room in DR here since we have been monitoring key strokes and checking for room.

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
- Global(s) declared for this file referenced by name in the body: `pdr`.
- Calls detected in the body (see Calls section): `pdrlockcur`, `lstrcmp`, `bltbyte`, `pbtqrfrompdr`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| RecordEdits | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L890) | 890 | call | confirmed |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L558) | 558 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L279) | 279 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 890

     if ((hwndFocus = GetFocus ()) == vhwnd2C)
	  StoreNotes ();
     else if (hwndFocus == vhwnd3)
	  StoreQd ();
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 558
                            text if it has changed.
                         */
                         StoreNotes ();
                         }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 279
VOID PASCAL     DrUnlock (int);
BYTE * PASCAL   PbTqrFromPdr (DR *);
VOID PASCAL     StoreNotes (VOID);
VOID PASCAL     SetNotesEc (VOID);
VOID PASCAL     EcNotification (WORD, WORD);
```

## Calls

- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [lstrcmp](/functions/calc/lstrcmp) — `PASCAL lstrcmp (LPSTR, LPSTR)`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PbTqrLock](/functions/calendar/pbtqrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:269`)
- [PdrLockCur](/functions/calendar/pdrlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:283`)
- [DrUnlockCur](/functions/calendar/drunlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:294`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
